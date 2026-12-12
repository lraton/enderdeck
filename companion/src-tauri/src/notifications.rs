use crate::state::SharedState;
use std::process::Command;
use std::thread;

#[cfg(target_os = "windows")]
use std::os::windows::process::CommandExt;

#[cfg(target_os = "windows")]
fn escape_ps_single(s: &str) -> String {
    s.replace('\'', "''")
}

#[cfg(target_os = "macos")]
fn escape_applescript(s: &str) -> String {
    s.replace('\\', "\\\\").replace('"', "\\\"")
}

pub fn send_os_notification(title: &str, body: &str) {
    let title = title.to_string();
    let body = body.to_string();

    thread::spawn(move || {
        #[cfg(target_os = "windows")]
        {
            let t = escape_ps_single(&title);
            let b = escape_ps_single(&body);
            let ps = format!(
                "$ErrorActionPreference='SilentlyContinue'; \
                Add-Type -AssemblyName System.Windows.Forms; \
                Add-Type -AssemblyName System.Drawing; \
                $n = New-Object System.Windows.Forms.NotifyIcon; \
                $n.Icon = [System.Drawing.SystemIcons]::Information; \
                $n.Visible = $true; \
                $n.ShowBalloonTip(4000, '{t}', '{b}', [System.Windows.Forms.ToolTipIcon]::Info); \
                Start-Sleep -Milliseconds 4500; \
                $n.Dispose()"
            );
            let mut cmd = Command::new("powershell");
            cmd.args(["-NoProfile", "-NonInteractive", "-Command", &ps]);
            cmd.creation_flags(0x08000000);
            let _ = cmd.output();
        }

        #[cfg(target_os = "macos")]
        {
            let script = format!(
                "display notification \"{}\" with title \"{}\"",
                escape_applescript(&body),
                escape_applescript(&title)
            );
            let _ = Command::new("osascript").args(["-e", &script]).output();
        }

        #[cfg(target_os = "linux")]
        {
            let _ = Command::new("notify-send").args([&title, &body]).output();
        }
    });
}

pub fn notify_if_enabled(state: &SharedState, title: &str, body: &str) {
    let enabled = state.lock().unwrap().config.device_notifications;
    if enabled {
        send_os_notification(title, body);
    }
}
