use crate::actions::{
    execute_deck_action, get_active_mixer_channels, get_mic_volume, get_system_volume,
    set_mic_volume, set_system_volume, trigger_media,
};
use crate::state::{save_config, AgentLogEntry, MobilePage, SharedState};
use chrono::Local;
use serde_json::{json, Value};
use std::io::{ErrorKind, Read, Write};
use std::thread;
use std::time::{Duration, Instant};

fn write_packet(port: &mut Box<dyn serialport::SerialPort>, data: &[u8]) -> bool {
    for attempt in 0..2 {
        match port.write_all(data) {
            Ok(()) => return true,
            Err(ref e)
                if attempt == 0
                    && matches!(e.kind(), ErrorKind::TimedOut | ErrorKind::Interrupted) =>
            {
                thread::sleep(Duration::from_millis(5));
            }
            Err(_) => return false,
        }
    }
    false
}

fn filter_and_prioritize_ports(ports: Vec<String>) -> Vec<String> {
    #[cfg(target_os = "macos")]
    {
        let mut filtered: Vec<String> = ports
            .into_iter()
            .filter(|p| {
                let lower = p.to_lowercase();
                if lower.starts_with("/dev/tty.") {
                    return false;
                }
                !["bluetooth", "debug-console", "wlan-debug", "beats", "airpods"]
                    .iter()
                    .any(|noise| lower.contains(noise))
            })
            .collect();
        filtered.sort_by_key(|p| {
            let lower = p.to_lowercase();
            let is_usb_ttl = [
                "usbserial",
                "usbmodem",
                "slab_usbtouart",
                "wchusbserial",
                "ch34",
            ]
            .iter()
            .any(|k| lower.contains(k));
            (!is_usb_ttl, lower)
        });
        filtered
    }
    #[cfg(not(target_os = "macos"))]
    {
        ports
    }
}

pub fn start_serial_worker(state: SharedState) {
    thread::spawn(move || loop {
        let (preferred, baud) = {
            let mut guard = state.lock().unwrap();
            guard.reconnect_requested = false;
            guard.tx_queue.clear();
            let raw_ports: Vec<String> = serialport::available_ports()
                .map(|list| list.into_iter().map(|p| p.port_name).collect())
                .unwrap_or_default();
            let ports = filter_and_prioritize_ports(raw_ports);
            guard.status.available_ports = ports.clone();
            guard.status.connected = false;
            guard.status.port = None;
            (guard.config.preferred_port.clone(), guard.config.baud_rate)
        };

        let candidates: Vec<String> = if let Some(p) = preferred {
            vec![p]
        } else {
            state.lock().unwrap().status.available_ports.clone()
        };

        let mut connected_any = false;
        for port_name in candidates {
            if state.lock().unwrap().reconnect_requested {
                break;
            }
            if try_port_session(&state, &port_name, baud) {
                connected_any = true;
                break;
            }
        }

        thread::sleep(Duration::from_millis(if connected_any { 150 } else { 800 }));
    });
}

fn try_port_session(state: &SharedState, port_name: &str, baud: u32) -> bool {
    let Ok(mut port) = serialport::new(port_name, baud)
        .timeout(Duration::from_millis(50))
        .open()
    else {
        return false;
    };

    {
        let mut guard = state.lock().unwrap();
        guard.tx_queue.clear();
    }

    if !write_packet(&mut port, b"{\"t\":\"hb\"}\n{\"t\":\"cfg_get\"}\n") {
        return false;
    }

    let session_start = Instant::now();
    let mut last_rx = Instant::now();
    let mut last_hb = Instant::now();
    let mut verified_enderdeck = false;
    let mut notified_connected = false;
    let mut synced_cfg = false;
    let mut synced_initial = false;

    let mut last_master: Option<(u8, bool)> = None;
    let mut last_mic: Option<(Option<u8>, bool)> = None;

    let mut rx_buf: Vec<u8> = Vec::with_capacity(512);
    let mut chunk = [0u8; 256];

    'session: loop {
        if state.lock().unwrap().reconnect_requested {
            break;
        }

        if !verified_enderdeck && session_start.elapsed() >= Duration::from_secs(3) {
            break;
        }

        if verified_enderdeck && last_rx.elapsed() >= Duration::from_secs(12) {
            break;
        }

        let pending: Vec<String> = {
            let mut guard = state.lock().unwrap();
            std::mem::take(&mut guard.tx_queue)
        };
        for pkt in pending {
            if !write_packet(&mut port, pkt.as_bytes()) || !write_packet(&mut port, b"\n") {
                break 'session;
            }
        }

        if last_hb.elapsed() >= Duration::from_secs(2) {
            if !write_packet(&mut port, b"{\"t\":\"hb\"}\n") {
                break 'session;
            }
            last_hb = Instant::now();
        }

        match port.read(&mut chunk) {
            Ok(0) => {}
            Ok(n) => {
                rx_buf.extend_from_slice(&chunk[..n]);
                if rx_buf.len() > 4096 {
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
                                    DeviceTransport::Serial(port_name),
                                    &v,
                                    &mut synced_cfg,
                                    &mut pending_master,
                                    &mut pending_mic,
                                    &mut pending_dyn_mix,
                                ) {
                                    verified_enderdeck = true;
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

                if verified_enderdeck && !notified_connected {
                    notified_connected = true;
                    crate::notifications::notify_if_enabled(
                        state,
                        "EnderDeck TFT35 Connected",
                        &format!("Connected on {}", port_name),
                    );
                }

                if verified_enderdeck && !synced_initial {
                    synced_initial = true;
                    let pkts = build_initial_sync_packets(state);
                    let mut guard = state.lock().unwrap();
                    guard.tx_queue.extend(pkts);
                }
            }
            Err(ref e) if e.kind() == ErrorKind::TimedOut => {}
            Err(_) => break,
        }
    }

    if notified_connected {
        crate::notifications::notify_if_enabled(
            state,
            "EnderDeck TFT35 Disconnected",
            &format!("Disconnected from {}", port_name),
        );
    }

    verified_enderdeck
}

pub(crate) enum DeviceTransport<'a> {
    Serial(&'a str),
    AndroidUsb,
}

pub(crate) fn build_initial_sync_packets(state: &SharedState) -> Vec<String> {
    let mut pkts: Vec<String> = Vec::new();
    {
        let guard = state.lock().unwrap();
        for b in &guard.config.buttons {
            pkts.push(
                json!({
                    "t": "btn_set",
                    "p": b.page,
                    "i": b.index,
                    "id": b.id,
                    "lbl": b.label,
                    "col": b.color,
                    "on": 0
                })
                .to_string(),
            );
        }
        for ag in guard.agents.values() {
            pkts.push(
                json!({
                    "t": "agent",
                    "id": ag.id,
                    "name": ag.name,
                    "kind": ag.kind,
                    "model": ag.model,
                    "st": ag.state,
                    "msg": ag.msg
                })
                .to_string(),
            );
        }
    }

    let master = get_system_volume();
    let mic = get_mic_volume();
    if let Some((mv, mm)) = master {
        let mic_m = mic.map(|x| x.1).unwrap_or(false);
        pkts.push(
            json!({
                "t": "vol",
                "v": mv,
                "m": if mm { 1 } else { 0 },
                "mic": if mic_m { 1 } else { 0 },
                "play": 0
            })
            .to_string(),
        );
    }
    if let Some((mic_v, mic_m)) = mic {
        pkts.push(
            json!({
                "t": "mix",
                "ch": 1,
                "v": mic_v,
                "m": if mic_m { 1 } else { 0 }
            })
            .to_string(),
        );
    }
    pkts
}

pub(crate) fn build_mobile_deck_packets(pages: &[MobilePage]) -> Vec<String> {
    let mut pkts: Vec<String> = Vec::new();
    let page_meta: Vec<Value> = pages
        .iter()
        .enumerate()
        .map(|(idx, p)| {
            json!({
                "p": idx,
                "name": p.name,
                "cols": p.cols,
                "rows": p.rows
            })
        })
        .collect();
    pkts.push(
        json!({
            "t": "deck_layout",
            "pages": page_meta
        })
        .to_string(),
    );

    for (p_idx, page) in pages.iter().enumerate() {
        for b in &page.buttons {
            pkts.push(
                json!({
                    "t": "btn_set",
                    "p": p_idx,
                    "i": b.index,
                    "id": b.id,
                    "lbl": b.label,
                    "col": b.color,
                    "on": 0
                })
                .to_string(),
            );
        }
    }
    pkts
}

pub(crate) fn build_mobile_initial_sync_packets(state: &SharedState) -> Vec<String> {
    let mut pkts: Vec<String> = Vec::new();
    {
        let guard = state.lock().unwrap();
        pkts.extend(build_mobile_deck_packets(&guard.config.mobile_pages));
        for ag in guard.agents.values() {
            pkts.push(
                json!({
                    "t": "agent",
                    "id": ag.id,
                    "name": ag.name,
                    "kind": ag.kind,
                    "model": ag.model,
                    "st": ag.state,
                    "msg": ag.msg
                })
                .to_string(),
            );
            for entry in &ag.logs {
                pkts.push(
                    json!({
                        "t": "agent_log",
                        "id": ag.id,
                        "ts": entry.ts,
                        "st": entry.state,
                        "line": entry.line
                    })
                    .to_string(),
                );
            }
        }
    }

    let chs = get_active_mixer_channels();
    pkts.push(
        json!({
            "t": "mix_list",
            "chs": chs
        })
        .to_string(),
    );

    if let Some((mv, mm)) = get_system_volume() {
        let mic_m = get_mic_volume().map(|x| x.1).unwrap_or(false);
        pkts.push(
            json!({
                "t": "vol",
                "v": mv,
                "m": if mm { 1 } else { 0 },
                "mic": if mic_m { 1 } else { 0 },
                "play": 0
            })
            .to_string(),
        );
    }

    pkts
}

pub(crate) fn handle_rx_packet(
    state: &SharedState,
    transport: DeviceTransport<'_>,
    v: &Value,
    synced_cfg: &mut bool,
    pending_master: &mut Option<(u8, bool)>,
    pending_mic: &mut Option<(Option<u8>, bool)>,
    pending_dyn_mix: &mut Option<(String, u8, bool)>,
) -> bool {
    let t = v.get("t").and_then(|x| x.as_str()).unwrap_or("");
    let recognized = matches!(
        t,
        "hello" | "cfg_sync" | "btn" | "vol_set" | "mix_set" | "media" | "agent_resp"
    );
    if !recognized {
        return false;
    }

    {
        let mut guard = state.lock().unwrap();
        let fw = v.get("fw").and_then(|x| x.as_str()).map(|s| s.to_string());
        match transport {
            DeviceTransport::Serial(port_name) => {
                guard.status.connected = true;
                guard.status.port = Some(port_name.to_string());
                if t == "hello" {
                    guard.status.fw_version = fw;
                    if !*synced_cfg {
                        guard.tx_queue.push("{\"t\":\"cfg_get\"}".to_string());
                    }
                }
            }
            DeviceTransport::AndroidUsb => {
                guard.status.usb_connected = true;
                if t == "hello" {
                    guard.status.usb_fw_version = fw;
                    if !*synced_cfg {
                        guard.usb_tx_queue.push("{\"t\":\"cfg_get\"}".to_string());
                    }
                }
            }
        }
    }

    match t {
        "hello" => true,
        "cfg_sync" => {
            *synced_cfg = true;
            let mut guard = state.lock().unwrap();
            if let Some(b) = v.get("bright").and_then(|x| x.as_u64()) {
                guard.config.tft.bright = b as u8;
            }
            if let Some(x) = v.get("led_en").and_then(|x| x.as_u64()) {
                guard.config.tft.led_en = x != 0;
            }
            if let Some(x) = v.get("led_mode").and_then(|x| x.as_u64()) {
                guard.config.tft.led_mode = x as u8;
            }
            if let Some(x) = v.get("beep_m").and_then(|x| x.as_u64()) {
                guard.config.tft.beep_m = x != 0;
            }
            if let Some(x) = v.get("beep_t").and_then(|x| x.as_u64()) {
                guard.config.tft.beep_t = x != 0;
            }
            if let Some(x) = v.get("beep_e").and_then(|x| x.as_u64()) {
                guard.config.tft.beep_e = x != 0;
            }
            if let Some(x) = v.get("beep_a").and_then(|x| x.as_u64()) {
                guard.config.tft.beep_a = x != 0;
            }
            if let Some(x) = v.get("style").and_then(|x| x.as_u64()) {
                guard.config.tft.style = x as u8;
            }
            if let Some(x) = v.get("dim").and_then(|x| x.as_u64()) {
                guard.config.tft.dim = x as u8;
            }
            if let Some(x) = v.get("knob").and_then(|x| x.as_u64()) {
                guard.config.tft.knob = x as u8;
            }
            if let Some(x) = v.get("start_mod").and_then(|x| x.as_u64()) {
                guard.config.tft.start_mod = (x as u8).min(5);
            }
            if let Some(x) = v.get("start_page").and_then(|x| x.as_u64()) {
                guard.config.tft.start_page = (x as u8).min(1);
            }
            save_config(&guard.config);
            true
        }
        "btn" => {
            let id = v.get("id").and_then(|x| x.as_str()).unwrap_or("");
            let ev = v.get("ev").and_then(|x| x.as_str()).unwrap_or("click");
            let is_android = matches!(transport, DeviceTransport::AndroidUsb);
            let action = {
                let guard = state.lock().unwrap();
                let mobile_hit = if is_android {
                    guard
                        .config
                        .mobile_pages
                        .iter()
                        .flat_map(|p| p.buttons.iter())
                        .find(|b| b.id == id)
                        .map(|b| (b.action_type.clone(), b.action_value.clone()))
                } else {
                    None
                };
                mobile_hit.or_else(|| {
                    guard
                        .config
                        .buttons
                        .iter()
                        .find(|b| b.id == id)
                        .map(|b| (b.action_type.clone(), b.action_value.clone()))
                })
            };
            if let Some((at, av)) = action {
                execute_deck_action(&at, &av, ev);
            }
            true
        }
        "vol_set" => {
            let vol = v.get("v").and_then(|x| x.as_u64()).unwrap_or(50) as u8;
            let muted = v.get("m").and_then(|x| x.as_u64()).unwrap_or(0) != 0;
            *pending_master = Some((vol, muted));
            if let Some(mic) = v.get("mic").and_then(|x| x.as_u64()) {
                let prev_vol = pending_mic.and_then(|p| p.0);
                *pending_mic = Some((prev_vol, mic != 0));
            }
            state.lock().unwrap().last_tft_audio_rx = Some(Instant::now());
            true
        }
        "mix_set" => {
            let ch = v.get("ch").and_then(|x| x.as_u64()).unwrap_or(0);
            let vol = v.get("v").and_then(|x| x.as_u64()).unwrap_or(50) as u8;
            let muted = v.get("m").and_then(|x| x.as_u64()).unwrap_or(0) != 0;
            if let Some(id) = v.get("id").and_then(|x| x.as_str()) {
                *pending_dyn_mix = Some((id.to_string(), vol, muted));
            } else if ch == 0 {
                *pending_master = Some((vol, muted));
            } else if ch == 1 {
                *pending_mic = Some((Some(vol), muted));
            }
            state.lock().unwrap().last_tft_audio_rx = Some(Instant::now());
            true
        }
        "media" => {
            let cmd = v.get("cmd").and_then(|x| x.as_str()).unwrap_or("play");
            trigger_media(cmd);
            true
        }
        "agent_resp" => {
            let id = v.get("id").and_then(|x| x.as_str()).unwrap_or("");
            let act = v.get("act").and_then(|x| x.as_str()).unwrap_or("deny");
            let ts = Local::now().format("%H:%M:%S").to_string();
            let mut guard = state.lock().unwrap();
            let mut log_pkt: Option<String> = None;
            if let Some(ag) = guard.agents.get_mut(id) {
                ag.decision = Some(act.to_string());
                ag.state = if act == "confirm" { "run" } else { "idle" }.to_string();
                let line = format!("> [USER] {act}");
                ag.logs.push(AgentLogEntry {
                    ts: ts.clone(),
                    state: ag.state.clone(),
                    line: line.clone(),
                });
                if ag.logs.len() > 40 {
                    let excess = ag.logs.len() - 40;
                    ag.logs.drain(0..excess);
                }
                log_pkt = Some(
                    json!({
                        "t": "agent_log",
                        "id": id,
                        "ts": ts,
                        "st": ag.state,
                        "line": line
                    })
                    .to_string(),
                );
            }
            if let Some(pkt) = log_pkt {
                guard.push_usb_tx(pkt);
            }
            true
        }
        _ => false,
    }
}
