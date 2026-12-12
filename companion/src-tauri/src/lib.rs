mod actions;
mod agent_hooks;
mod agents_http;
mod installed_apps;
mod media_session;
mod notifications;
mod permissions;
mod serial_bridge;
mod state;
mod telemetry;
mod usb_bridge;

use chrono::Local;
use permissions::{collect_diagnostics, OsDiagnostics};
use serde_json::json;
use state::{
    new_shared_state, save_config, AgentLogEntry, AgentRecord, CompanionConfig, ConnectionStatus,
    DeckButton, MobilePage, SharedState, TftSettings,
};
use tauri::{
    menu::{Menu, MenuItem},
    tray::TrayIconBuilder,
    Manager, State, WindowEvent,
};
use tauri_plugin_autostart::MacosLauncher;

#[tauri::command]
fn get_config(state: State<SharedState>) -> CompanionConfig {
    state.lock().unwrap().config.clone()
}

#[tauri::command]
fn get_status(state: State<SharedState>) -> ConnectionStatus {
    state.lock().unwrap().status.clone()
}

#[tauri::command]
fn get_agents(state: State<SharedState>) -> Vec<AgentRecord> {
    state.lock().unwrap().agents.values().cloned().collect()
}

#[tauri::command]
fn get_diagnostics() -> OsDiagnostics {
    collect_diagnostics()
}

#[tauri::command]
fn detect_agent_hooks() -> Vec<agent_hooks::DetectedAgentHook> {
    agent_hooks::detect_agents()
}

#[tauri::command]
fn install_agent_hooks(kinds: Option<Vec<String>>) -> Result<agent_hooks::HookActionSummary, String> {
    agent_hooks::install_hooks(kinds)
}

#[tauri::command]
fn uninstall_agent_hook(kind: String) -> Result<String, String> {
    agent_hooks::uninstall_hook(&kind)
}

#[tauri::command]
fn list_installed_apps() -> Vec<installed_apps::InstalledApp> {
    installed_apps::list_installed_apps()
}

#[tauri::command]
async fn install_android_adb(state: State<'_, SharedState>) -> Result<String, String> {
    let shared = state.inner().clone();
    tauri::async_runtime::spawn_blocking(move || usb_bridge::install_adb_tools(&shared))
        .await
        .map_err(|e| format!("ADB install task failed: {e}"))?
}

#[tauri::command]
async fn update_android_app_usb(
    state: State<'_, SharedState>,
    apk_url: String,
) -> Result<String, String> {
    let serial = state.lock().unwrap().status.usb_device.clone();
    tauri::async_runtime::spawn_blocking(move || {
        usb_bridge::update_android_apk_via_adb(&apk_url, serial.as_deref())
    })
    .await
    .map_err(|e| format!("Android USB update task failed: {e}"))?
}

#[tauri::command]
fn test_pc_notification() {
    notifications::send_os_notification("EnderDeck Companion", "PC notifications are working!");
}

#[tauri::command]
fn set_serial_port(state: State<SharedState>, port: Option<String>, baud: u32) {
    let mut guard = state.lock().unwrap();
    guard.config.preferred_port = port;
    guard.config.baud_rate = baud;
    guard.reconnect_requested = true;
    save_config(&guard.config);
}

#[tauri::command]
fn set_auto_update(state: State<SharedState>, enabled: bool) {
    let mut guard = state.lock().unwrap();
    guard.config.auto_update = enabled;
    save_config(&guard.config);
}

#[tauri::command]
fn set_device_notifications(state: State<SharedState>, enabled: bool) {
    let mut guard = state.lock().unwrap();
    guard.config.device_notifications = enabled;
    save_config(&guard.config);
}

#[tauri::command]
fn open_external_url(url: String) -> Result<(), String> {
    if !url.starts_with("https://") && !url.starts_with("http://") {
        return Err("Unsupported URL scheme".into());
    }
    open::that(&url).map_err(|e| e.to_string())
}

#[tauri::command]
fn update_deck_button(state: State<SharedState>, btn: DeckButton) {
    let mut guard = state.lock().unwrap();
    if let Some(slot) = guard
        .config
        .buttons
        .iter_mut()
        .find(|b| b.page == btn.page && b.index == btn.index)
    {
        *slot = btn.clone();
    }
    let pkt = json!({
        "t": "btn_set",
        "p": btn.page,
        "i": btn.index,
        "id": btn.id,
        "lbl": btn.label,
        "col": btn.color,
        "on": 0
    })
    .to_string();
    guard.push_tx(pkt);
    save_config(&guard.config);
}

#[tauri::command]
fn sync_all_buttons(state: State<SharedState>) {
    let mut guard = state.lock().unwrap();
    let btns = guard.config.buttons.clone();
    for b in btns {
        let pkt = json!({
            "t": "btn_set",
            "p": b.page,
            "i": b.index,
            "id": b.id,
            "lbl": b.label,
            "col": b.color,
            "on": 0
        })
        .to_string();
        guard.push_tx(pkt);
    }
}

#[tauri::command]
fn save_mobile_pages(state: State<SharedState>, pages: Vec<MobilePage>) {
    let mut guard = state.lock().unwrap();
    guard.config.mobile_pages = pages.clone();
    save_config(&guard.config);
    let pkts = serial_bridge::build_mobile_deck_packets(&pages);
    for pkt in pkts {
        guard.push_usb_tx(pkt);
    }
}

#[tauri::command]
fn sync_mobile_deck(state: State<SharedState>) {
    let mut guard = state.lock().unwrap();
    let pages = guard.config.mobile_pages.clone();
    let pkts = serial_bridge::build_mobile_deck_packets(&pages);
    for pkt in pkts {
        guard.push_usb_tx(pkt);
    }
}

#[tauri::command]
fn apply_tft_settings(state: State<SharedState>, tft: TftSettings, save_flash: bool) {
    let mut guard = state.lock().unwrap();
    guard.config.tft = tft.clone();
    let pkt = json!({
        "t": "cfg_set",
        "bright": tft.bright,
        "led_en": tft.led_en,
        "led_mode": tft.led_mode,
        "beep_m": tft.beep_m,
        "beep_t": tft.beep_t,
        "beep_e": tft.beep_e,
        "beep_a": tft.beep_a,
        "style": tft.style,
        "dim": tft.dim,
        "knob": tft.knob,
        "start_mod": tft.start_mod,
        "start_page": tft.start_page,
        "save": save_flash
    })
    .to_string();
    guard.push_tx(pkt);
    save_config(&guard.config);
}

#[tauri::command]
fn trigger_touch_calibrate(state: State<SharedState>) {
    let mut guard = state.lock().unwrap();
    guard.tx_queue.push("{\"t\":\"cal\"}".to_string());
}

#[tauri::command]
fn send_test_agent(state: State<SharedState>, kind: String, name: String) {
    let ts = Local::now().format("%H:%M:%S").to_string();
    let msg = "Approve test action from Companion?".to_string();
    let rec = AgentRecord {
        id: "test1".into(),
        name,
        kind,
        model: "Companion Test".into(),
        state: "wait".into(),
        msg: msg.clone(),
        decision: None,
        logs: vec![AgentLogEntry {
            ts: ts.clone(),
            state: "wait".into(),
            line: msg.clone(),
        }],
    };
    let pkt = json!({
        "t": "agent",
        "id": rec.id,
        "name": rec.name,
        "kind": rec.kind,
        "model": rec.model,
        "st": rec.state,
        "msg": rec.msg
    })
    .to_string();
    let log_pkt = json!({
        "t": "agent_log",
        "id": rec.id,
        "ts": ts,
        "st": rec.state,
        "line": msg
    })
    .to_string();
    let mut guard = state.lock().unwrap();
    guard.agents.insert(rec.id.clone(), rec);
    guard.push_tx(pkt);
    guard.push_usb_tx(log_pkt);
}

#[cfg_attr(mobile, tauri::mobile_entry_point)]
pub fn run() {
    agent_hooks::refresh_installed_hook_script();
    let shared = new_shared_state();
    serial_bridge::start_serial_worker(shared.clone());
    usb_bridge::start_usb_bridge(shared.clone());
    telemetry::start_telemetry_worker(shared.clone());
    agents_http::start_agents_http_server(shared.clone());

    tauri::Builder::default()
        .plugin(tauri_plugin_autostart::init(
            MacosLauncher::LaunchAgent,
            Some(vec!["--minimized"]),
        ))
        .manage(shared)
        .setup(|app| {
            let show = MenuItem::with_id(app, "show", "Open EnderDeck Settings", true, None::<&str>)?;
            let reconn = MenuItem::with_id(app, "reconnect", "Reconnect Serial", true, None::<&str>)?;
            let quit = MenuItem::with_id(app, "quit", "Quit", true, None::<&str>)?;
            let menu = Menu::with_items(app, &[&show, &reconn, &quit])?;

            let mut tray_builder = TrayIconBuilder::new()
                .menu(&menu)
                .tooltip("EnderDeck Companion");
            if let Some(icon) = app.default_window_icon() {
                tray_builder = tray_builder.icon(icon.clone());
            }
            let _tray = tray_builder
                .on_menu_event(|app, ev| match ev.id.as_ref() {
                    "show" => {
                        if let Some(w) = app.get_webview_window("main") {
                            let _ = w.show();
                            let _ = w.set_focus();
                        }
                    }
                    "reconnect" => {
                        let st = app.state::<SharedState>();
                        st.lock().unwrap().reconnect_requested = true;
                    }
                    "quit" => app.exit(0),
                    _ => {}
                })
                .build(app)?;

            Ok(())
        })
        .on_window_event(|win, ev| {
            if let WindowEvent::CloseRequested { api, .. } = ev {
                let _ = win.hide();
                api.prevent_close();
            }
        })
        .invoke_handler(tauri::generate_handler![
            get_config,
            get_status,
            get_agents,
            get_diagnostics,
            set_serial_port,
            set_auto_update,
            set_device_notifications,
            open_external_url,
            update_deck_button,
            sync_all_buttons,
            save_mobile_pages,
            sync_mobile_deck,
            apply_tft_settings,
            trigger_touch_calibrate,
            send_test_agent,
            detect_agent_hooks,
            install_agent_hooks,
            uninstall_agent_hook,
            list_installed_apps,
            install_android_adb,
            update_android_app_usb,
            test_pc_notification
        ])
        .build(tauri::generate_context!())
        .expect("error while building EnderDeck Companion")
        .run(|_app_handle, _event| {
            #[cfg(target_os = "macos")]
            if let tauri::RunEvent::Reopen {
                has_visible_windows,
                ..
            } = _event
            {
                if !has_visible_windows {
                    if let Some(w) = _app_handle.get_webview_window("main") {
                        let _ = w.show();
                        let _ = w.set_focus();
                    }
                }
            }
        });
}
