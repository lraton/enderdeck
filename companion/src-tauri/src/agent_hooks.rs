use serde::Serialize;
use serde_json::{json, Map, Value};
use std::env;
use std::fs;
use std::path::{Path, PathBuf};

const HOOK_MARKER: &str = "enderdeck-agent-hook";

#[derive(Debug, Clone, Serialize)]
pub struct DetectedAgentHook {
    pub kind: String,
    pub name: String,
    pub detected: bool,
    pub installed: bool,
    pub supports_auto_install: bool,
    pub config_path: String,
    pub detail: String,
}

#[derive(Debug, Clone, Serialize)]
pub struct HookActionSummary {
    pub installed: Vec<String>,
    pub skipped: Vec<String>,
    pub errors: Vec<String>,
    pub script_path: String,
}

fn hooks_script_dir() -> PathBuf {
    dirs::config_dir()
        .unwrap_or_else(|| PathBuf::from("."))
        .join("enderdeck")
        .join("hooks")
}

#[cfg(windows)]
fn hook_script_path() -> PathBuf {
    hooks_script_dir().join("enderdeck-agent-hook.ps1")
}

#[cfg(not(windows))]
fn hook_script_path() -> PathBuf {
    hooks_script_dir().join("enderdeck-agent-hook.sh")
}

#[cfg(windows)]
const PS1_SCRIPT: &str = r#"param(
    [string]$Kind = "generic",
    [string]$Event = "run"
)
$ErrorActionPreference = "SilentlyContinue"
$ProgressPreference = "SilentlyContinue"

function Trunc([string]$s, [int]$max) {
    if ([string]::IsNullOrEmpty($s)) { return "" }
    $s = ($s -replace "[\r\n]+", " ").Trim()
    if ($s.Length -gt $max) { return $s.Substring(0, $max) }
    return $s
}

$raw = ""
try {
    if ([Console]::IsInputRedirected) {
        $raw = [Console]::In.ReadToEnd()
    }
} catch {}

$model = "default"
$tool = ""
$detail = ""
$err = ""
$isQuestion = $false
if (-not [string]::IsNullOrWhiteSpace($raw)) {
    try {
        $data = $raw | ConvertFrom-Json
        if ($data.modelName) { $model = [string]$data.modelName }
        elseif ($data.model) { $model = [string]$data.model }
        if ($data.toolCall -and $data.toolCall.name) { $tool = [string]$data.toolCall.name }
        elseif ($data.tool_name) { $tool = [string]$data.tool_name }
        elseif ($data.toolName) { $tool = [string]$data.toolName }
        if ($data.error) { $err = [string]$data.error }

        $args = $null
        if ($data.toolCall -and $data.toolCall.args) { $args = $data.toolCall.args }
        elseif ($data.tool_input) { $args = $data.tool_input }
        elseif ($data.input) { $args = $data.input }
        else { $args = $data }

        if ($args) {
            if ($args.CommandLine) { $detail = "$ $($args.CommandLine)" }
            elseif ($args.command) { $detail = "$ $($args.command)" }
            elseif ($args.cmd) { $detail = "$ $($args.cmd)" }
            elseif ($args.questions -and $args.questions.Count -gt 0 -and $args.questions[0].question) {
                $isQuestion = $true
                $q = [string]$args.questions[0].question
                $opts = ""
                if ($args.questions[0].options) {
                    $labels = @($args.questions[0].options | ForEach-Object { $_.label } | Where-Object { $_ })
                    if ($labels.Count -gt 0) { $opts = " [" + ($labels -join " / ") + "]" }
                }
                $detail = "ASK: $q$opts"
            }
            elseif ($args.question) {
                $isQuestion = $true
                $detail = "ASK: $($args.question)"
            }
            elseif ($args.TargetFile) { $detail = [System.IO.Path]::GetFileName([string]$args.TargetFile) }
            elseif ($args.file_path) { $detail = [System.IO.Path]::GetFileName([string]$args.file_path) }
            elseif ($args.Path) { $detail = [System.IO.Path]::GetFileName([string]$args.Path) }
            elseif ($args.path) { $detail = [System.IO.Path]::GetFileName([string]$args.path) }
            elseif ($args.query) { $detail = [string]$args.query }
            elseif ($args.message) { $detail = [string]$args.message }
            elseif ($args.prompt) { $detail = [string]$args.prompt }
        }
        if (-not $detail -and $data.message) { $detail = [string]$data.message }
    } catch {}
}

$pretty = switch ($Kind) {
    "antigravity" { "Antigravity" }
    "claude"      { "Claude Code" }
    "cursor"      { "Cursor" }
    "codex"       { "Codex CLI" }
    "copilot"     { "Copilot" }
    default       { $Kind }
}

$st = "run"
$msg = "Working..."
switch ($Event) {
    "start"     { $st = "idle"; $msg = "Session started" }
    "run"       { $st = "run";  $msg = if ($detail) { $detail } else { "Thinking..." } }
    "pre_tool"  {
        if ($isQuestion -or ($tool -match "ask_question|AskUserQuestion|permission|approval")) {
            $st = "wait"
            $msg = if ($detail) { $detail } elseif ($tool) { "Approve $tool?" } else { "Needs input" }
        } else {
            $st = "run"
            $msg = if ($tool -and $detail) { "$tool: $detail" } elseif ($tool) { "Running $tool" } elseif ($detail) { $detail } else { "Running tool" }
        }
    }
    "post_tool" {
        if ($err) { $st = "err"; $msg = "Error: $err" }
        else { $st = "run"; $msg = if ($tool -and $detail) { "OK $tool ($detail)" } elseif ($tool) { "Done: $tool" } else { "Tool finished" } }
    }
    "wait"      {
        $st = "wait"
        $msg = if ($detail) { $detail } elseif ($tool) { "Approve $tool?" } else { "Needs approval" }
    }
    "done"      {
        if ($err) { $st = "err"; $msg = "Error: $err" }
        else { $st = "done"; $msg = "Ready" }
    }
    default     { $st = "run"; $msg = if ($detail) { $detail } else { $Event } }
}

$payload = @{
    id    = (Trunc $Kind 15)
    name  = (Trunc $pretty 19)
    kind  = (Trunc $Kind 15)
    model = (Trunc $model 19)
    st    = $st
    msg   = (Trunc $msg 180)
} | ConvertTo-Json -Compress

try {
    $null = Invoke-RestMethod -Uri "http://127.0.0.1:17350/agent" -Method Post -Body $payload -ContentType "application/json; charset=utf-8" -TimeoutSec 1
} catch {}

if ($Kind -eq "antigravity" -and $Event -eq "done") {
    Write-Output '{"decision":"stop"}'
} else {
    Write-Output '{}'
}
exit 0
"#;

#[cfg(not(windows))]
const SH_SCRIPT: &str = r#"#!/usr/bin/env sh
KIND="${1:-generic}"
EVENT="${2:-run}"
RAW=""
if [ ! -t 0 ]; then
  RAW="$(cat 2>/dev/null || true)"
fi

MODEL="default"
TOOL=""
DETAIL=""
IS_Q="0"
ERR=""
if [ -n "$RAW" ] && command -v python3 >/dev/null 2>&1; then
  PARSED="$(printf '%s' "$RAW" | python3 -c '
import json, os, sys
try:
    d = json.load(sys.stdin)
except Exception:
    d = {}
m = d.get("modelName") or d.get("model") or "default"
tc = d.get("toolCall") if isinstance(d.get("toolCall"), dict) else {}
t = tc.get("name") or d.get("tool_name") or d.get("toolName") or ""
e = d.get("error") or ""
args = tc.get("args") or d.get("tool_input") or d.get("input") or d
if not isinstance(args, dict):
    args = {}
detail = ""
is_q = "0"
cmd = args.get("CommandLine") or args.get("command") or args.get("cmd")
qs = args.get("questions")
if cmd:
    detail = "$ " + str(cmd)
elif isinstance(qs, list) and qs and isinstance(qs[0], dict) and qs[0].get("question"):
    is_q = "1"
    opts = [str(o.get("label")) for o in (qs[0].get("options") or []) if isinstance(o, dict) and o.get("label")]
    opt_str = (" [" + " / ".join(opts) + "]") if opts else ""
    detail = "ASK: " + str(qs[0]["question"]) + opt_str
elif args.get("question"):
    is_q = "1"
    detail = "ASK: " + str(args["question"])
elif args.get("TargetFile") or args.get("file_path") or args.get("Path") or args.get("path"):
    fp = str(args.get("TargetFile") or args.get("file_path") or args.get("Path") or args.get("path"))
    detail = os.path.basename(fp) or fp
elif args.get("query") or args.get("message") or args.get("prompt") or d.get("message"):
    detail = str(args.get("query") or args.get("message") or args.get("prompt") or d.get("message"))
print(str(m)[:19].replace("\n", " "))
print(str(t)[:30].replace("\n", " "))
print(str(e)[:60].replace("\n", " "))
print(detail[:160].replace("\n", " "))
print(is_q)
' 2>/dev/null || true)"
  if [ -n "$PARSED" ]; then
    MODEL="$(printf '%s\n' "$PARSED" | sed -n '1p')"
    TOOL="$(printf '%s\n' "$PARSED" | sed -n '2p')"
    ERR="$(printf '%s\n' "$PARSED" | sed -n '3p')"
    DETAIL="$(printf '%s\n' "$PARSED" | sed -n '4p')"
    IS_Q="$(printf '%s\n' "$PARSED" | sed -n '5p')"
  fi
fi

case "$KIND" in
  antigravity) PRETTY="Antigravity" ;;
  claude)      PRETTY="Claude Code" ;;
  cursor)      PRETTY="Cursor" ;;
  codex)       PRETTY="Codex CLI" ;;
  copilot)     PRETTY="Copilot" ;;
  *)           PRETTY="$KIND" ;;
esac

ST="run"
MSG="Working..."
case "$EVENT" in
  start)     ST="idle"; MSG="Session started" ;;
  run)       ST="run";  MSG="${DETAIL:-Thinking...}" ;;
  pre_tool)
    case "$TOOL" in
      *ask_question*|*AskUserQuestion*|*permission*|*approval*) IS_Q="1" ;;
    esac
    if [ "$IS_Q" = "1" ]; then
      ST="wait"
      MSG="${DETAIL:-Approve ${TOOL:-action}?}"
    else
      ST="run"
      if [ -n "$TOOL" ] && [ -n "$DETAIL" ]; then MSG="$TOOL: $DETAIL"
      elif [ -n "$TOOL" ]; then MSG="Running $TOOL"
      else MSG="${DETAIL:-Running tool}"; fi
    fi ;;
  post_tool)
    if [ -n "$ERR" ]; then ST="err"; MSG="Error: $ERR"
    elif [ -n "$TOOL" ] && [ -n "$DETAIL" ]; then ST="run"; MSG="OK $TOOL ($DETAIL)"
    else ST="run"; MSG="${TOOL:+Done: $TOOL}"; MSG="${MSG:-Tool finished}"; fi ;;
  wait)      ST="wait"; MSG="${DETAIL:-${TOOL:+Approve $TOOL?}}"; MSG="${MSG:-Needs approval}" ;;
  done)
    if [ -n "$ERR" ]; then ST="err"; MSG="Error: $ERR"
    else ST="done"; MSG="Ready"; fi ;;
  *)         ST="run"; MSG="${DETAIL:-$EVENT}" ;;
esac

if command -v curl >/dev/null 2>&1; then
  esc() { printf '%s' "$1" | sed 's/\\/\\\\/g; s/"/\\"/g' | cut -c1-180; }
  BODY="{\"id\":\"$(esc "$KIND")\",\"name\":\"$(esc "$PRETTY")\",\"kind\":\"$(esc "$KIND")\",\"model\":\"$(esc "$MODEL")\",\"st\":\"$ST\",\"msg\":\"$(esc "$MSG")\"}"
  curl -sS --max-time 1 -X POST -H "Content-Type: application/json" -d "$BODY" "http://127.0.0.1:17350/agent" >/dev/null 2>&1 || true
fi

if [ "$KIND" = "antigravity" ] && [ "$EVENT" = "done" ]; then
  printf '{"decision":"stop"}\n'
else
  printf '{}\n'
fi
exit 0
"#;

pub fn ensure_hook_script() -> Result<PathBuf, String> {
    let path = hook_script_path();
    if let Some(parent) = path.parent() {
        fs::create_dir_all(parent).map_err(|e| format!("Failed to create hook dir: {e}"))?;
    }

    #[cfg(windows)]
    {
        fs::write(&path, PS1_SCRIPT).map_err(|e| format!("Failed to write hook script: {e}"))?;
    }

    #[cfg(not(windows))]
    {
        use std::os::unix::fs::PermissionsExt;
        fs::write(&path, SH_SCRIPT).map_err(|e| format!("Failed to write hook script: {e}"))?;
        let mut perms = fs::metadata(&path)
            .map_err(|e| format!("Failed to stat hook script: {e}"))?
            .permissions();
        perms.set_mode(0o755);
        fs::set_permissions(&path, perms)
            .map_err(|e| format!("Failed to chmod hook script: {e}"))?;
    }

    Ok(path)
}

pub fn refresh_installed_hook_script() {
    let path = hook_script_path();
    if path.is_file() {
        let _ = ensure_hook_script();
    }
}

fn hook_command_for(script: &Path, kind: &str, event: &str) -> String {
    let s = script.to_string_lossy();
    #[cfg(windows)]
    {
        format!(
            "powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass -File \"{}\" {} {}",
            s, kind, event
        )
    }
    #[cfg(not(windows))]
    {
        format!("\"{}\" {} {}", s, kind, event)
    }
}

fn find_in_path(names: &[&str]) -> Option<PathBuf> {
    #[allow(unused_mut)]
    let mut dirs_to_search: Vec<PathBuf> = env::var_os("PATH")
        .map(|p| env::split_paths(&p).collect())
        .unwrap_or_default();

    #[cfg(not(windows))]
    {
        dirs_to_search.push(PathBuf::from("/opt/homebrew/bin"));
        dirs_to_search.push(PathBuf::from("/usr/local/bin"));
        if let Some(home) = dirs::home_dir() {
            dirs_to_search.push(home.join(".local").join("bin"));
            dirs_to_search.push(home.join(".cargo").join("bin"));
            dirs_to_search.push(home.join(".npm-global").join("bin"));
        }
    }

    for dir in dirs_to_search {
        for name in names {
            let direct = dir.join(name);
            if direct.is_file() {
                return Some(direct);
            }
            #[cfg(windows)]
            for ext in ["exe", "cmd", "bat"] {
                let with_ext = dir.join(format!("{}.{}", name, ext));
                if with_ext.is_file() {
                    return Some(with_ext);
                }
            }
        }
    }
    None
}

fn parse_json_object_or_empty(raw: &str) -> Result<Map<String, Value>, String> {
    let trimmed = raw.trim();
    if trimmed.is_empty() {
        return Ok(Map::new());
    }
    let val: Value =
        serde_json::from_str(trimmed).map_err(|e| format!("Invalid JSON in config: {e}"))?;
    val.as_object()
        .cloned()
        .ok_or_else(|| "Expected top-level JSON object".to_string())
}

// --- Antigravity (~/.gemini/config/hooks.json) ---

pub fn merge_antigravity_hooks(raw: &str, script: &Path) -> Result<String, String> {
    let mut root = parse_json_object_or_empty(raw)?;
    let hook_entry = |ev: &str| {
        json!({
            "type": "command",
            "command": hook_command_for(script, "antigravity", ev),
            "timeout": 5
        })
    };
    root.insert(
        "enderdeck".to_string(),
        json!({
            "SessionStart": [hook_entry("start")],
            "PreInvocation": [hook_entry("run")],
            "PreToolUse": [
                {
                    "matcher": "*",
                    "hooks": [hook_entry("pre_tool")]
                }
            ],
            "PostToolUse": [
                {
                    "matcher": "*",
                    "hooks": [hook_entry("post_tool")]
                }
            ],
            "PermissionRequest": [
                {
                    "matcher": "*",
                    "hooks": [hook_entry("wait")]
                }
            ],
            "Notification": [
                {
                    "matcher": "*",
                    "hooks": [hook_entry("wait")]
                }
            ],
            "Stop": [hook_entry("done")]
        }),
    );
    serde_json::to_string_pretty(&Value::Object(root))
        .map_err(|e| format!("Failed to serialize JSON: {e}"))
}

pub fn remove_antigravity_hooks(raw: &str) -> Result<String, String> {
    let mut root = parse_json_object_or_empty(raw)?;
    root.remove("enderdeck");
    serde_json::to_string_pretty(&Value::Object(root))
        .map_err(|e| format!("Failed to serialize JSON: {e}"))
}

// --- Claude Code (~/.claude/settings.json) ---

pub fn merge_claude_settings(raw: &str, script: &Path) -> Result<String, String> {
    let mut root = parse_json_object_or_empty(raw)?;
    let hooks_val = root
        .entry("hooks".to_string())
        .or_insert_with(|| Value::Object(Map::new()));
    let hooks_obj = hooks_val
        .as_object_mut()
        .ok_or_else(|| "Expected 'hooks' to be a JSON object".to_string())?;

    let upsert_event = |obj: &mut Map<String, Value>,
                        event_key: &str,
                        with_matcher: bool,
                        hook_ev: &str|
     -> Result<(), String> {
        let arr_val = obj
            .entry(event_key.to_string())
            .or_insert_with(|| Value::Array(Vec::new()));
        let arr = arr_val
            .as_array_mut()
            .ok_or_else(|| format!("Expected 'hooks.{event_key}' to be an array"))?;
        arr.retain(|item| !item.to_string().contains(HOOK_MARKER));

        let hook_cmd = json!({
            "type": "command",
            "command": hook_command_for(script, "claude", hook_ev),
            "timeout": 5
        });
        let entry = if with_matcher {
            json!({
                "matcher": "*",
                "hooks": [hook_cmd]
            })
        } else {
            json!({
                "hooks": [hook_cmd]
            })
        };
        arr.push(entry);
        Ok(())
    };

    upsert_event(hooks_obj, "PreToolUse", true, "pre_tool")?;
    upsert_event(hooks_obj, "PostToolUse", true, "post_tool")?;
    upsert_event(hooks_obj, "PermissionRequest", true, "wait")?;
    upsert_event(hooks_obj, "Notification", true, "wait")?;
    upsert_event(hooks_obj, "Stop", false, "done")?;

    serde_json::to_string_pretty(&Value::Object(root))
        .map_err(|e| format!("Failed to serialize JSON: {e}"))
}

pub fn remove_claude_settings(raw: &str) -> Result<String, String> {
    let mut root = parse_json_object_or_empty(raw)?;
    if let Some(hooks_obj) = root.get_mut("hooks").and_then(|v| v.as_object_mut()) {
        for (_k, val) in hooks_obj.iter_mut() {
            if let Some(arr) = val.as_array_mut() {
                arr.retain(|item| !item.to_string().contains(HOOK_MARKER));
            }
        }
    }
    serde_json::to_string_pretty(&Value::Object(root))
        .map_err(|e| format!("Failed to serialize JSON: {e}"))
}

// --- Cursor (~/.cursor/hooks.json) ---

pub fn merge_cursor_hooks(raw: &str, script: &Path) -> Result<String, String> {
    let mut root = parse_json_object_or_empty(raw)?;
    if !root.contains_key("version") {
        root.insert("version".to_string(), json!(1));
    }
    let hooks_val = root
        .entry("hooks".to_string())
        .or_insert_with(|| Value::Object(Map::new()));
    let hooks_obj = hooks_val
        .as_object_mut()
        .ok_or_else(|| "Expected 'hooks' to be a JSON object".to_string())?;

    let upsert = |obj: &mut Map<String, Value>, key: &str, hook_ev: &str| -> Result<(), String> {
        let arr_val = obj
            .entry(key.to_string())
            .or_insert_with(|| Value::Array(Vec::new()));
        let arr = arr_val
            .as_array_mut()
            .ok_or_else(|| format!("Expected 'hooks.{key}' to be an array"))?;
        arr.retain(|item| !item.to_string().contains(HOOK_MARKER));
        arr.push(json!({
            "command": hook_command_for(script, "cursor", hook_ev)
        }));
        Ok(())
    };

    upsert(hooks_obj, "beforeShellExecution", "pre_tool")?;
    upsert(hooks_obj, "afterFileEdit", "post_tool")?;
    upsert(hooks_obj, "stop", "done")?;

    serde_json::to_string_pretty(&Value::Object(root))
        .map_err(|e| format!("Failed to serialize JSON: {e}"))
}

pub fn remove_cursor_hooks(raw: &str) -> Result<String, String> {
    let mut root = parse_json_object_or_empty(raw)?;
    if let Some(hooks_obj) = root.get_mut("hooks").and_then(|v| v.as_object_mut()) {
        for (_k, val) in hooks_obj.iter_mut() {
            if let Some(arr) = val.as_array_mut() {
                arr.retain(|item| !item.to_string().contains(HOOK_MARKER));
            }
        }
    }
    serde_json::to_string_pretty(&Value::Object(root))
        .map_err(|e| format!("Failed to serialize JSON: {e}"))
}

// --- Codex CLI (~/.codex/config.toml) ---

fn toml_escape(s: &str) -> String {
    s.replace('\\', "\\\\").replace('"', "\\\"")
}

fn build_codex_notify_line(script: &Path) -> String {
    let s = toml_escape(&script.to_string_lossy());
    #[cfg(windows)]
    {
        format!(
            "notify = [\"powershell\", \"-NoProfile\", \"-NonInteractive\", \"-ExecutionPolicy\", \"Bypass\", \"-File\", \"{}\", \"codex\", \"done\"]",
            s
        )
    }
    #[cfg(not(windows))]
    {
        format!("notify = [\"{}\", \"codex\", \"done\"]", s)
    }
}

pub fn merge_codex_toml(raw: &str, script: &Path) -> Result<String, String> {
    let notify_line = build_codex_notify_line(script);
    let mut lines: Vec<String> = if raw.is_empty() {
        Vec::new()
    } else {
        raw.lines().map(|l| l.to_string()).collect()
    };

    let mut replaced = false;
    let mut in_top_level = true;
    for line in &mut lines {
        let trimmed = line.trim_start();
        if trimmed.starts_with('[') {
            in_top_level = false;
        }
        if in_top_level && trimmed.starts_with("notify") && trimmed[6..].trim_start().starts_with('=') {
            if line.contains(HOOK_MARKER) {
                *line = notify_line.clone();
                replaced = true;
            } else {
                return Err(
                    "Codex config.toml already has a custom 'notify' setting; leaving it untouched."
                        .to_string(),
                );
            }
        }
    }

    if !replaced {
        lines.insert(0, notify_line);
    }

    let mut out = lines.join("\n");
    if !out.ends_with('\n') {
        out.push('\n');
    }
    Ok(out)
}

pub fn remove_codex_toml(raw: &str) -> Result<String, String> {
    let kept: Vec<&str> = raw
        .lines()
        .filter(|line| !line.contains(HOOK_MARKER))
        .collect();
    let mut out = kept.join("\n");
    if !out.is_empty() && !out.ends_with('\n') {
        out.push('\n');
    }
    Ok(out)
}

// --- Detection & Orchestration ---

pub fn detect_agents() -> Vec<DetectedAgentHook> {
    let home = dirs::home_dir();
    let mut list = Vec::new();

    // 1. Antigravity
    {
        let agy_dirs = home
            .as_ref()
            .map(|h| {
                [
                    h.join(".gemini").join("antigravity"),
                    h.join(".gemini").join("antigravity-cli"),
                    h.join(".gemini").join("antigravity-ide"),
                    h.join(".gemini").join("config"),
                ]
                .into_iter()
                .any(|p| p.exists())
            })
            .unwrap_or(false);
        let agy_bin = find_in_path(&["agy", "antigravity"]);
        let cfg_path = home
            .as_ref()
            .map(|h| h.join(".gemini").join("config").join("hooks.json"))
            .unwrap_or_else(|| PathBuf::from("~/.gemini/config/hooks.json"));
        let installed = fs::read_to_string(&cfg_path)
            .ok()
            .and_then(|s| serde_json::from_str::<Value>(&s).ok())
            .and_then(|v| v.as_object().map(|o| o.contains_key("enderdeck")))
            .unwrap_or(false);

        let detail = if installed {
            "EnderDeck lifecycle hooks active in hooks.json".to_string()
        } else if agy_dirs || agy_bin.is_some() {
            "Detected Antigravity (~/.gemini)".to_string()
        } else {
            "Not detected on this PC".to_string()
        };

        list.push(DetectedAgentHook {
            kind: "antigravity".into(),
            name: "Antigravity".into(),
            detected: agy_dirs || agy_bin.is_some(),
            installed,
            supports_auto_install: true,
            config_path: cfg_path.to_string_lossy().to_string(),
            detail,
        });
    }

    // 2. Claude Code
    {
        let dir_exists = home
            .as_ref()
            .map(|h| h.join(".claude").exists())
            .unwrap_or(false);
        let bin = find_in_path(&["claude"]);
        let cfg_path = home
            .as_ref()
            .map(|h| h.join(".claude").join("settings.json"))
            .unwrap_or_else(|| PathBuf::from("~/.claude/settings.json"));
        let installed = fs::read_to_string(&cfg_path)
            .map(|s| s.contains(HOOK_MARKER))
            .unwrap_or(false);

        let detail = if installed {
            "EnderDeck hooks active in settings.json".to_string()
        } else if dir_exists || bin.is_some() {
            "Detected Claude Code".to_string()
        } else {
            "Not detected on this PC".to_string()
        };

        list.push(DetectedAgentHook {
            kind: "claude".into(),
            name: "Claude Code".into(),
            detected: dir_exists || bin.is_some(),
            installed,
            supports_auto_install: true,
            config_path: cfg_path.to_string_lossy().to_string(),
            detail,
        });
    }

    // 3. Cursor
    {
        let dir_exists = home
            .as_ref()
            .map(|h| h.join(".cursor").exists())
            .unwrap_or(false);
        let bin = find_in_path(&["cursor"]);
        let cfg_path = home
            .as_ref()
            .map(|h| h.join(".cursor").join("hooks.json"))
            .unwrap_or_else(|| PathBuf::from("~/.cursor/hooks.json"));
        let installed = fs::read_to_string(&cfg_path)
            .map(|s| s.contains(HOOK_MARKER))
            .unwrap_or(false);

        let detail = if installed {
            "EnderDeck hooks active in hooks.json".to_string()
        } else if dir_exists || bin.is_some() {
            "Detected Cursor".to_string()
        } else {
            "Not detected on this PC".to_string()
        };

        list.push(DetectedAgentHook {
            kind: "cursor".into(),
            name: "Cursor".into(),
            detected: dir_exists || bin.is_some(),
            installed,
            supports_auto_install: true,
            config_path: cfg_path.to_string_lossy().to_string(),
            detail,
        });
    }

    // 4. Codex CLI
    {
        let dir_exists = home
            .as_ref()
            .map(|h| h.join(".codex").exists())
            .unwrap_or(false);
        let bin = find_in_path(&["codex"]);
        let cfg_path = home
            .as_ref()
            .map(|h| h.join(".codex").join("config.toml"))
            .unwrap_or_else(|| PathBuf::from("~/.codex/config.toml"));
        let installed = fs::read_to_string(&cfg_path)
            .map(|s| s.contains(HOOK_MARKER))
            .unwrap_or(false);

        let detail = if installed {
            "EnderDeck notify hook active in config.toml".to_string()
        } else if dir_exists || bin.is_some() {
            "Detected Codex CLI".to_string()
        } else {
            "Not detected on this PC".to_string()
        };

        list.push(DetectedAgentHook {
            kind: "codex".into(),
            name: "Codex CLI".into(),
            detected: dir_exists || bin.is_some(),
            installed,
            supports_auto_install: true,
            config_path: cfg_path.to_string_lossy().to_string(),
            detail,
        });
    }

    // 5. GitHub Copilot
    {
        let dir_exists = home
            .as_ref()
            .map(|h| h.join(".copilot").exists())
            .unwrap_or(false);
        let bin = find_in_path(&["copilot"]);

        let detail = if dir_exists || bin.is_some() {
            "Detected Copilot (hooks are configured per repository)".to_string()
        } else {
            "Per-repo hooks only (.github/hooks/*.json)".to_string()
        };

        list.push(DetectedAgentHook {
            kind: "copilot".into(),
            name: "GitHub Copilot".into(),
            detected: dir_exists || bin.is_some(),
            installed: false,
            supports_auto_install: false,
            config_path: ".github/hooks/*.json (per repo)".into(),
            detail,
        });
    }

    // Put detected agents first while preserving relative order
    list.sort_by_key(|a| !a.detected);
    list
}

fn read_or_empty(path: &Path) -> Result<String, String> {
    if !path.exists() {
        return Ok(String::new());
    }
    fs::read_to_string(path).map_err(|e| format!("Failed to read {}: {e}", path.display()))
}

fn write_with_parent(path: &Path, content: &str) -> Result<(), String> {
    if let Some(parent) = path.parent() {
        fs::create_dir_all(parent)
            .map_err(|e| format!("Failed to create {}: {e}", parent.display()))?;
    }
    fs::write(path, content).map_err(|e| format!("Failed to write {}: {e}", path.display()))
}

pub fn install_hooks(kinds: Option<Vec<String>>) -> Result<HookActionSummary, String> {
    let script = ensure_hook_script()?;
    let detected = detect_agents();

    let targets: Vec<DetectedAgentHook> = match kinds {
        Some(list) => detected
            .into_iter()
            .filter(|a| list.iter().any(|k| k == &a.kind))
            .collect(),
        None => detected.into_iter().filter(|a| a.detected).collect(),
    };

    let mut summary = HookActionSummary {
        installed: Vec::new(),
        skipped: Vec::new(),
        errors: Vec::new(),
        script_path: script.to_string_lossy().to_string(),
    };

    for ag in targets {
        if !ag.supports_auto_install {
            summary.skipped.push(ag.name);
            continue;
        }
        let cfg_path = PathBuf::from(&ag.config_path);
        let raw = match read_or_empty(&cfg_path) {
            Ok(r) => r,
            Err(e) => {
                summary.errors.push(format!("{}: {}", ag.name, e));
                continue;
            }
        };

        let merged = match ag.kind.as_str() {
            "antigravity" => merge_antigravity_hooks(&raw, &script),
            "claude" => merge_claude_settings(&raw, &script),
            "cursor" => merge_cursor_hooks(&raw, &script),
            "codex" => merge_codex_toml(&raw, &script),
            _ => {
                summary.skipped.push(ag.name);
                continue;
            }
        };

        match merged.and_then(|out| write_with_parent(&cfg_path, &out)) {
            Ok(()) => summary.installed.push(ag.name),
            Err(e) => summary.errors.push(format!("{}: {}", ag.name, e)),
        }
    }

    Ok(summary)
}

pub fn uninstall_hook(kind: &str) -> Result<String, String> {
    let detected = detect_agents();
    let Some(ag) = detected.into_iter().find(|a| a.kind == kind) else {
        return Err(format!("Unknown agent kind: {kind}"));
    };
    if !ag.supports_auto_install {
        return Err(format!("{} does not support auto-removal", ag.name));
    }

    let cfg_path = PathBuf::from(&ag.config_path);
    if !cfg_path.exists() {
        return Ok(format!("{} config not found; nothing to remove", ag.name));
    }

    let raw = read_or_empty(&cfg_path)?;
    let updated = match kind {
        "antigravity" => remove_antigravity_hooks(&raw)?,
        "claude" => remove_claude_settings(&raw)?,
        "cursor" => remove_cursor_hooks(&raw)?,
        "codex" => remove_codex_toml(&raw)?,
        _ => return Err(format!("Unsupported agent kind: {kind}")),
    };
    write_with_parent(&cfg_path, &updated)?;
    Ok(format!("Removed EnderDeck hooks for {}", ag.name))
}

#[cfg(test)]
mod tests {
    use super::*;

    fn test_script() -> PathBuf {
        #[cfg(windows)]
        {
            PathBuf::from(r"C:\Users\demo\AppData\Roaming\enderdeck\hooks\enderdeck-agent-hook.ps1")
        }
        #[cfg(not(windows))]
        {
            PathBuf::from("/home/demo/.config/enderdeck/hooks/enderdeck-agent-hook.sh")
        }
    }

    #[test]
    fn antigravity_merge_and_remove_preserves_other_hooks() {
        let existing = r#"{
  "my-custom-hook": {
    "Stop": [{ "type": "command", "command": "./custom.sh" }]
  }
}"#;
        let merged = merge_antigravity_hooks(existing, &test_script()).unwrap();
        let v: Value = serde_json::from_str(&merged).unwrap();
        assert!(v.get("my-custom-hook").is_some());
        assert!(v.get("enderdeck").is_some());
        assert!(v["enderdeck"].get("PreToolUse").is_none());
        assert!(v["enderdeck"].get("Stop").is_some());

        let removed = remove_antigravity_hooks(&merged).unwrap();
        let v2: Value = serde_json::from_str(&removed).unwrap();
        assert!(v2.get("my-custom-hook").is_some());
        assert!(v2.get("enderdeck").is_none());
    }

    #[test]
    fn claude_merge_is_idempotent_and_preserves_existing() {
        let existing = r#"{
  "model": "sonnet",
  "hooks": {
    "PreToolUse": [
      { "matcher": "Bash", "hooks": [{ "type": "command", "command": "echo user" }] }
    ]
  }
}"#;
        let script = test_script();
        let once = merge_claude_settings(existing, &script).unwrap();
        let twice = merge_claude_settings(&once, &script).unwrap();
        let v: Value = serde_json::from_str(&twice).unwrap();
        assert_eq!(v["model"], "sonnet");
        let pre = v["hooks"]["PreToolUse"].as_array().unwrap();
        assert_eq!(pre.len(), 2);

        let removed = remove_claude_settings(&twice).unwrap();
        let v2: Value = serde_json::from_str(&removed).unwrap();
        let pre2 = v2["hooks"]["PreToolUse"].as_array().unwrap();
        assert_eq!(pre2.len(), 1);
    }

    #[test]
    fn cursor_merge_and_remove() {
        let script = test_script();
        let merged = merge_cursor_hooks("", &script).unwrap();
        let v: Value = serde_json::from_str(&merged).unwrap();
        assert_eq!(v["version"], 1);
        assert_eq!(v["hooks"]["stop"].as_array().unwrap().len(), 1);

        let removed = remove_cursor_hooks(&merged).unwrap();
        let v2: Value = serde_json::from_str(&removed).unwrap();
        assert_eq!(v2["hooks"]["stop"].as_array().unwrap().len(), 0);
    }

    #[test]
    fn codex_merge_respects_custom_notify_and_removes_own() {
        let script = test_script();
        let custom = "model = \"o3\"\nnotify = [\"my-script.sh\"]\n";
        assert!(merge_codex_toml(custom, &script).is_err());

        let clean = "model = \"o3\"\n\n[profiles.fast]\nmodel = \"o4-mini\"\n";
        let merged = merge_codex_toml(clean, &script).unwrap();
        assert!(merged.starts_with("notify = ["));
        assert!(merged.contains(HOOK_MARKER));

        let merged_twice = merge_codex_toml(&merged, &script).unwrap();
        assert_eq!(merged_twice.matches(HOOK_MARKER).count(), 1);

        let removed = remove_codex_toml(&merged_twice).unwrap();
        assert!(!removed.contains(HOOK_MARKER));
        assert!(removed.contains("model = \"o3\""));
    }
}
