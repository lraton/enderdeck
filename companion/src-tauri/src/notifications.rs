use crate::state::SharedState;
use std::process::Command;
use std::thread;

#[cfg(target_os = "windows")]
use std::os::windows::process::CommandExt;

#[cfg(target_os = "windows")]
fn escape_xml(s: &str) -> String {
    s.replace('&', "&amp;")
        .replace('<', "&lt;")
        .replace('>', "&gt;")
        .replace('"', "&quot;")
        .replace('\'', "&apos;")
}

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
            let t = escape_ps_single(&escape_xml(&title));
            let b = escape_ps_single(&escape_xml(&body));
            let ps = format!(
                "$ErrorActionPreference='SilentlyContinue'; \
                [Windows.UI.Notifications.ToastNotificationManager, Windows.UI.Notifications, ContentType = WindowsRuntime] | Out-Null; \
                [Windows.Data.Xml.Dom.XmlDocument, Windows.Data.Xml.Dom.XmlDocument, ContentType = WindowsRuntime] | Out-Null; \
                $xml = New-Object Windows.Data.Xml.Dom.XmlDocument; \
                $xml.LoadXml('<toast><visual><binding template=\"ToastText02\"><text id=\"1\">{t}</text><text id=\"2\">{b}</text></binding></visual></toast>'); \
                $toast = [Windows.UI.Notifications.ToastNotification]::new($xml); \
                $appId = '{{1AC14E77-02E7-4E5D-B744-2EB1AE5198B7}}\\WindowsPowerShell\\v1.0\\powershell.exe'; \
                [Windows.UI.Notifications.ToastNotificationManager]::CreateToastNotifier($appId).Show($toast)"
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
