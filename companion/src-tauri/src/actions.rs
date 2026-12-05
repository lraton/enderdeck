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

#[cfg(target_os = "windows")]
fn acquire_windows_endpoint(
    capture: bool,
) -> Option<windows::Win32::Media::Audio::Endpoints::IAudioEndpointVolume> {
    use windows::Win32::Media::Audio::Endpoints::IAudioEndpointVolume;
    use windows::Win32::Media::Audio::{
        eCapture, eCommunications, eMultimedia, eRender, IMMDeviceEnumerator, MMDeviceEnumerator,
    };
    use windows::Win32::System::Com::{
        CoCreateInstance, CoInitializeEx, CLSCTX_ALL, COINIT_MULTITHREADED,
    };

    thread_local! {
        static COM_INIT: std::cell::Cell<bool> = const { std::cell::Cell::new(false) };
    }
    COM_INIT.with(|init| {
        if !init.get() {
            unsafe {
                let _ = CoInitializeEx(None, COINIT_MULTITHREADED);
            }
            init.set(true);
        }
    });

    unsafe {
        let enumerator: IMMDeviceEnumerator =
            CoCreateInstance(&MMDeviceEnumerator, None, CLSCTX_ALL).ok()?;
        let (flow, role) = if capture {
            (eCapture, eCommunications)
        } else {
            (eRender, eMultimedia)
        };
        let device = enumerator.GetDefaultAudioEndpoint(flow, role).ok()?;
        device.Activate::<IAudioEndpointVolume>(CLSCTX_ALL, None).ok()
    }
}

#[cfg(target_os = "windows")]
fn with_windows_endpoint<F>(capture: bool, mut f: F)
where
    F: FnMut(&windows::Win32::Media::Audio::Endpoints::IAudioEndpointVolume) -> windows::core::Result<()>,
{
    use std::cell::RefCell;
    use windows::Win32::Media::Audio::Endpoints::IAudioEndpointVolume;

    thread_local! {
        static RENDER_EP: RefCell<Option<IAudioEndpointVolume>> = const { RefCell::new(None) };
        static CAPTURE_EP: RefCell<Option<IAudioEndpointVolume>> = const { RefCell::new(None) };
    }

    let slot = if capture { &CAPTURE_EP } else { &RENDER_EP };
    let cached = slot.with(|cell| cell.borrow().clone());

    if let Some(ep) = cached {
        if f(&ep).is_ok() {
            return;
        }
    }

    if let Some(fresh) = acquire_windows_endpoint(capture) {
        let _ = f(&fresh);
        slot.with(|cell| {
            *cell.borrow_mut() = Some(fresh);
        });
    } else {
        slot.with(|cell| {
            *cell.borrow_mut() = None;
        });
    }
}

#[cfg(target_os = "windows")]
fn set_windows_endpoint_volume(capture: bool, vol: Option<u8>, muted: Option<bool>) {
    with_windows_endpoint(capture, |ep_vol| unsafe {
        if let Some(v) = vol {
            let scalar = (v.min(100) as f32) / 100.0;
            ep_vol.SetMasterVolumeLevelScalar(scalar, std::ptr::null())?;
        }
        if let Some(m) = muted {
            ep_vol.SetMute(m, std::ptr::null())?;
        }
        Ok(())
    });
}

#[cfg(target_os = "windows")]
fn toggle_windows_mic_mute() {
    with_windows_endpoint(true, |ep_vol| unsafe {
        let cur = ep_vol.GetMute()?;
        ep_vol.SetMute(!cur.as_bool(), std::ptr::null())?;
        Ok(())
    });
}

#[cfg(target_os = "windows")]
fn send_vk(vk: windows::Win32::UI::Input::KeyboardAndMouse::VIRTUAL_KEY) {
    use windows::Win32::UI::Input::KeyboardAndMouse::{
        keybd_event, KEYEVENTF_EXTENDEDKEY, KEYEVENTF_KEYUP,
    };
    unsafe {
        keybd_event(vk.0 as u8, 0, KEYEVENTF_EXTENDEDKEY, 0);
        keybd_event(vk.0 as u8, 0, KEYEVENTF_EXTENDEDKEY | KEYEVENTF_KEYUP, 0);
    }
}

pub fn trigger_media(cmd: &str) {
    #[cfg(target_os = "windows")]
    {
        use windows::Win32::UI::Input::KeyboardAndMouse::{
            VK_MEDIA_NEXT_TRACK, VK_MEDIA_PLAY_PAUSE, VK_MEDIA_PREV_TRACK, VK_VOLUME_MUTE,
        };
        match cmd {
            "play" => send_vk(VK_MEDIA_PLAY_PAUSE),
            "next" => send_vk(VK_MEDIA_NEXT_TRACK),
            "prev" => send_vk(VK_MEDIA_PREV_TRACK),
            "mute" => send_vk(VK_VOLUME_MUTE),
            "mic_mute" => toggle_windows_mic_mute(),
            _ => {}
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
        } else if cmd == "mic_mute" {
            let _ = Command::new("pactl")
                .args(["set-source-mute", "@DEFAULT_SOURCE@", "toggle"])
                .spawn();
        }
    }
}

pub fn set_system_volume(vol: u8, muted: bool) {
    #[cfg(target_os = "windows")]
    {
        set_windows_endpoint_volume(false, Some(vol), Some(muted));
    }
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
}

pub fn set_mic_volume(vol: Option<u8>, muted: bool) {
    #[cfg(target_os = "windows")]
    {
        set_windows_endpoint_volume(true, vol, Some(muted));
    }
    #[cfg(target_os = "macos")]
    {
        let _ = vol;
        let s = format!(
            "set volume input volume {}",
            if muted { 0 } else { vol.unwrap_or(80).min(100) }
        );
        let _ = Command::new("osascript").args(["-e", &s]).spawn();
    }
    #[cfg(target_os = "linux")]
    {
        if let Some(v) = vol {
            let pct = format!("{}%", v.min(100));
            let _ = Command::new("pactl")
                .args(["set-source-volume", "@DEFAULT_SOURCE@", &pct])
                .spawn();
        }
        let _ = Command::new("pactl")
            .args([
                "set-source-mute",
                "@DEFAULT_SOURCE@",
                if muted { "1" } else { "0" },
            ])
            .spawn();
    }
}
