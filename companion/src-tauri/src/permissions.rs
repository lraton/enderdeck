use serde::Serialize;

#[derive(Debug, Clone, Serialize)]
pub struct PermissionItem {
    pub key: String,
    pub label: String,
    pub ok: bool,
    pub detail: String,
    pub fix_hint: String,
}

#[derive(Debug, Clone, Serialize)]
pub struct OsDiagnostics {
    pub os: String,
    pub session_type: String,
    pub items: Vec<PermissionItem>,
}

fn android_usb_diag_item() -> PermissionItem {
    let adb = crate::usb_bridge::find_adb_binary();
    PermissionItem {
        key: "android_usb".into(),
        label: "Android USB Cable Bridge (ADB)".into(),
        ok: adb.is_some(),
        detail: match &adb {
            Some(p) => format!("ADB ready ({}) on 127.0.0.1:{}", p.display(), crate::usb_bridge::USB_BRIDGE_PORT),
            None => "ADB binary not found — required for Android USB cable mode".into(),
        },
        fix_hint: "Install Android Platform Tools (adb) and enable USB Debugging on Android.".into(),
    }
}

pub fn collect_diagnostics() -> OsDiagnostics {
    #[cfg(target_os = "windows")]
    {
        let ports = serialport::available_ports().map(|v| v.len()).unwrap_or(0);
        OsDiagnostics {
            os: "Windows".to_string(),
            session_type: "Win32 Desktop".to_string(),
            items: vec![
                PermissionItem {
                    key: "serial".into(),
                    label: "USB-TTL Serial (COM)".into(),
                    ok: ports > 0,
                    detail: format!("{} serial port(s) detected", ports),
                    fix_hint: "Install CH340/CP2102 driver if your USB-TTL adapter is missing.".into(),
                },
                PermissionItem {
                    key: "input".into(),
                    label: "App Launcher & Media Keys".into(),
                    ok: true,
                    detail: "No elevated UAC permissions required".into(),
                    fix_hint: "".into(),
                },
                android_usb_diag_item(),
            ],
        }
    }

    #[cfg(target_os = "macos")]
    {
        let ports = serialport::available_ports()
            .map(|v| {
                v.into_iter()
                    .filter(|p| {
                        let lower = p.port_name.to_lowercase();
                        !lower.starts_with("/dev/tty.")
                            && !["bluetooth", "debug-console", "wlan-debug", "beats", "airpods"]
                                .iter()
                                .any(|noise| lower.contains(noise))
                    })
                    .count()
            })
            .unwrap_or(0);
        let audio_ok = std::process::Command::new("osascript")
            .args(["-e", "get volume settings"])
            .output()
            .map(|o| o.status.success())
            .unwrap_or(false);
        OsDiagnostics {
            os: "macOS".to_string(),
            session_type: "Cocoa / Quartz".to_string(),
            items: vec![
                PermissionItem {
                    key: "serial".into(),
                    label: "USB-TTL Serial (/dev/cu.*)".into(),
                    ok: ports > 0,
                    detail: format!("{} USB serial port(s) detected", ports),
                    fix_hint: "Check /dev/cu.usbserial-* connection or install CH340/CP2102 macOS driver.".into(),
                },
                PermissionItem {
                    key: "accessibility".into(),
                    label: "Accessibility & Automation".into(),
                    ok: audio_ok,
                    detail: if audio_ok {
                        "System volume control ready; allow Automation for Music/Spotify if prompted".into()
                    } else {
                        "Required for system audio, global hotkeys, and controlling Music/Spotify".into()
                    },
                    fix_hint: "System Settings → Privacy & Security → Accessibility & Automation → enable EnderDeck Companion. If macOS blocks launch: xattr -cr \"/Applications/EnderDeck Companion.app\"".into(),
                },
                android_usb_diag_item(),
            ],
        }
    }

    #[cfg(target_os = "linux")]
    {
        let session = std::env::var("XDG_SESSION_TYPE").unwrap_or_else(|_| "unknown".into());
        let groups = std::process::Command::new("id")
            .arg("-Gn")
            .output()
            .map(|o| String::from_utf8_lossy(&o.stdout).to_string())
            .unwrap_or_default();
        let has_serial_grp = groups.split_whitespace().any(|g| g == "dialout" || g == "uucp");
        let is_wayland = session.eq_ignore_ascii_case("wayland");

        OsDiagnostics {
            os: "Linux".to_string(),
            session_type: session,
            items: vec![
                PermissionItem {
                    key: "serial".into(),
                    label: "Serial Group (dialout / uucp)".into(),
                    ok: has_serial_grp,
                    detail: if has_serial_grp {
                        "User belongs to serial access group".into()
                    } else {
                        "Missing dialout/uucp group membership".into()
                    },
                    fix_hint: "sudo usermod -aG dialout $USER && newgrp dialout".into(),
                },
                PermissionItem {
                    key: "display".into(),
                    label: "Global Hotkeys / Wayland".into(),
                    ok: !is_wayland,
                    detail: if is_wayland {
                        "Wayland restricts global synthetic input".into()
                    } else {
                        "X11 session supports direct input".into()
                    },
                    fix_hint: "For Wayland global keys, install ydotool and add user to 'input' group.".into(),
                },
                PermissionItem {
                    key: "audio".into(),
                    label: "Audio & Media (PipeWire / PulseAudio)".into(),
                    ok: true,
                    detail: "Uses pactl + playerctl (MPRIS D-Bus)".into(),
                    fix_hint: "Ensure playerctl and pulseaudio-utils/pipewire-pulse are installed.".into(),
                },
                android_usb_diag_item(),
            ],
        }
    }
}
