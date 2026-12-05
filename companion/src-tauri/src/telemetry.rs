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

        loop {
            thread::sleep(Duration::from_secs(1));
            sys.refresh_cpu_usage();
            sys.refresh_memory();
            networks.refresh();
            disks.refresh();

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

            let mut guard = state.lock().unwrap();
            if guard.status.connected {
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
                guard.tx_queue.push(sys_pkt);
                guard.tx_queue.push(time_pkt);
            }
        }
    });
}
