use crate::actions::{execute_deck_action, set_system_volume, trigger_media};
use crate::state::{save_config, SharedState};
use serde_json::Value;
use std::io::{BufRead, BufReader, Write};
use std::thread;
use std::time::{Duration, Instant};

pub fn start_serial_worker(state: SharedState) {
    thread::spawn(move || loop {
        let (preferred, baud) = {
            let mut guard = state.lock().unwrap();
            guard.reconnect_requested = false;
            let ports: Vec<String> = serialport::available_ports()
                .map(|list| list.into_iter().map(|p| p.port_name).collect())
                .unwrap_or_default();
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
            if try_port_session(&state, &port_name, baud) {
                connected_any = true;
                break;
            }
        }

        if !connected_any {
            thread::sleep(Duration::from_millis(1200));
        }
    });
}

fn try_port_session(state: &SharedState, port_name: &str, baud: u32) -> bool {
    let Ok(mut port) = serialport::new(port_name, baud)
        .timeout(Duration::from_millis(80))
        .open()
    else {
        return false;
    };

    let _ = port.write_all(b"{\"t\":\"hb\"}\n{\"t\":\"cfg_get\"}\n");
    let _ = port.flush();

    let Ok(read_port) = port.try_clone() else {
        return false;
    };
    let mut reader = BufReader::new(read_port);
    let mut line = String::new();
    let mut last_hb = Instant::now();
    let mut verified_enderdeck = false;

    loop {
        if state.lock().unwrap().reconnect_requested {
            break;
        }

        // Flush outgoing queue
        let pending: Vec<String> = {
            let mut guard = state.lock().unwrap();
            std::mem::take(&mut guard.tx_queue)
        };
        for pkt in pending {
            if port.write_all(pkt.as_bytes()).is_err() || port.write_all(b"\n").is_err() {
                return verified_enderdeck;
            }
        }
        let _ = port.flush();

        if last_hb.elapsed() >= Duration::from_secs(2) {
            if port.write_all(b"{\"t\":\"hb\"}\n").is_err() {
                return verified_enderdeck;
            }
            last_hb = Instant::now();
        }

        line.clear();
        match reader.read_line(&mut line) {
            Ok(0) => break,
            Ok(_) => {
                let trimmed = line.trim();
                if let Ok(v) = serde_json::from_str::<Value>(trimmed) {
                    if handle_rx_packet(state, port_name, &v) {
                        verified_enderdeck = true;
                    }
                }
            }
            Err(ref e) if e.kind() == std::io::ErrorKind::TimedOut => {}
            Err(_) => break,
        }
    }

    verified_enderdeck
}

fn handle_rx_packet(state: &SharedState, port_name: &str, v: &Value) -> bool {
    let t = v.get("t").and_then(|x| x.as_str()).unwrap_or("");
    match t {
        "hello" => {
            let mut guard = state.lock().unwrap();
            guard.status.connected = true;
            guard.status.port = Some(port_name.to_string());
            guard.status.fw_version = v.get("fw").and_then(|x| x.as_str()).map(|s| s.to_string());
            guard.tx_queue.push("{\"t\":\"cfg_get\"}".to_string());
            true
        }
        "cfg_sync" => {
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
            save_config(&guard.config);
            true
        }
        "btn" => {
            let id = v.get("id").and_then(|x| x.as_str()).unwrap_or("");
            let ev = v.get("ev").and_then(|x| x.as_str()).unwrap_or("click");
            let action = {
                let guard = state.lock().unwrap();
                guard
                    .config
                    .buttons
                    .iter()
                    .find(|b| b.id == id)
                    .map(|b| (b.action_type.clone(), b.action_value.clone()))
            };
            if let Some((at, av)) = action {
                execute_deck_action(&at, &av, ev);
            }
            true
        }
        "vol_set" => {
            let vol = v.get("v").and_then(|x| x.as_u64()).unwrap_or(50) as u8;
            let muted = v.get("m").and_then(|x| x.as_u64()).unwrap_or(0) != 0;
            set_system_volume(vol, muted);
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
            let mut guard = state.lock().unwrap();
            if let Some(ag) = guard.agents.get_mut(id) {
                ag.decision = Some(act.to_string());
                ag.state = if act == "confirm" { "run" } else { "idle" }.to_string();
            }
            true
        }
        _ => false,
    }
}
