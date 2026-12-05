#[derive(Debug, Clone)]
pub struct NowPlaying {
    pub title: String,
    pub artist: String,
    pub pct: u8,
    pub playing: bool,
}

#[cfg(target_os = "windows")]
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

    #[cfg(not(target_os = "windows"))]
    {
        None
    }
}
