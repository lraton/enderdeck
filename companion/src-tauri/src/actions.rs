use std::process::Command;
#[cfg(target_os = "macos")]
use std::sync::atomic::{AtomicU8, Ordering};

#[cfg(target_os = "macos")]
static LAST_MAC_MIC_VOL: AtomicU8 = AtomicU8::new(80);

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
        if std::path::Path::new(target).is_file() {
            let _ = open::that(target);
        } else {
            let _ = Command::new("cmd").args(["/C", "start", "", target]).spawn();
        }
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
        if std::path::Path::new(target).exists() {
            let _ = Command::new("open").arg(target).spawn();
        } else {
            let _ = Command::new("open").args(["-a", target]).spawn();
        }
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
        if cmd == "mic_mute" {
            let cur = get_mic_volume().map(|(v, _)| v).unwrap_or(0);
            if cur > 0 {
                LAST_MAC_MIC_VOL.store(cur, Ordering::Relaxed);
                set_mic_volume(Some(cur), true);
            } else {
                let restore = LAST_MAC_MIC_VOL.load(Ordering::Relaxed).clamp(1, 100);
                set_mic_volume(Some(restore), false);
            }
            return;
        }
        let script = match cmd {
            "play" => Some(
                r#"tell application "System Events"
    set hasSpotify to (exists process "Spotify")
    set hasMusic to (exists process "Music")
end tell
if hasSpotify then
    tell application "Spotify"
        if (player state as string) is "playing" or not hasMusic then
            playpause
            return
        end if
    end tell
end if
tell application "Music" to playpause"#,
            ),
            "next" => Some(
                r#"tell application "System Events"
    set hasSpotify to (exists process "Spotify")
    set hasMusic to (exists process "Music")
end tell
if hasSpotify then
    tell application "Spotify"
        if (player state as string) is "playing" or not hasMusic then
            next track
            return
        end if
    end tell
end if
tell application "Music" to next track"#,
            ),
            "prev" => Some(
                r#"tell application "System Events"
    set hasSpotify to (exists process "Spotify")
    set hasMusic to (exists process "Music")
end tell
if hasSpotify then
    tell application "Spotify"
        if (player state as string) is "playing" or not hasMusic then
            previous track
            return
        end if
    end tell
end if
tell application "Music" to previous track"#,
            ),
            "mute" => Some("set volume output muted (not (output muted of (get volume settings)))"),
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

#[cfg(target_os = "windows")]
fn get_windows_endpoint_volume(capture: bool) -> Option<(u8, bool)> {
    let mut out: Option<(u8, bool)> = None;
    with_windows_endpoint(capture, |ep_vol| unsafe {
        let scalar = ep_vol.GetMasterVolumeLevelScalar()?;
        let muted = ep_vol.GetMute()?.as_bool();
        let pct = (scalar * 100.0).round().clamp(0.0, 100.0) as u8;
        out = Some((pct, muted));
        Ok(())
    });
    out
}

#[cfg(target_os = "linux")]
fn pactl_parse_pct(s: &str) -> Option<u8> {
    for tok in s.split_whitespace() {
        if let Some(num) = tok.strip_suffix('%') {
            if let Ok(v) = num.parse::<u16>() {
                return Some(v.min(100) as u8);
            }
        }
    }
    None
}

pub fn get_system_volume() -> Option<(u8, bool)> {
    #[cfg(target_os = "windows")]
    {
        get_windows_endpoint_volume(false)
    }
    #[cfg(target_os = "macos")]
    {
        let out = Command::new("osascript")
            .args(["-e", "get {output volume, output muted} of (get volume settings)"])
            .output()
            .ok()?;
        if !out.status.success() {
            return None;
        }
        let s = String::from_utf8_lossy(&out.stdout);
        let mut parts = s.trim().split(',');
        let vol = parts.next()?.trim().parse::<u16>().ok()?.min(100) as u8;
        let muted = parts.next()?.trim().eq_ignore_ascii_case("true");
        Some((vol, muted))
    }
    #[cfg(target_os = "linux")]
    {
        let v_out = Command::new("pactl")
            .args(["get-sink-volume", "@DEFAULT_SINK@"])
            .output()
            .ok()?;
        let m_out = Command::new("pactl")
            .args(["get-sink-mute", "@DEFAULT_SINK@"])
            .output()
            .ok()?;
        if !v_out.status.success() || !m_out.status.success() {
            return None;
        }
        let vol = pactl_parse_pct(&String::from_utf8_lossy(&v_out.stdout))?;
        let muted = String::from_utf8_lossy(&m_out.stdout)
            .to_lowercase()
            .contains("yes");
        Some((vol, muted))
    }
    #[cfg(not(any(target_os = "windows", target_os = "macos", target_os = "linux")))]
    {
        None
    }
}

pub fn get_mic_volume() -> Option<(u8, bool)> {
    #[cfg(target_os = "windows")]
    {
        get_windows_endpoint_volume(true)
    }
    #[cfg(target_os = "macos")]
    {
        let out = Command::new("osascript")
            .args(["-e", "get input volume of (get volume settings)"])
            .output()
            .ok()?;
        if !out.status.success() {
            return None;
        }
        let vol = String::from_utf8_lossy(&out.stdout)
            .trim()
            .parse::<u16>()
            .ok()?
            .min(100) as u8;
        Some((vol, vol == 0))
    }
    #[cfg(target_os = "linux")]
    {
        let v_out = Command::new("pactl")
            .args(["get-source-volume", "@DEFAULT_SOURCE@"])
            .output()
            .ok()?;
        let m_out = Command::new("pactl")
            .args(["get-source-mute", "@DEFAULT_SOURCE@"])
            .output()
            .ok()?;
        if !v_out.status.success() || !m_out.status.success() {
            return None;
        }
        let vol = pactl_parse_pct(&String::from_utf8_lossy(&v_out.stdout))?;
        let muted = String::from_utf8_lossy(&m_out.stdout)
            .to_lowercase()
            .contains("yes");
        Some((vol, muted))
    }
    #[cfg(not(any(target_os = "windows", target_os = "macos", target_os = "linux")))]
    {
        None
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

#[derive(Debug, Clone, serde::Serialize, PartialEq, Eq)]
pub struct MixerChannelInfo {
    pub id: String,
    pub name: String,
    pub kind: String, // "out" | "in" | "app"
    pub vol: u8,
    pub muted: bool,
}

pub fn get_active_mixer_channels() -> Vec<MixerChannelInfo> {
    let mut channels = Vec::new();
    if let Some((mv, mm)) = get_system_volume() {
        channels.push(MixerChannelInfo {
            id: "master".to_string(),
            name: "Master".to_string(),
            kind: "out".to_string(),
            vol: mv,
            muted: mm,
        });
    }
    if let Some((mic_v, mic_m)) = get_mic_volume() {
        channels.push(MixerChannelInfo {
            id: "mic".to_string(),
            name: "Mic".to_string(),
            kind: "in".to_string(),
            vol: mic_v,
            muted: mic_m,
        });
    }

    #[cfg(target_os = "windows")]
    {
        for app_ch in get_windows_active_app_sessions() {
            if channels.len() >= 8 {
                break;
            }
            channels.push(app_ch);
        }
    }

    channels
}

pub fn set_mixer_channel_by_id(id: &str, vol: u8, muted: bool) {
    let clamped = vol.min(100);
    if id == "master" {
        set_system_volume(clamped, muted);
        return;
    }
    if id == "mic" {
        set_mic_volume(Some(clamped), muted);
        return;
    }
    #[cfg(target_os = "windows")]
    if let Some(exe_lower) = id.strip_prefix("app:") {
        set_windows_app_session_volume(exe_lower, clamped, muted);
    }
    #[cfg(not(target_os = "windows"))]
    {
        let _ = (id, clamped, muted);
    }
}

#[cfg(target_os = "windows")]
fn format_app_display_name(exe_lower: &str) -> String {
    let stem = exe_lower.strip_suffix(".exe").unwrap_or(exe_lower);
    let mut chars = stem.chars();
    let Some(first) = chars.next() else {
        return "App".to_string();
    };
    let mut out = String::new();
    for ch in first.to_uppercase() {
        out.push(ch);
    }
    out.push_str(chars.as_str());
    out.chars().take(16).collect()
}

#[cfg(target_os = "windows")]
fn get_windows_active_app_sessions() -> Vec<MixerChannelInfo> {
    use std::collections::HashSet;
    use sysinfo::{Pid, ProcessRefreshKind, RefreshKind, System};
    use windows::core::Interface;
    use windows::Win32::Media::Audio::{
        eMultimedia, eRender, AudioSessionStateActive, IAudioSessionControl2,
        IAudioSessionManager2, IMMDeviceEnumerator, ISimpleAudioVolume, MMDeviceEnumerator,
    };
    use windows::Win32::System::Com::{
        CoCreateInstance, CoInitializeEx, CLSCTX_ALL, COINIT_MULTITHREADED,
    };

    unsafe {
        let _ = CoInitializeEx(None, COINIT_MULTITHREADED);
        let Ok(enumerator) = CoCreateInstance::<_, IMMDeviceEnumerator>(&MMDeviceEnumerator, None, CLSCTX_ALL) else {
            return Vec::new();
        };
        let Ok(device) = enumerator.GetDefaultAudioEndpoint(eRender, eMultimedia) else {
            return Vec::new();
        };
        let Ok(mgr) = device.Activate::<IAudioSessionManager2>(CLSCTX_ALL, None) else {
            return Vec::new();
        };
        let Ok(session_enum) = mgr.GetSessionEnumerator() else {
            return Vec::new();
        };
        let count = session_enum.GetCount().unwrap_or(0);
        if count <= 0 {
            return Vec::new();
        }

        let sys = System::new_with_specifics(
            RefreshKind::nothing().with_processes(ProcessRefreshKind::nothing()),
        );
        let mut seen: HashSet<String> = HashSet::new();
        let mut out: Vec<MixerChannelInfo> = Vec::new();

        for i in 0..count {
            let Ok(ctrl) = session_enum.GetSession(i) else {
                continue;
            };
            let Ok(state) = ctrl.GetState() else {
                continue;
            };
            if state != AudioSessionStateActive {
                continue;
            }
            let Ok(ctrl2) = ctrl.cast::<IAudioSessionControl2>() else {
                continue;
            };
            if ctrl2.IsSystemSoundsSession().is_ok() {
                continue;
            }
            let Ok(pid) = ctrl2.GetProcessId() else {
                continue;
            };
            if pid == 0 {
                continue;
            }
            let Some(proc_info) = sys.process(Pid::from_u32(pid)) else {
                continue;
            };
            let exe_lower = proc_info.name().to_string_lossy().to_lowercase();
            if exe_lower.is_empty() || !seen.insert(exe_lower.clone()) {
                continue;
            }
            let Ok(vol_iface) = ctrl.cast::<ISimpleAudioVolume>() else {
                continue;
            };
            let scalar = vol_iface.GetMasterVolume().unwrap_or(1.0);
            let muted = vol_iface.GetMute().map(|b| b.as_bool()).unwrap_or(false);
            let pct = (scalar * 100.0).round().clamp(0.0, 100.0) as u8;
            out.push(MixerChannelInfo {
                id: format!("app:{exe_lower}"),
                name: format_app_display_name(&exe_lower),
                kind: "app".to_string(),
                vol: pct,
                muted,
            });
        }
        out
    }
}

#[cfg(target_os = "windows")]
fn set_windows_app_session_volume(exe_lower: &str, vol: u8, muted: bool) {
    use sysinfo::{Pid, ProcessRefreshKind, RefreshKind, System};
    use windows::core::Interface;
    use windows::Win32::Media::Audio::{
        eMultimedia, eRender, IAudioSessionControl2, IAudioSessionManager2, IMMDeviceEnumerator,
        ISimpleAudioVolume, MMDeviceEnumerator,
    };
    use windows::Win32::System::Com::{
        CoCreateInstance, CoInitializeEx, CLSCTX_ALL, COINIT_MULTITHREADED,
    };

    unsafe {
        let _ = CoInitializeEx(None, COINIT_MULTITHREADED);
        let Ok(enumerator) = CoCreateInstance::<_, IMMDeviceEnumerator>(&MMDeviceEnumerator, None, CLSCTX_ALL) else {
            return;
        };
        let Ok(device) = enumerator.GetDefaultAudioEndpoint(eRender, eMultimedia) else {
            return;
        };
        let Ok(mgr) = device.Activate::<IAudioSessionManager2>(CLSCTX_ALL, None) else {
            return;
        };
        let Ok(session_enum) = mgr.GetSessionEnumerator() else {
            return;
        };
        let count = session_enum.GetCount().unwrap_or(0);
        if count <= 0 {
            return;
        }

        let sys = System::new_with_specifics(
            RefreshKind::nothing().with_processes(ProcessRefreshKind::nothing()),
        );
        let scalar = (vol.min(100) as f32) / 100.0;

        for i in 0..count {
            let Ok(ctrl) = session_enum.GetSession(i) else {
                continue;
            };
            let Ok(ctrl2) = ctrl.cast::<IAudioSessionControl2>() else {
                continue;
            };
            let Ok(pid) = ctrl2.GetProcessId() else {
                continue;
            };
            if pid == 0 {
                continue;
            }
            let Some(proc_info) = sys.process(Pid::from_u32(pid)) else {
                continue;
            };
            if proc_info.name().to_string_lossy().to_lowercase() != exe_lower {
                continue;
            }
            if let Ok(vol_iface) = ctrl.cast::<ISimpleAudioVolume>() {
                let _ = vol_iface.SetMasterVolume(scalar, std::ptr::null());
                let _ = vol_iface.SetMute(muted, std::ptr::null());
            }
        }
    }
}

pub fn set_mic_volume(vol: Option<u8>, muted: bool) {
    #[cfg(target_os = "windows")]
    {
        set_windows_endpoint_volume(true, vol, Some(muted));
    }
    #[cfg(target_os = "macos")]
    {
        if let Some(v) = vol {
            if v > 0 {
                LAST_MAC_MIC_VOL.store(v.min(100), Ordering::Relaxed);
            }
        }
        let target_vol = if muted {
            0
        } else {
            vol.unwrap_or_else(|| LAST_MAC_MIC_VOL.load(Ordering::Relaxed).max(10))
                .min(100)
        };
        let s = format!("set volume input volume {}", target_vol);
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
