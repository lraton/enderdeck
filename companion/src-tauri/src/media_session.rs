#[derive(Debug, Clone)]
pub struct NowPlaying {
    pub title: String,
    pub artist: String,
    pub pct: u8,
    pub playing: bool,
}

#[cfg(any(target_os = "windows", target_os = "macos"))]
fn sanitize_ascii(s: &str, max_chars: usize) -> String {
    let mut out = String::with_capacity(max_chars);
    for ch in s.chars() {
        if out.chars().count() >= max_chars {
            break;
        }
        if ch.is_ascii() && !ch.is_ascii_control() {
            out.push(ch);
        } else if ch == '\u{2019}' || ch == '\u{2018}' {
            out.push('\'');
        } else if ch == '\u{2013}' || ch == '\u{2014}' {
            out.push('-');
        }
    }
    out.trim().to_string()
}

pub fn get_now_playing() -> Option<NowPlaying> {
    #[cfg(target_os = "windows")]
    {
        use windows::Media::Control::{
            GlobalSystemMediaTransportControlsSessionManager,
            GlobalSystemMediaTransportControlsSessionPlaybackStatus,
        };

        let mgr = GlobalSystemMediaTransportControlsSessionManager::RequestAsync()
            .ok()?
            .join()
            .ok()?;

        let session = mgr.GetCurrentSession().ok().or_else(|| {
            mgr.GetSessions().ok().and_then(|list| list.GetAt(0).ok())
        })?;

        let props = session.TryGetMediaPropertiesAsync().ok()?.join().ok()?;
        let raw_title = props.Title().map(|h| h.to_string_lossy()).unwrap_or_default();
        let raw_artist = props.Artist().map(|h| h.to_string_lossy()).unwrap_or_default();

        let mut title = sanitize_ascii(&raw_title, 31);
        if title.is_empty() {
            title = "Unknown Track".to_string();
        }
        let mut artist = sanitize_ascii(&raw_artist, 23);
        if artist.is_empty() {
            artist = "Windows Media".to_string();
        }

        let pct = session
            .GetTimelineProperties()
            .ok()
            .and_then(|tl| {
                let start = tl.StartTime().ok()?.Duration;
                let end = tl.EndTime().ok()?.Duration;
                let pos = tl.Position().ok()?.Duration;
                if end > start {
                    let p = ((pos.saturating_sub(start)) * 100) / (end - start);
                    Some(p.clamp(0, 100) as u8)
                } else {
                    Some(0)
                }
            })
            .unwrap_or(0);

        let playing = session
            .GetPlaybackInfo()
            .ok()
            .and_then(|info| info.PlaybackStatus().ok())
            .map(|st| st == GlobalSystemMediaTransportControlsSessionPlaybackStatus::Playing)
            .unwrap_or(false);

        Some(NowPlaying {
            title,
            artist,
            pct,
            playing,
        })
    }

    #[cfg(target_os = "macos")]
    {
        let script = r#"
tell application "System Events"
    set hasSpotify to (exists process "Spotify")
    set hasMusic to (exists process "Music")
end tell
set sep to character id 9
if hasSpotify then
    tell application "Spotify"
        set st to (player state as string)
        if st is "playing" or not hasMusic then
            set dur to (duration of current track) / 1000
            return st & sep & (name of current track) & sep & (artist of current track) & sep & (player position as string) & sep & (dur as string)
        end if
    end tell
end if
if hasMusic then
    tell application "Music"
        set st to (player state as string)
        return st & sep & (name of current track) & sep & (artist of current track) & sep & (player position as string) & sep & (duration of current track as string)
    end tell
end if
return ""
"#;
        let out = std::process::Command::new("osascript")
            .args(["-e", script])
            .output()
            .ok()?;
        if !out.status.success() {
            return None;
        }
        let s = String::from_utf8_lossy(&out.stdout);
        let trimmed = s.trim();
        if trimmed.is_empty() {
            return None;
        }
        let parts: Vec<&str> = trimmed.split('\t').collect();
        if parts.len() < 3 {
            return None;
        }
        let playing = parts[0].trim().eq_ignore_ascii_case("playing");
        let mut title = sanitize_ascii(parts[1], 31);
        if title.is_empty() {
            title = "Unknown Track".to_string();
        }
        let mut artist = sanitize_ascii(parts[2], 23);
        if artist.is_empty() {
            artist = "macOS Media".to_string();
        }
        let pos: f64 = parts.get(3).and_then(|v| v.trim().parse().ok()).unwrap_or(0.0);
        let dur: f64 = parts.get(4).and_then(|v| v.trim().parse().ok()).unwrap_or(0.0);
        let pct = if dur > 0.0 {
            ((pos / dur) * 100.0).round().clamp(0.0, 100.0) as u8
        } else {
            0
        };
        Some(NowPlaying {
            title,
            artist,
            pct,
            playing,
        })
    }

    #[cfg(not(any(target_os = "windows", target_os = "macos")))]
    {
        None
    }
}
