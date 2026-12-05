use std::process::Command;

pub fn execute_deck_action(action_type: &str, action_value: &str, ev: &str) {
    if ev == "long" && action_type == "none" {
        return;
    }
    match action_type {
        "url" => {
            if !action_value.is_empty() {
                let _ = open::that(action_value);
            }
        }
        "shell" => {
            if !action_value.is_empty() {
                run_shell(action_value);
            }
        }
        "app" => {
            launch_app(action_value);
        }
        "media" => {
            trigger_media(action_value);
        }
        _ => {}
    }
}

fn run_shell(cmd: &str) {
    #[cfg(target_os = "windows")]
    {
        let _ = Command::new("cmd").args(["/C", cmd]).spawn();
    }
    #[cfg(not(target_os = "windows"))]
    {
        let _ = Command::new("sh").args(["-c", cmd]).spawn();
    }
}

fn launch_app(app: &str) {
    #[cfg(target_os = "windows")]
    {
        let target = match app {
            "terminal" => "wt.exe",
            "files" => "explorer.exe",
            "calc" => "calc.exe",
            "code" => "code",
            other => other,
        };
        let _ = Command::new("cmd").args(["/C", "start", "", target]).spawn();
    }
    #[cfg(target_os = "macos")]
    {
        let target = match app {
            "terminal" => "Terminal",
            "files" => "Finder",
            "calc" => "Calculator",
            "code" => "Visual Studio Code",
            other => other,
        };
        let _ = Command::new("open").args(["-a", target]).spawn();
    }
    #[cfg(target_os = "linux")]
    {
        let target = match app {
            "terminal" => "x-terminal-emulator",
            "files" => "xdg-open .",
            "calc" => "gnome-calculator",
            "code" => "code",
            other => other,
        };
        let _ = Command::new("sh").args(["-c", target]).spawn();
    }
}

pub fn trigger_media(cmd: &str) {
    #[cfg(target_os = "windows")]
    {
        let vk = match cmd {
            "play" => Some("0xB3"),
            "next" => Some("0xB0"),
            "prev" => Some("0xB1"),
            "mute" => Some("0xAD"),
            _ => None,
        };
        if let Some(code) = vk {
            let ps = format!(
                "$ws = New-Object -ComObject WScript.Shell; $ws.SendKeys([char]{})",
                code
            );
            let _ = Command::new("powershell")
                .args(["-NoProfile", "-WindowStyle", "Hidden", "-Command", &ps])
                .spawn();
        }
    }
    #[cfg(target_os = "macos")]
    {
        let script = match cmd {
            "play" => Some("tell application \"Music\" to playpause"),
            "next" => Some("tell application \"Music\" to next track"),
            "prev" => Some("tell application \"Music\" to previous track"),
            "mute" => Some("set volume with output muted"),
            _ => None,
        };
        if let Some(s) = script {
            let _ = Command::new("osascript").args(["-e", s]).spawn();
        }
    }
    #[cfg(target_os = "linux")]
    {
        let arg = match cmd {
            "play" => Some("play-pause"),
            "next" => Some("next"),
            "prev" => Some("previous"),
            _ => None,
        };
        if let Some(a) = arg {
            let _ = Command::new("playerctl").arg(a).spawn();
        } else if cmd == "mute" {
            let _ = Command::new("pactl")
                .args(["set-sink-mute", "@DEFAULT_SINK@", "toggle"])
                .spawn();
        }
    }
}

pub fn set_system_volume(vol: u8, muted: bool) {
    #[cfg(target_os = "macos")]
    {
        let s = format!(
            "set volume output volume {} output muted {}",
            vol.min(100),
            if muted { "true" } else { "false" }
        );
        let _ = Command::new("osascript").args(["-e", &s]).spawn();
    }
    #[cfg(target_os = "linux")]
    {
        let pct = format!("{}%", vol.min(100));
        let _ = Command::new("pactl")
            .args(["set-sink-volume", "@DEFAULT_SINK@", &pct])
            .spawn();
        let _ = Command::new("pactl")
            .args([
                "set-sink-mute",
                "@DEFAULT_SINK@",
                if muted { "1" } else { "0" },
            ])
            .spawn();
    }
    #[cfg(target_os = "windows")]
    {
        let _ = (vol, muted);
    }
}
