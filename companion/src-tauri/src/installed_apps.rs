use serde::Serialize;
use std::collections::HashSet;
#[cfg(any(target_os = "windows", target_os = "macos", target_os = "linux"))]
use std::env;
#[cfg(any(target_os = "windows", target_os = "macos", target_os = "linux"))]
use std::fs;
#[cfg(any(target_os = "windows", target_os = "macos", target_os = "linux"))]
use std::path::{Path, PathBuf};

#[derive(Debug, Clone, Serialize)]
pub struct InstalledApp {
    pub name: String,
    pub target: String,
    pub source: String,
}

#[allow(dead_code)]
fn is_noise_shortcut(stem: &str) -> bool {
    let lower = stem.to_lowercase();
    [
        "uninstall",
        "readme",
        "help",
        "documentation",
        "website",
        "release notes",
        "license",
        "manual",
    ]
    .iter()
    .any(|kw| lower.contains(kw))
}

#[allow(dead_code)]
fn parse_desktop_entry(content: &str) -> Option<(String, String)> {
    let mut in_entry = false;
    let mut is_app = false;
    let mut hidden = false;
    let mut name: Option<String> = None;
    let mut exec: Option<String> = None;

    for raw_line in content.lines() {
        let line = raw_line.trim();
        if line.is_empty() || line.starts_with('#') {
            continue;
        }
        if line.starts_with('[') && line.ends_with(']') {
            in_entry = line == "[Desktop Entry]";
            continue;
        }
        if !in_entry {
            continue;
        }
        let Some((k, v)) = line.split_once('=') else {
            continue;
        };
        let key = k.trim();
        let val = v.trim();
        match key {
            "Type" => is_app = val == "Application",
            "NoDisplay" | "Hidden" => {
                if val.eq_ignore_ascii_case("true") {
                    hidden = true;
                }
            }
            "Name" if name.is_none() => {
                if !val.is_empty() {
                    name = Some(val.to_string());
                }
            }
            "Exec" if exec.is_none() => {
                let mut cleaned = val.to_string();
                for code in [
                    "%u", "%U", "%f", "%F", "%i", "%c", "%k", "%d", "%D", "%n", "%N", "%v", "%m",
                ] {
                    cleaned = cleaned.replace(code, "");
                }
                let cleaned = cleaned.split_whitespace().collect::<Vec<_>>().join(" ");
                if !cleaned.is_empty() {
                    exec = Some(cleaned);
                }
            }
            _ => {}
        }
    }

    if is_app && !hidden {
        match (name, exec) {
            (Some(n), Some(e)) => Some((n, e)),
            _ => None,
        }
    } else {
        None
    }
}

fn preset_apps() -> Vec<InstalledApp> {
    #[cfg(target_os = "windows")]
    let files_name = "File Explorer";
    #[cfg(target_os = "macos")]
    let files_name = "Finder";
    #[cfg(not(any(target_os = "windows", target_os = "macos")))]
    let files_name = "Files";

    vec![
        InstalledApp {
            name: "Terminal".into(),
            target: "terminal".into(),
            source: "Preset".into(),
        },
        InstalledApp {
            name: files_name.into(),
            target: "files".into(),
            source: "Preset".into(),
        },
        InstalledApp {
            name: "Calculator".into(),
            target: "calc".into(),
            source: "Preset".into(),
        },
        InstalledApp {
            name: "Visual Studio Code".into(),
            target: "code".into(),
            source: "Preset".into(),
        },
    ]
}

#[cfg(target_os = "windows")]
fn scan_windows_dir(dir: &Path, depth: u8, out: &mut Vec<InstalledApp>) {
    if depth == 0 || !dir.is_dir() {
        return;
    }
    let Ok(entries) = fs::read_dir(dir) else {
        return;
    };
    for entry in entries.flatten() {
        let path = entry.path();
        if path.is_dir() {
            scan_windows_dir(&path, depth - 1, out);
        } else if path
            .extension()
            .and_then(|e| e.to_str())
            .map(|e| e.eq_ignore_ascii_case("lnk"))
            .unwrap_or(false)
        {
            if let Some(stem) = path.file_stem().and_then(|s| s.to_str()) {
                if !stem.is_empty() && !is_noise_shortcut(stem) {
                    out.push(InstalledApp {
                        name: stem.to_string(),
                        target: path.to_string_lossy().to_string(),
                        source: "Start Menu".into(),
                    });
                }
            }
        }
    }
}

#[cfg(target_os = "windows")]
fn discover_os_apps() -> Vec<InstalledApp> {
    let mut apps = Vec::new();
    let mut roots: Vec<PathBuf> = Vec::new();
    if let Some(pd) = env::var_os("ProgramData") {
        roots.push(
            PathBuf::from(pd)
                .join("Microsoft")
                .join("Windows")
                .join("Start Menu")
                .join("Programs"),
        );
    }
    if let Some(ad) = env::var_os("APPDATA") {
        roots.push(
            PathBuf::from(ad)
                .join("Microsoft")
                .join("Windows")
                .join("Start Menu")
                .join("Programs"),
        );
    }
    for root in roots {
        scan_windows_dir(&root, 3, &mut apps);
    }
    apps
}

#[cfg(target_os = "macos")]
fn scan_macos_dir(dir: &Path, depth: u8, out: &mut Vec<InstalledApp>) {
    if depth == 0 || !dir.is_dir() {
        return;
    }
    let Ok(entries) = fs::read_dir(dir) else {
        return;
    };
    for entry in entries.flatten() {
        let path = entry.path();
        if path.is_dir() {
            if path
                .extension()
                .and_then(|e| e.to_str())
                .map(|e| e.eq_ignore_ascii_case("app"))
                .unwrap_or(false)
            {
                if let Some(stem) = path.file_stem().and_then(|s| s.to_str()) {
                    out.push(InstalledApp {
                        name: stem.to_string(),
                        target: path.to_string_lossy().to_string(),
                        source: "Applications".into(),
                    });
                }
            } else {
                scan_macos_dir(&path, depth - 1, out);
            }
        }
    }
}

#[cfg(target_os = "macos")]
fn discover_os_apps() -> Vec<InstalledApp> {
    let mut apps = Vec::new();
    let mut roots = vec![
        PathBuf::from("/Applications"),
        PathBuf::from("/System/Applications"),
        PathBuf::from("/System/Applications/Utilities"),
    ];
    if let Some(home) = dirs::home_dir() {
        roots.push(home.join("Applications"));
    }
    for root in roots {
        scan_macos_dir(&root, 2, &mut apps);
    }
    apps
}

#[cfg(target_os = "linux")]
fn discover_os_apps() -> Vec<InstalledApp> {
    let mut apps = Vec::new();
    let mut roots = Vec::new();
    if let Some(home) = dirs::home_dir() {
        roots.push(home.join(".local/share/applications"));
    }
    roots.extend([
        PathBuf::from("/usr/share/applications"),
        PathBuf::from("/usr/local/share/applications"),
        PathBuf::from("/var/lib/flatpak/exports/share/applications"),
        PathBuf::from("/var/lib/snapd/desktop/applications"),
    ]);

    for root in roots {
        let Ok(entries) = fs::read_dir(&root) else {
            continue;
        };
        for entry in entries.flatten() {
            let path = entry.path();
            if path
                .extension()
                .and_then(|e| e.to_str())
                .map(|e| e == "desktop")
                .unwrap_or(false)
            {
                if let Ok(content) = fs::read_to_string(&path) {
                    if let Some((name, exec)) = parse_desktop_entry(&content) {
                        apps.push(InstalledApp {
                            name,
                            target: exec,
                            source: "Desktop Entry".into(),
                        });
                    }
                }
            }
        }
    }
    apps
}

#[cfg(not(any(target_os = "windows", target_os = "macos", target_os = "linux")))]
fn discover_os_apps() -> Vec<InstalledApp> {
    Vec::new()
}

pub fn list_installed_apps() -> Vec<InstalledApp> {
    let mut seen: HashSet<String> = HashSet::new();
    let mut result = Vec::new();

    for app in preset_apps() {
        if seen.insert(app.name.to_lowercase()) {
            result.push(app);
        }
    }

    let mut discovered = Vec::new();
    for app in discover_os_apps() {
        if seen.insert(app.name.to_lowercase()) {
            discovered.push(app);
        }
    }
    discovered.sort_by(|a, b| a.name.to_lowercase().cmp(&b.name.to_lowercase()));
    result.extend(discovered);
    result
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn desktop_entry_parses_valid_and_strips_field_codes() {
        let content = r#"
[Desktop Entry]
Type=Application
Name=Firefox
Exec=/usr/bin/firefox %u
Icon=firefox

[Desktop Action new-window]
Name=New Window
Exec=/usr/bin/firefox --new-window
"#;
        let parsed = parse_desktop_entry(content);
        assert_eq!(
            parsed,
            Some(("Firefox".to_string(), "/usr/bin/firefox".to_string()))
        );
    }

    #[test]
    fn desktop_entry_skips_nodisplay() {
        let content = r#"
[Desktop Entry]
Type=Application
Name=Hidden Helper
Exec=/usr/bin/helper %F
NoDisplay=true
"#;
        assert_eq!(parse_desktop_entry(content), None);
    }

    #[test]
    fn noise_shortcut_filter_works() {
        assert!(is_noise_shortcut("Uninstall App"));
        assert!(is_noise_shortcut("Project README"));
        assert!(!is_noise_shortcut("Google Chrome"));
    }
}
