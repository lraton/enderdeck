use crate::actions::{set_mic_volume, set_mixer_channel_by_id, set_system_volume};
use crate::serial_bridge::{build_mobile_initial_sync_packets, handle_rx_packet, DeviceTransport};
use crate::state::SharedState;
use serde_json::Value;
use std::collections::HashSet;
use std::env;
use std::fs;
use std::io::{ErrorKind, Read, Write};
use std::net::{TcpListener, TcpStream};
#[cfg(target_os = "windows")]
use std::os::windows::process::CommandExt;
use std::path::PathBuf;
use std::process::Command;
use std::thread;
use std::time::{Duration, Instant};

pub const USB_BRIDGE_PORT: u16 = 17351;

fn hide_window(cmd: &mut Command) {
    #[cfg(target_os = "windows")]
    {
        cmd.creation_flags(0x08000000);
    }
    #[cfg(not(target_os = "windows"))]
    {
        let _ = cmd;
    }
}

pub fn managed_platform_tools_base() -> PathBuf {
    dirs::config_dir()
        .unwrap_or_else(|| PathBuf::from("."))
        .join("enderdeck")
}

pub fn managed_adb_path() -> PathBuf {
    let bin_name = if cfg!(windows) { "adb.exe" } else { "adb" };
    managed_platform_tools_base()
        .join("platform-tools")
        .join(bin_name)
}

pub fn find_adb_binary() -> Option<PathBuf> {
    let managed = managed_adb_path();
    if managed.is_file() {
        return Some(managed);
    }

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
    if let Some(android_home) =
        env::var_os("ANDROID_HOME").or_else(|| env::var_os("ANDROID_SDK_ROOT"))
    {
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

pub fn install_adb_tools(state: &SharedState) -> Result<String, String> {
    let base = managed_platform_tools_base();
    fs::create_dir_all(&base).map_err(|e| format!("Failed to create folder: {e}"))?;
    let zip_path = base.join("platform-tools.zip");

    #[cfg(target_os = "windows")]
    {
        let ps_cmd = format!(
            "$ProgressPreference='SilentlyContinue'; Invoke-WebRequest -Uri 'https://dl.google.com/android/repository/platform-tools-latest-windows.zip' -OutFile '{}'; Expand-Archive -Path '{}' -DestinationPath '{}' -Force; Remove-Item '{}' -Force",
            zip_path.display(),
            zip_path.display(),
            base.display(),
            zip_path.display()
        );
        let mut cmd = Command::new("powershell");
        cmd.args(["-NoProfile", "-NonInteractive", "-Command", &ps_cmd]);
        hide_window(&mut cmd);
        let out = cmd
            .output()
            .map_err(|e| format!("Failed to launch PowerShell: {e}"))?;
        if !out.status.success() {
            let err = String::from_utf8_lossy(&out.stderr);
            return Err(format!("Platform-Tools download failed: {}", err.trim()));
        }
    }

    #[cfg(target_os = "macos")]
    {
        let sh_cmd = format!(
            "curl -fsSL 'https://dl.google.com/android/repository/platform-tools-latest-darwin.zip' -o '{}' && unzip -oq '{}' -d '{}' && rm -f '{}'",
            zip_path.display(),
            zip_path.display(),
            base.display(),
            zip_path.display()
        );
        let out = Command::new("sh")
            .args(["-c", &sh_cmd])
            .output()
            .map_err(|e| format!("Failed to run curl/unzip: {e}"))?;
        if !out.status.success() {
            let err = String::from_utf8_lossy(&out.stderr);
            return Err(format!("Platform-Tools download failed: {}", err.trim()));
        }
    }

    #[cfg(target_os = "linux")]
    {
        let sh_cmd = format!(
            "curl -fsSL 'https://dl.google.com/android/repository/platform-tools-latest-linux.zip' -o '{}' && unzip -oq '{}' -d '{}' && rm -f '{}'",
            zip_path.display(),
            zip_path.display(),
            base.display(),
            zip_path.display()
        );
        let out = Command::new("sh")
            .args(["-c", &sh_cmd])
            .output()
            .map_err(|e| format!("Failed to run curl/unzip: {e}"))?;
        if !out.status.success() {
            let err = String::from_utf8_lossy(&out.stderr);
            return Err(format!("Platform-Tools download failed: {}", err.trim()));
        }
    }

    let adb = managed_adb_path();
    if !adb.is_file() {
        return Err("ADB binary missing after extracting platform-tools".into());
    }

    {
        let mut guard = state.lock().unwrap();
        guard.status.adb_available = true;
        if !guard.status.usb_connected {
            guard.status.usb_state = "waiting".to_string();
        }
    }

    Ok(adb.to_string_lossy().to_string())
}

pub fn update_android_apk_via_adb(apk_url: &str, serial: Option<&str>) -> Result<String, String> {
    if !apk_url.starts_with("https://") {
        return Err("APK URL must start with https://".into());
    }
    let adb = find_adb_binary()
        .ok_or_else(|| "ADB not found. Install Android ADB Tools first.".to_string())?;
    let base = managed_platform_tools_base();
    fs::create_dir_all(&base).map_err(|e| format!("Failed to create folder: {e}"))?;
    let apk_path = base.join("EnderDeck-Mobile-update.apk");

    #[cfg(target_os = "windows")]
    {
        let ps_cmd = format!(
            "$ProgressPreference='SilentlyContinue'; Invoke-WebRequest -Uri '{}' -OutFile '{}'",
            apk_url.replace('\'', "''"),
            apk_path.display().to_string().replace('\'', "''")
        );
        let mut cmd = Command::new("powershell");
        cmd.args(["-NoProfile", "-NonInteractive", "-Command", &ps_cmd]);
        hide_window(&mut cmd);
        let out = cmd
            .output()
            .map_err(|e| format!("Failed to launch PowerShell: {e}"))?;
        if !out.status.success() {
            let err = String::from_utf8_lossy(&out.stderr);
            return Err(format!("APK download failed: {}", err.trim()));
        }
    }

    #[cfg(not(target_os = "windows"))]
    {
        let out = Command::new("curl")
            .args(["-fsSL", apk_url, "-o"])
            .arg(&apk_path)
            .output()
            .map_err(|e| format!("Failed to run curl: {e}"))?;
        if !out.status.success() {
            let err = String::from_utf8_lossy(&out.stderr);
            return Err(format!("APK download failed: {}", err.trim()));
        }
    }

    if !apk_path.is_file() {
        return Err("Downloaded APK file is missing".into());
    }

    let mut adb_cmd = Command::new(&adb);
    if let Some(s) = serial.filter(|s| !s.is_empty()) {
        adb_cmd.args(["-s", s]);
    }
    adb_cmd.arg("install").arg("-r").arg(&apk_path);
    hide_window(&mut adb_cmd);

    let out = adb_cmd
        .output()
        .map_err(|e| format!("Failed to run adb install: {e}"))?;
    let _ = fs::remove_file(&apk_path);

    let stdout = String::from_utf8_lossy(&out.stdout);
    let stderr = String::from_utf8_lossy(&out.stderr);
    if !out.status.success() || !stdout.contains("Success") {
        let msg = if !stderr.trim().is_empty() {
            stderr.trim().to_string()
        } else {
            stdout.trim().to_string()
        };
        return Err(format!("adb install failed: {msg}"));
    }

    Ok("Android app updated via USB".into())
}

fn parse_adb_devices(output: &str) -> (Vec<String>, Vec<String>) {
    let mut online = Vec::new();
    let mut unauthorized = Vec::new();

    for line in output.lines().skip(1) {
        let mut parts = line.split_whitespace();
        let Some(serial) = parts.next() else {
            continue;
        };
        let Some(status) = parts.next() else {
            continue;
        };
        match status {
            "device" => online.push(serial.to_string()),
            "unauthorized" => unauthorized.push(serial.to_string()),
            _ => {}
        }
    }

    (online, unauthorized)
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
                if !guard.status.usb_connected {
                    guard.status.usb_state = "no_adb".to_string();
                }
                reversed_serials.clear();
                drop(guard);
                thread::sleep(Duration::from_secs(3));
                continue;
            };

            {
                state.lock().unwrap().status.adb_available = true;
            }

            let mut dev_cmd = Command::new(&adb);
            dev_cmd.arg("devices");
            hide_window(&mut dev_cmd);
            let (online, unauthorized) = dev_cmd
                .output()
                .ok()
                .filter(|o| o.status.success())
                .map(|o| parse_adb_devices(&String::from_utf8_lossy(&o.stdout)))
                .unwrap_or_default();

            reversed_serials.retain(|s| online.contains(s));
            let is_usb_connected = state.lock().unwrap().status.usb_connected;

            if !online.is_empty() {
                for serial in &online {
                    if !reversed_serials.contains(serial) || !is_usb_connected {
                        let mut rev_cmd = Command::new(&adb);
                        rev_cmd.args(["-s", serial, "reverse", &port_spec, &port_spec]);
                        hide_window(&mut rev_cmd);
                        let ok = rev_cmd
                            .output()
                            .map(|o| o.status.success())
                            .unwrap_or(false);
                        if ok {
                            reversed_serials.insert(serial.clone());
                        }
                    }
                }
                let mut guard = state.lock().unwrap();
                guard.status.usb_device = online.first().cloned();
                guard.status.usb_state = if guard.status.usb_connected {
                    "connected".to_string()
                } else {
                    "tunnel_ready".to_string()
                };
            } else if !unauthorized.is_empty() {
                let mut guard = state.lock().unwrap();
                guard.status.usb_device = unauthorized.first().cloned();
                if !guard.status.usb_connected {
                    guard.status.usb_state = "unauthorized".to_string();
                }
            } else {
                let mut guard = state.lock().unwrap();
                guard.status.usb_device = None;
                guard.status.usb_state = if guard.status.usb_connected {
                    "connected".to_string()
                } else {
                    "waiting".to_string()
                };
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
    let mut notified_connected = false;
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
                let mut pending_dyn_mix: Option<(String, u8, bool)> = None;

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
                                    &mut pending_dyn_mix,
                                ) {
                                    verified = true;
                                    last_rx = Instant::now();
                                    state.lock().unwrap().status.usb_state =
                                        "connected".to_string();
                                    if !notified_connected {
                                        notified_connected = true;
                                        crate::notifications::notify_if_enabled(
                                            state,
                                            "Android Phone Connected",
                                            "EnderDeck Mobile connected via USB cable",
                                        );
                                    }
                                }
                            }
                        }
                    }
                }

                if let Some((id, vol, muted)) = pending_dyn_mix {
                    set_mixer_channel_by_id(&id, vol, muted);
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
                    let pkts = build_mobile_initial_sync_packets(state);
                    let mut guard = state.lock().unwrap();
                    guard.usb_tx_queue.extend(pkts);
                }
            }
            Err(ref e) if matches!(e.kind(), ErrorKind::TimedOut | ErrorKind::WouldBlock) => {}
            Err(_) => break,
        }
    }

    if notified_connected {
        crate::notifications::notify_if_enabled(
            state,
            "Android Phone Disconnected",
            "EnderDeck Mobile USB connection closed",
        );
    }

    let mut guard = state.lock().unwrap();
    guard.status.usb_connected = false;
    guard.status.usb_fw_version = None;
    guard.status.usb_state = if guard.status.adb_available {
        "waiting".to_string()
    } else {
        "no_adb".to_string()
    };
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
