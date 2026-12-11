use crate::actions::{set_mic_volume, set_system_volume};
use crate::serial_bridge::{build_initial_sync_packets, handle_rx_packet, DeviceTransport};
use crate::state::SharedState;
use serde_json::Value;
use std::collections::HashSet;
use std::env;
use std::io::{ErrorKind, Read, Write};
use std::net::{TcpListener, TcpStream};
use std::path::PathBuf;
use std::process::Command;
use std::thread;
use std::time::{Duration, Instant};

pub const USB_BRIDGE_PORT: u16 = 17351;

pub fn find_adb_binary() -> Option<PathBuf> {
    let bin_name = if cfg!(windows) { "adb.exe" } else { "adb" };

    if let Some(path_var) = env::var_os("PATH") {
        for dir in env::split_paths(&path_var) {
            let candidate = dir.join(bin_name);
            if candidate.is_file() {
                return Some(candidate);
            }
        }
    }

    let mut extra: Vec<PathBuf> = Vec::new();
    if let Some(android_home) = env::var_os("ANDROID_HOME").or_else(|| env::var_os("ANDROID_SDK_ROOT")) {
        extra.push(PathBuf::from(android_home).join("platform-tools").join(bin_name));
    }

    #[cfg(target_os = "windows")]
    if let Some(local) = env::var_os("LOCALAPPDATA") {
        extra.push(
            PathBuf::from(local)
                .join("Android")
                .join("Sdk")
                .join("platform-tools")
                .join(bin_name),
        );
    }

    #[cfg(target_os = "macos")]
    {
        if let Some(home) = dirs::home_dir() {
            extra.push(home.join("Library/Android/sdk/platform-tools").join(bin_name));
        }
        extra.push(PathBuf::from("/opt/homebrew/bin/adb"));
        extra.push(PathBuf::from("/usr/local/bin/adb"));
    }

    #[cfg(target_os = "linux")]
    {
        if let Some(home) = dirs::home_dir() {
            extra.push(home.join("Android/Sdk/platform-tools").join(bin_name));
        }
        extra.push(PathBuf::from("/usr/bin/adb"));
        extra.push(PathBuf::from("/usr/local/bin/adb"));
    }

    extra.into_iter().find(|p| p.is_file())
}

fn parse_online_adb_devices(output: &str) -> Vec<String> {
    output
        .lines()
        .skip(1)
        .filter_map(|line| {
            let mut parts = line.split_whitespace();
            let serial = parts.next()?;
            let status = parts.next()?;
            if status == "device" {
                Some(serial.to_string())
            } else {
                None
            }
        })
        .collect()
}

fn start_adb_reverse_watcher(state: SharedState) {
    thread::spawn(move || {
        let mut reversed_serials: HashSet<String> = HashSet::new();
        let port_spec = format!("tcp:{USB_BRIDGE_PORT}");

        loop {
            let adb_opt = find_adb_binary();
            let Some(adb) = adb_opt else {
                let mut guard = state.lock().unwrap();
                guard.status.adb_available = false;
                guard.status.usb_device = None;
                reversed_serials.clear();
                drop(guard);
                thread::sleep(Duration::from_secs(5));
                continue;
            };

            {
                state.lock().unwrap().status.adb_available = true;
            }

            let online = Command::new(&adb)
                .arg("devices")
                .output()
                .ok()
                .filter(|o| o.status.success())
                .map(|o| parse_online_adb_devices(&String::from_utf8_lossy(&o.stdout)))
                .unwrap_or_default();

            reversed_serials.retain(|s| online.contains(s));
            {
                let mut guard = state.lock().unwrap();
                guard.status.usb_device = online.first().cloned();
            }

            for serial in online {
                if !reversed_serials.contains(&serial) {
                    let ok = Command::new(&adb)
                        .args(["-s", &serial, "reverse", &port_spec, &port_spec])
                        .output()
                        .map(|o| o.status.success())
                        .unwrap_or(false);
                    if ok {
                        reversed_serials.insert(serial);
                    }
                }
            }

            thread::sleep(Duration::from_secs(3));
        }
    });
}

fn write_tcp_line(stream: &mut TcpStream, data: &[u8]) -> bool {
    stream.write_all(data).is_ok()
}

fn handle_usb_client(state: &SharedState, mut stream: TcpStream) {
    let _ = stream.set_read_timeout(Some(Duration::from_millis(50)));
    let _ = stream.set_nodelay(true);

    {
        let mut guard = state.lock().unwrap();
        guard.usb_tx_queue.clear();
    }

    if !write_tcp_line(&mut stream, b"{\"t\":\"hb\"}\n{\"t\":\"cfg_get\"}\n") {
        return;
    }

    let session_start = Instant::now();
    let mut last_rx = Instant::now();
    let mut last_hb = Instant::now();
    let mut verified = false;
    let mut synced_cfg = false;
    let mut synced_initial = false;

    let mut last_master: Option<(u8, bool)> = None;
    let mut last_mic: Option<(Option<u8>, bool)> = None;

    let mut rx_buf: Vec<u8> = Vec::with_capacity(512);
    let mut chunk = [0u8; 512];

    'session: loop {
        if !verified && session_start.elapsed() >= Duration::from_secs(5) {
            break;
        }
        if verified && last_rx.elapsed() >= Duration::from_secs(12) {
            break;
        }

        let pending: Vec<String> = {
            let mut guard = state.lock().unwrap();
            std::mem::take(&mut guard.usb_tx_queue)
        };
        for pkt in pending {
            if !write_tcp_line(&mut stream, pkt.as_bytes()) || !write_tcp_line(&mut stream, b"\n") {
                break 'session;
            }
        }

        if last_hb.elapsed() >= Duration::from_secs(2) {
            if !write_tcp_line(&mut stream, b"{\"t\":\"hb\"}\n") {
                break 'session;
            }
            last_hb = Instant::now();
        }

        match stream.read(&mut chunk) {
            Ok(0) => break,
            Ok(n) => {
                rx_buf.extend_from_slice(&chunk[..n]);
                if rx_buf.len() > 8192 {
                    rx_buf.clear();
                    continue;
                }

                let mut pending_master: Option<(u8, bool)> = None;
                let mut pending_mic: Option<(Option<u8>, bool)> = None;

                while let Some(nl_pos) = rx_buf.iter().position(|&b| b == b'\n') {
                    let line_bytes: Vec<u8> = rx_buf.drain(..=nl_pos).collect();
                    if let Ok(line_str) = std::str::from_utf8(&line_bytes) {
                        let trimmed = line_str.trim();
                        if !trimmed.is_empty() {
                            if let Ok(v) = serde_json::from_str::<Value>(trimmed) {
                                if handle_rx_packet(
                                    state,
                                    DeviceTransport::AndroidUsb,
                                    &v,
                                    &mut synced_cfg,
                                    &mut pending_master,
                                    &mut pending_mic,
                                ) {
                                    verified = true;
                                    last_rx = Instant::now();
                                }
                            }
                        }
                    }
                }

                if let Some(m) = pending_master {
                    if Some(m) != last_master {
                        set_system_volume(m.0, m.1);
                        last_master = Some(m);
                    }
                }
                if let Some(m) = pending_mic {
                    if Some(m) != last_mic {
                        set_mic_volume(m.0, m.1);
                        last_mic = Some(m);
                    }
                }

                if verified && !synced_initial {
                    synced_initial = true;
                    let pkts = build_initial_sync_packets(state);
                    let mut guard = state.lock().unwrap();
                    guard.usb_tx_queue.extend(pkts);
                }
            }
            Err(ref e) if matches!(e.kind(), ErrorKind::TimedOut | ErrorKind::WouldBlock) => {}
            Err(_) => break,
        }
    }

    let mut guard = state.lock().unwrap();
    guard.status.usb_connected = false;
    guard.status.usb_fw_version = None;
    guard.usb_tx_queue.clear();
}

pub fn start_usb_bridge(state: SharedState) {
    start_adb_reverse_watcher(state.clone());

    thread::spawn(move || {
        let Ok(listener) = TcpListener::bind(("127.0.0.1", USB_BRIDGE_PORT)) else {
            return;
        };
        for stream in listener.incoming().flatten() {
            handle_usb_client(&state, stream);
        }
    });
}
