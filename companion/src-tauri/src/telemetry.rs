use crate::actions::{get_mic_volume, get_system_volume};
use crate::state::SharedState;
use chrono::Local;
use serde_json::json;
use std::thread;
use std::time::Duration;
use sysinfo::{Disks, Networks, System};

pub fn start_telemetry_worker(state: SharedState) {
    thread::spawn(move || {
        let mut sys = System::new_all();
        let mut networks = Networks::new_with_refreshed_list();
        let mut disks = Disks::new_with_refreshed_list();
        let mut last_track_pkt = String::new();
        let mut last_vol_pkt = String::new();
        let mut last_mic_pkt = String::new();
        let mut last_mix_list_pkt = String::new();
        let mut track_tick: u32 = 0;

        loop {
            thread::sleep(Duration::from_secs(1));
            sys.refresh_cpu_usage();
            sys.refresh_memory();
            networks.refresh(true);
            disks.refresh(true);

            let cpu = sys.global_cpu_usage().round().clamp(0.0, 100.0) as u8;
            let total_mem = sys.total_memory().max(1);
            let ram = ((sys.used_memory() * 100) / total_mem).min(100) as u8;

            let (mut total_space, mut avail_space) = (0u64, 0u64);
            for d in disks.list() {
                total_space += d.total_space();
                avail_space += d.available_space();
            }
            let disk_pct = if total_space > 0 {
                (((total_space - avail_space) * 100) / total_space).min(100) as u8
            } else {
                0
            };

            let (mut rx_b, mut tx_b) = (0u64, 0u64);
            for (_, data) in &networks {
                rx_b += data.received();
                tx_b += data.transmitted();
            }
            let rx_mbps = (rx_b / (1024 * 1024)).min(999) as u16;
            let tx_mbps = (tx_b / (1024 * 1024)).min(999) as u16;
            let procs = sys.processes().len().min(9999) as u16;

            let now = Local::now();
            let hm = now.format("%H:%M").to_string();
            let dt = now.format("%a %d %b").to_string();

            let now_playing = crate::media_session::get_now_playing();
            let is_playing = now_playing.as_ref().map(|np| np.playing).unwrap_or(false);
            let track_pkt = if let Some(np) = now_playing {
                json!({
                    "t": "track",
                    "title": np.title,
                    "artist": np.artist,
                    "pct": np.pct,
                    "pos_ms": np.pos_ms,
                    "dur_ms": np.dur_ms,
                    "play": if np.playing { 1 } else { 0 }
                })
                .to_string()
            } else {
                json!({
                    "t": "track",
                    "title": "No Track Playing",
                    "artist": "EnderDeck Media",
                    "pct": 0,
                    "pos_ms": 0,
                    "dur_ms": 0,
                    "play": 0
                })
                .to_string()
            };
            track_tick = track_tick.wrapping_add(1);

            let (connected, usb_connected, skip_audio) = {
                let guard = state.lock().unwrap();
                let skip = guard
                    .last_tft_audio_rx
                    .map(|t| t.elapsed() < Duration::from_millis(1500))
                    .unwrap_or(false);
                (guard.any_connected(), guard.status.usb_connected, skip)
            };

            let (vol_pkt_opt, mic_pkt_opt) = if connected && !skip_audio {
                let master = get_system_volume();
                let mic = get_mic_volume();
                let v_pkt = master.map(|(mv, mm)| {
                    let mic_m = mic.map(|x| x.1).unwrap_or(false);
                    json!({
                        "t": "vol",
                        "v": mv,
                        "m": if mm { 1 } else { 0 },
                        "mic": if mic_m { 1 } else { 0 },
                        "play": if is_playing { 1 } else { 0 }
                    })
                    .to_string()
                });
                let m_pkt = mic.map(|(mic_v, mic_m)| {
                    json!({
                        "t": "mix",
                        "ch": 1,
                        "v": mic_v,
                        "m": if mic_m { 1 } else { 0 }
                    })
                    .to_string()
                });
                (v_pkt, m_pkt)
            } else {
                (None, None)
            };

            let mix_list_pkt_opt = if usb_connected && !skip_audio {
                let chs = crate::actions::get_active_mixer_channels();
                Some(
                    json!({
                        "t": "mix_list",
                        "chs": chs
                    })
                    .to_string(),
                )
            } else {
                None
            };

            let mut guard = state.lock().unwrap();
            if guard.any_connected() {
                let sys_pkt = json!({
                    "t": "sys",
                    "cpu": cpu,
                    "ram": ram,
                    "gpu": 0,
                    "tmp": 48,
                    "disk": disk_pct,
                    "rx": rx_mbps,
                    "tx": tx_mbps,
                    "procs": procs
                })
                .to_string();
                let time_pkt = json!({
                    "t": "time",
                    "hm": hm,
                    "dt": dt
                })
                .to_string();
                guard.push_tx(sys_pkt);
                guard.push_tx(time_pkt);
                if track_pkt != last_track_pkt || (track_tick % 3 == 0) {
                    last_track_pkt = track_pkt.clone();
                    guard.push_tx(track_pkt);
                }
                if let Some(vp) = vol_pkt_opt {
                    if vp != last_vol_pkt {
                        last_vol_pkt = vp.clone();
                        guard.push_tx(vp);
                    }
                }
                if let Some(mp) = mic_pkt_opt {
                    if mp != last_mic_pkt {
                        last_mic_pkt = mp.clone();
                        guard.push_tx(mp);
                    }
                }
                if let Some(mlp) = mix_list_pkt_opt {
                    if mlp != last_mix_list_pkt {
                        last_mix_list_pkt = mlp.clone();
                        guard.push_usb_tx(mlp);
                    }
                }
            } else {
                last_track_pkt.clear();
                last_vol_pkt.clear();
                last_mic_pkt.clear();
                last_mix_list_pkt.clear();
            }
        }
    });
}
