use serde::{Deserialize, Serialize};
use std::collections::HashMap;
use std::fs;
use std::path::PathBuf;
use std::sync::{Arc, Mutex};
use std::time::Instant;

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct DeckButton {
    pub page: u8,
    pub index: u8,
    pub id: String,
    pub label: String,
    pub color: u32,
    pub action_type: String,  // "app" | "shell" | "url" | "media" | "none"
    pub action_value: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct MobilePage {
    pub name: String,
    pub cols: u8,
    pub rows: u8,
    pub buttons: Vec<DeckButton>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AgentLogEntry {
    pub ts: String,
    pub state: String,
    pub line: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct TftSettings {
    pub bright: u8,
    pub led_en: bool,
    pub led_mode: u8,
    pub beep_m: bool,
    pub beep_t: bool,
    pub beep_e: bool,
    pub beep_a: bool,
    pub style: u8,
    pub dim: u8,
    pub knob: u8,
    pub baud: u8,
    #[serde(default)]
    pub start_mod: u8,
    #[serde(default)]
    pub start_page: u8,
}

impl Default for TftSettings {
    fn default() -> Self {
        Self {
            bright: 80,
            led_en: true,
            led_mode: 0,
            beep_m: true,
            beep_t: true,
            beep_e: true,
            beep_a: true,
            style: 0,
            dim: 0,
            knob: 0,
            baud: 0,
            start_mod: 0,
            start_page: 0,
        }
    }
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct AgentRecord {
    pub id: String,
    pub name: String,
    pub kind: String,
    pub model: String,
    pub state: String,
    pub msg: String,
    pub decision: Option<String>, // "confirm" | "deny"
    #[serde(default)]
    pub logs: Vec<AgentLogEntry>,
}

fn default_auto_update() -> bool {
    true
}

fn default_device_notifications() -> bool {
    true
}

fn default_mobile_pages() -> Vec<MobilePage> {
    let p0 = [
        ("browser", "Browser", 0x38BDF8, "url", "https://google.com"),
        ("terminal", "Terminal", 0x3FD975, "app", "terminal"),
        ("files", "Files", 0xF59E0B, "app", "files"),
        ("editor", "Editor", 0xA78BFA, "app", "code"),
        ("mail", "Mail", 0x38BDF8, "url", "mailto:"),
        ("music", "Music", 0xEF4444, "media", "play"),
        ("calc", "Calc", 0xF59E0B, "app", "calc"),
        ("settings", "Settings", 0x94A3B8, "none", ""),
    ];
    let p1 = [
        ("git_sync", "Git Sync", 0xF59E0B, "shell", "git status"),
        ("docker", "Docker", 0x38BDF8, "shell", "docker ps"),
        ("build", "Build", 0x3FD975, "none", ""),
        ("tests", "Run Tests", 0xA78BFA, "none", ""),
        ("obs_rec", "OBS Rec", 0xEF4444, "none", ""),
        ("mic_mute", "Mic Mute", 0xEF4444, "media", "mic_mute"),
        ("screenshot", "Snip", 0xF59E0B, "none", ""),
        ("lock_pc", "Lock PC", 0x64748B, "none", ""),
    ];
    let make_btns = |page: u8, defs: &[(&str, &str, u32, &str, &str)]| -> Vec<DeckButton> {
        defs.iter()
            .enumerate()
            .map(|(i, (id, lbl, col, at, av))| DeckButton {
                page,
                index: i as u8,
                id: (*id).to_string(),
                label: (*lbl).to_string(),
                color: *col,
                action_type: (*at).to_string(),
                action_value: (*av).to_string(),
            })
            .collect()
    };
    vec![
        MobilePage {
            name: "Apps".to_string(),
            cols: 4,
            rows: 2,
            buttons: make_btns(0, &p0),
        },
        MobilePage {
            name: "Dev & Media".to_string(),
            cols: 4,
            rows: 2,
            buttons: make_btns(1, &p1),
        },
    ]
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct CompanionConfig {
    pub preferred_port: Option<String>,
    pub baud_rate: u32,
    pub autostart: bool,
    #[serde(default = "default_auto_update")]
    pub auto_update: bool,
    #[serde(default = "default_device_notifications")]
    pub device_notifications: bool,
    pub tft: TftSettings,
    pub buttons: Vec<DeckButton>,
    #[serde(default = "default_mobile_pages")]
    pub mobile_pages: Vec<MobilePage>,
}

impl Default for CompanionConfig {
    fn default() -> Self {
        let p0 = [
            ("browser", "Browser", 0x38BDF8, "url", "https://google.com"),
            ("terminal", "Terminal", 0x3FD975, "app", "terminal"),
            ("files", "Files", 0xF59E0B, "app", "files"),
            ("editor", "Editor", 0xA78BFA, "app", "code"),
            ("mail", "Mail", 0x38BDF8, "url", "mailto:"),
            ("music", "Music", 0xEF4444, "media", "play"),
            ("calc", "Calc", 0xF59E0B, "app", "calc"),
            ("settings", "Settings", 0x94A3B8, "none", ""),
        ];
        let p1 = [
            ("git_sync", "Git Sync", 0xF59E0B, "shell", "git status"),
            ("docker", "Docker", 0x38BDF8, "shell", "docker ps"),
            ("build", "Build", 0x3FD975, "none", ""),
            ("tests", "Run Tests", 0xA78BFA, "none", ""),
            ("obs_rec", "OBS Rec", 0xEF4444, "none", ""),
            ("mic_mute", "Mic Mute", 0xEF4444, "media", "mic_mute"),
            ("screenshot", "Snip", 0xF59E0B, "none", ""),
            ("lock_pc", "Lock PC", 0x64748B, "none", ""),
        ];
        let mut buttons = Vec::with_capacity(16);
        for (i, (id, lbl, col, at, av)) in p0.iter().enumerate() {
            buttons.push(DeckButton {
                page: 0,
                index: i as u8,
                id: (*id).to_string(),
                label: (*lbl).to_string(),
                color: *col,
                action_type: (*at).to_string(),
                action_value: (*av).to_string(),
            });
        }
        for (i, (id, lbl, col, at, av)) in p1.iter().enumerate() {
            buttons.push(DeckButton {
                page: 1,
                index: i as u8,
                id: (*id).to_string(),
                label: (*lbl).to_string(),
                color: *col,
                action_type: (*at).to_string(),
                action_value: (*av).to_string(),
            });
        }
        Self {
            preferred_port: None,
            baud_rate: 115200,
            autostart: false,
            auto_update: true,
            device_notifications: true,
            tft: TftSettings::default(),
            buttons,
            mobile_pages: default_mobile_pages(),
        }
    }
}

#[derive(Debug, Clone, Serialize)]
pub struct ConnectionStatus {
    pub connected: bool,
    pub port: Option<String>,
    pub fw_version: Option<String>,
    pub available_ports: Vec<String>,
    pub usb_connected: bool,
    pub usb_device: Option<String>,
    pub usb_fw_version: Option<String>,
    pub adb_available: bool,
    pub usb_state: String,
}

pub struct AppInner {
    pub config: CompanionConfig,
    pub status: ConnectionStatus,
    pub agents: HashMap<String, AgentRecord>,
    pub tx_queue: Vec<String>,
    pub usb_tx_queue: Vec<String>,
    pub reconnect_requested: bool,
    pub last_tft_audio_rx: Option<Instant>,
}

impl AppInner {
    pub fn push_tx(&mut self, pkt: String) {
        if self.tx_queue.len() < 64 {
            self.tx_queue.push(pkt.clone());
        }
        if self.status.usb_connected && self.usb_tx_queue.len() < 256 {
            self.usb_tx_queue.push(pkt);
        }
    }

    pub fn push_usb_tx(&mut self, pkt: String) {
        if self.status.usb_connected && self.usb_tx_queue.len() < 256 {
            self.usb_tx_queue.push(pkt);
        }
    }

    pub fn any_connected(&self) -> bool {
        self.status.connected || self.status.usb_connected
    }
}

pub type SharedState = Arc<Mutex<AppInner>>;

pub fn config_path() -> PathBuf {
    let base = dirs::config_dir().unwrap_or_else(|| PathBuf::from("."));
    base.join("enderdeck").join("config.json")
}

pub fn load_config() -> CompanionConfig {
    let path = config_path();
    if let Ok(raw) = fs::read_to_string(&path) {
        if let Ok(cfg) = serde_json::from_str::<CompanionConfig>(&raw) {
            return cfg;
        }
    }
    CompanionConfig::default()
}

pub fn save_config(cfg: &CompanionConfig) {
    let path = config_path();
    if let Some(parent) = path.parent() {
        let _ = fs::create_dir_all(parent);
    }
    if let Ok(raw) = serde_json::to_string_pretty(cfg) {
        let _ = fs::write(path, raw);
    }
}

pub fn new_shared_state() -> SharedState {
    Arc::new(Mutex::new(AppInner {
        config: load_config(),
        status: ConnectionStatus {
            connected: false,
            port: None,
            fw_version: None,
            available_ports: Vec::new(),
            usb_connected: false,
            usb_device: None,
            usb_fw_version: None,
            adb_available: false,
            usb_state: "no_adb".to_string(),
        },
        agents: HashMap::new(),
        tx_queue: Vec::new(),
        usb_tx_queue: Vec::new(),
        reconnect_requested: false,
        last_tft_audio_rx: None,
    }))
}
