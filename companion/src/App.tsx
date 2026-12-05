import React, { useEffect, useState } from "react";
import {
  AlertTriangle,
  Bot,
  Check,
  CheckCircle2,
  Copy,
  Crosshair,
  Download,
  Grid2X2,
  RefreshCw,
  Save,
  Send,
  ShieldCheck,
  Sliders,
  Sparkles,
} from "lucide-react";
import { ICON_PRESETS, renderDeckIcon } from "./icons";
import {
  apiApplyTft,
  apiGetAgents,
  apiGetAutostart,
  apiGetConfig,
  apiGetDiagnostics,
  apiGetStatus,
  apiSendTestAgent,
  apiTriggerCalibrate,
  apiSetAutostart,
  apiSetSerial,
  apiSyncAllButtons,
  apiUpdateButton,
} from "./tauriBridge";
import {
  AgentRecord,
  CompanionConfig,
  ConnectionStatus,
  DeckButton,
  OsDiagnostics,
  TftSettings,
} from "./types";

type Tab = "deck" | "tft" | "agents" | "os";

const SWATCHES = [
  0x4ade80,
  0x38bdf8,
  0xa78bfa,
  0xf59e0b,
  0xef4444,
  0x94a3b8,
  0xec4899,
];

function hexStr(c: number): string {
  return "#" + c.toString(16).padStart(6, "0");
}

function Toggle({
  checked,
  onChange,
  label,
  hint,
}: {
  checked: boolean;
  onChange: (v: boolean) => void;
  label: string;
  hint?: string;
}) {
  return (
    <button
      type="button"
      className="toggle-row"
      onClick={() => onChange(!checked)}
      role="switch"
      aria-checked={checked}
    >
      <div className="toggle-text">
        <span className="toggle-label">{label}</span>
        {hint && <span className="toggle-hint">{hint}</span>}
      </div>
      <span className={`toggle-track ${checked ? "toggle-on" : ""}`}>
        <span className="toggle-thumb" />
      </span>
    </button>
  );
}

function Segmented({
  options,
  value,
  onChange,
}: {
  options: { value: number; label: string }[];
  value: number;
  onChange: (v: number) => void;
}) {
  return (
    <div className="seg-group">
      {options.map((opt) => (
        <button
          key={opt.value}
          type="button"
          className={`seg-btn ${value === opt.value ? "seg-btn-on" : ""}`}
          onClick={() => onChange(opt.value)}
        >
          {opt.label}
        </button>
      ))}
    </div>
  );
}

type ThemeMode = "system" | "dark" | "light";

export default function App() {
  const [tab, setTab] = useState<Tab>("deck");
  const [themeMode, setThemeMode] = useState<ThemeMode>(() => {
    const saved = typeof window !== "undefined" ? localStorage.getItem("enderdeck_theme") : null;
    return saved === "light" || saved === "dark" || saved === "system" ? saved : "system";
  });
  const [cfg, setCfg] = useState<CompanionConfig | null>(null);
  const [status, setStatus] = useState<ConnectionStatus | null>(null);
  const [agents, setAgents] = useState<AgentRecord[]>([]);
  const [diag, setDiag] = useState<OsDiagnostics | null>(null);
  const [autostart, setAutostart] = useState(false);

  const [deckPage, setDeckPage] = useState<0 | 1>(0);
  const [selectedIdx, setSelectedIdx] = useState(0);
  const [toast, setToast] = useState<string | null>(null);
  const [copiedKey, setCopiedKey] = useState<string | null>(null);

  const notify = (msg: string) => {
    setToast(msg);
    setTimeout(() => setToast(null), 2600);
  };

  const copyText = async (key: string, text: string) => {
    try {
      await navigator.clipboard.writeText(text);
      setCopiedKey(key);
      setTimeout(() => setCopiedKey(null), 1800);
    } catch {
      notify("Clipboard unavailable");
    }
  };

  useEffect(() => {
    apiGetConfig().then(setCfg);
    apiGetStatus().then(setStatus);
    apiGetDiagnostics().then(setDiag);
    apiGetAutostart().then(setAutostart);

    const id = setInterval(() => {
      apiGetStatus().then(setStatus);
      apiGetAgents().then(setAgents);
    }, 1500);
    return () => clearInterval(id);
  }, []);

  useEffect(() => {
    if (typeof window === "undefined") return;
    localStorage.setItem("enderdeck_theme", themeMode);
    const mq = window.matchMedia("(prefers-color-scheme: light)");
    const apply = () => {
      const resolved = themeMode === "system" ? (mq.matches ? "light" : "dark") : themeMode;
      document.documentElement.dataset.theme = resolved;
    };
    apply();
    if (themeMode === "system") {
      mq.addEventListener("change", apply);
      return () => mq.removeEventListener("change", apply);
    }
  }, [themeMode]);

  if (!cfg || !status) {
    return <div className="loading">Loading EnderDeck Companion...</div>;
  }

  const pageButtons = cfg.buttons.filter((b) => b.page === deckPage);
  const activeBtn =
    pageButtons.find((b) => b.index === selectedIdx) || pageButtons[0];

  const updateSelected = (patch: Partial<DeckButton>) => {
    if (!activeBtn) return;
    const updated = { ...activeBtn, ...patch };
    setCfg({
      ...cfg,
      buttons: cfg.buttons.map((b) =>
        b.page === updated.page && b.index === updated.index ? updated : b
      ),
    });
  };

  const saveButton = async () => {
    if (!activeBtn) return;
    await apiUpdateButton(activeBtn);
    notify(`Synced "${activeBtn.label}" to TFT35`);
  };

  const exportDeckTxt = () => {
    const lines = cfg.buttons.map((b) =>
      JSON.stringify({
        t: "btn_set",
        p: b.page,
        i: b.index,
        id: b.id,
        lbl: b.label,
        col: b.color,
        on: 0,
      })
    );
    const blob = new Blob([lines.join("\n") + "\n"], { type: "text/plain" });
    const url = URL.createObjectURL(blob);
    const a = document.createElement("a");
    a.href = url;
    a.download = "DECK.TXT";
    a.click();
    URL.revokeObjectURL(url);
    notify("Exported DECK.TXT for SD / USB");
  };

  const updateTft = (patch: Partial<TftSettings>) => {
    setCfg({ ...cfg, tft: { ...cfg.tft, ...patch } });
  };

  const actionPlaceholder =
    activeBtn?.action_type === "url"
      ? "https://github.com"
      : activeBtn?.action_type === "shell"
      ? "git status"
      : activeBtn?.action_type === "media"
      ? "play | next | prev | mute"
      : activeBtn?.action_type === "app"
      ? "terminal | code | files | calc"
      : "No target needed";

  const curlSnippet = `curl -X POST http://127.0.0.1:17350/agent -d '{"id":"a1","name":"Claude","kind":"claude","model":"Sonnet 4","st":"wait","msg":"Run tests?"}'`;

  return (
    <div className="shell">
      <header className="topbar">
        <div className="brand">
          <svg
            width="28"
            height="28"
            viewBox="0 0 256 256"
            aria-hidden="true"
            className="brand-logo"
          >
            <path
              fill="#4ADE80"
              fillRule="evenodd"
              d="M52 24H204A28 28 0 0 1 232 52V204A28 28 0 0 1 204 232H52A28 28 0 0 1 24 204V52A28 28 0 0 1 52 24ZM60 64V90H122V64ZM60 115V141H112V115ZM60 166V192H122V166ZM140 64V192H156A64 64 0 0 0 156 64ZM164 92A36 36 0 0 1 188 112L172 128A14 14 0 0 0 164 114Z"
            />
          </svg>
          <div>
            <div className="brand-title">
              EnderDeck<span className="brand-accent">.</span>
            </div>
            <div className="brand-sub">Desktop Companion</div>
          </div>
        </div>

        <div className="conn-bar">
          <span className={`pill ${status.connected ? "pill-ok" : "pill-warn"}`}>
            <span className="pill-dot" />
            {status.connected
              ? `LIVE · ${status.port} (v${status.fw_version ?? "?"})`
              : "SEARCHING TFT35"}
          </span>

          <select
            className="port-select"
            value={cfg.preferred_port ?? ""}
            onChange={(e) => {
              const p = e.target.value || null;
              setCfg({ ...cfg, preferred_port: p });
              apiSetSerial(p, cfg.baud_rate);
            }}
          >
            <option value="">Auto-detect port</option>
            {status.available_ports.map((p) => (
              <option key={p} value={p}>
                {p}
              </option>
            ))}
          </select>

          <button
            className="icon-btn"
            title="Reconnect Serial"
            onClick={() => {
              apiSetSerial(cfg.preferred_port, cfg.baud_rate);
              notify("Reconnecting serial...");
            }}
          >
            <RefreshCw size={16} />
          </button>
        </div>
      </header>

      <nav className="tabs">
        <button
          className={`tab ${tab === "deck" ? "tab-active" : ""}`}
          onClick={() => setTab("deck")}
        >
          <Grid2X2 size={16} />
          <span>Deck Editor</span>
        </button>
        <button
          className={`tab ${tab === "tft" ? "tab-active" : ""}`}
          onClick={() => setTab("tft")}
        >
          <Sliders size={16} />
          <span>TFT Settings</span>
        </button>
        <button
          className={`tab ${tab === "agents" ? "tab-active" : ""}`}
          onClick={() => setTab("agents")}
        >
          <Bot size={16} />
          <span>AI Agents</span>
        </button>
        <button
          className={`tab ${tab === "os" ? "tab-active" : ""}`}
          onClick={() => setTab("os")}
        >
          <ShieldCheck size={16} />
          <span>OS &amp; Permissions</span>
        </button>
      </nav>

      <main className="content">
        {tab === "deck" && (
          <div className="deck-layout">
            <section className="card deck-stage">
              <div className="section-head">
                <div>
                  <h3>TFT35 Rapid Keys</h3>
                  <p className="muted">
                    Tap a tile to customize its icon, color, and PC action
                  </p>
                </div>
                <div className="row-gap">
                  <button
                    className="btn-sec"
                    onClick={async () => {
                      await apiSyncAllButtons();
                      notify("Synced all 16 buttons to TFT35");
                    }}
                  >
                    <Send size={14} /> Sync All
                  </button>
                  <button className="btn-sec" onClick={exportDeckTxt}>
                    <Download size={14} /> DECK.TXT
                  </button>
                </div>
              </div>

              <div className="bezel-preview">
                <div className="deck-grid">
                  {pageButtons.map((b) => {
                    const col = hexStr(b.color);
                    const isSel = activeBtn?.index === b.index;
                    return (
                      <button
                        key={`${b.page}-${b.index}`}
                        type="button"
                        className={`deck-tile ${isSel ? "deck-tile-sel" : ""}`}
                        style={isSel ? { borderColor: col } : undefined}
                        onClick={() => setSelectedIdx(b.index)}
                      >
                        <span className="tile-icon">
                          {renderDeckIcon(b.id, col, 26)}
                        </span>
                        <span className="tile-lbl">{b.label}</span>
                        <span className="tile-badge">{b.action_type}</span>
                      </button>
                    );
                  })}
                </div>

                <div className="bezel-dots">
                  <button
                    type="button"
                    className={`dot-pill ${deckPage === 0 ? "dot-pill-on" : ""}`}
                    onClick={() => setDeckPage(0)}
                    aria-label="Page 1"
                  />
                  <button
                    type="button"
                    className={`dot-pill ${deckPage === 1 ? "dot-pill-on" : ""}`}
                    onClick={() => setDeckPage(1)}
                    aria-label="Page 2"
                  />
                </div>
              </div>
            </section>

            {activeBtn && (
              <section className="card editor-card">
                <div className="editor-head">
                  <div className="editor-preview-badge">
                    {renderDeckIcon(activeBtn.id, hexStr(activeBtn.color), 22)}
                  </div>
                  <div>
                    <h3>
                      Page {activeBtn.page + 1} · Button #{activeBtn.index + 1}
                    </h3>
                    <span className="muted">ID: {activeBtn.id}</span>
                  </div>
                </div>

                <div className="form-grid">
                  <label className="field">
                    <span>Button Label</span>
                    <input
                      className="input-lg"
                      value={activeBtn.label}
                      maxLength={15}
                      onChange={(e) => updateSelected({ label: e.target.value })}
                    />
                  </label>

                  <label className="field">
                    <span>Action ID (maps icon &amp; NDJSON)</span>
                    <input
                      className="input-lg"
                      value={activeBtn.id}
                      maxLength={15}
                      onChange={(e) => updateSelected({ id: e.target.value })}
                    />
                  </label>
                </div>

                <div className="field">
                  <span>Icon Preset</span>
                  <div className="icon-picker">
                    {ICON_PRESETS.map((p) => (
                      <button
                        key={p.id}
                        type="button"
                        title={p.label}
                        className={`icon-pick-btn ${
                          activeBtn.id === p.id ? "icon-pick-on" : ""
                        }`}
                        onClick={() => updateSelected({ id: p.id })}
                      >
                        {p.render(
                          activeBtn.id === p.id
                            ? hexStr(activeBtn.color)
                            : "var(--label)",
                          18
                        )}
                      </button>
                    ))}
                  </div>
                </div>

                <div className="field">
                  <span>Accent Color</span>
                  <div className="swatches">
                    {SWATCHES.map((c) => (
                      <button
                        key={c}
                        type="button"
                        className={`swatch ${
                          activeBtn.color === c ? "swatch-on" : ""
                        }`}
                        style={{ background: hexStr(c) }}
                        onClick={() => updateSelected({ color: c })}
                        aria-label={hexStr(c)}
                      />
                    ))}
                  </div>
                </div>

                <div className="form-grid">
                  <label className="field">
                    <span>PC Action Type</span>
                    <select
                      className="input-lg"
                      value={activeBtn.action_type}
                      onChange={(e) =>
                        updateSelected({
                          action_type: e.target.value as DeckButton["action_type"],
                        })
                      }
                    >
                      <option value="app">Launch App</option>
                      <option value="shell">Shell Command</option>
                      <option value="url">Open URL</option>
                      <option value="media">Media Key</option>
                      <option value="none">None (ID only)</option>
                    </select>
                  </label>

                  <label className="field">
                    <span>Target / Command</span>
                    <input
                      className="input-lg"
                      value={activeBtn.action_value}
                      placeholder={actionPlaceholder}
                      disabled={activeBtn.action_type === "none"}
                      onChange={(e) =>
                        updateSelected({ action_value: e.target.value })
                      }
                    />
                  </label>
                </div>

                <button className="btn-prim btn-lg" onClick={saveButton}>
                  <Save size={16} /> Apply &amp; Sync to TFT35
                </button>
              </section>
            )}
          </div>
        )}

        {tab === "tft" && (
          <div className="tft-layout">
            <div className="tft-grid">
              <section className="card">
                <h3>Display &amp; Rotary Knob</h3>

                <div className="field">
                  <div className="row-between">
                    <span>Backlight Brightness</span>
                    <strong className="mono-val">{cfg.tft.bright}%</strong>
                  </div>
                  <input
                    className="slider-lg"
                    type="range"
                    min={10}
                    max={100}
                    value={cfg.tft.bright}
                    onChange={(e) =>
                      updateTft({ bright: Number(e.target.value) })
                    }
                  />
                  <div className="seg-group">
                    {[25, 50, 80, 100].map((v) => (
                      <button
                        key={v}
                        type="button"
                        className={`seg-btn ${
                          cfg.tft.bright === v ? "seg-btn-on" : ""
                        }`}
                        onClick={() => updateTft({ bright: v })}
                      >
                        {v}%
                      </button>
                    ))}
                  </div>
                </div>

                <div className="field">
                  <span>Rotary Knob Default</span>
                  <Segmented
                    value={cfg.tft.knob}
                    onChange={(v) => updateTft({ knob: v })}
                    options={[
                      { value: 0, label: "Master Volume" },
                      { value: 1, label: "Backlight" },
                    ]}
                  />
                </div>

                <div className="field">
                  <span>UI Card Style</span>
                  <Segmented
                    value={cfg.tft.style}
                    onChange={(v) => updateTft({ style: v })}
                    options={[
                      { value: 0, label: "Rounded" },
                      { value: 1, label: "Flat" },
                      { value: 2, label: "Minimal" },
                    ]}
                  />
                </div>

                <div className="field">
                  <span>Auto-Dim Timeout</span>
                  <Segmented
                    value={cfg.tft.dim}
                    onChange={(v) => updateTft({ dim: v })}
                    options={[
                      { value: 0, label: "Off" },
                      { value: 1, label: "60s" },
                      { value: 2, label: "180s" },
                      { value: 3, label: "300s" },
                    ]}
                  />
                </div>

                <div className="field">
                  <span>Startup Page</span>
                  <Segmented
                    value={cfg.tft.start_mod ?? 0}
                    onChange={(v) => updateTft({ start_mod: v, start_page: 0 })}
                    options={[
                      { value: 0, label: "Deck" },
                      { value: 1, label: "Telem" },
                      { value: 2, label: "Audio" },
                      { value: 3, label: "Agents" },
                      { value: 4, label: "Storage" },
                      { value: 5, label: "Settings" },
                    ]}
                  />
                </div>

                {[0, 2, 4, 5].includes(cfg.tft.start_mod ?? 0) && (
                  <div className="field">
                    <span>Startup Subpage</span>
                    <Segmented
                      value={cfg.tft.start_page ?? 0}
                      onChange={(v) => updateTft({ start_page: v })}
                      options={
                        (cfg.tft.start_mod ?? 0) === 0
                          ? [
                              { value: 0, label: "Page 1 (Apps)" },
                              { value: 1, label: "Page 2 (Dev)" },
                            ]
                          : (cfg.tft.start_mod ?? 0) === 2
                            ? [
                                { value: 0, label: "Mixer" },
                                { value: 1, label: "Media Player" },
                              ]
                            : (cfg.tft.start_mod ?? 0) === 4
                              ? [
                                  { value: 0, label: "SD Card" },
                                  { value: 1, label: "USB Drive" },
                                ]
                              : [
                                  { value: 0, label: "Display & Buzzer" },
                                  { value: 1, label: "System & Flash" },
                                ]
                      }
                    />
                  </div>
                )}
              </section>

              <section className="card">
                <h3>Knob WS2812B Halo &amp; Buzzer</h3>

                <Toggle
                  checked={cfg.tft.led_en}
                  onChange={(v) => updateTft({ led_en: v })}
                  label="Knob RGB LED Halo"
                  hint="4× WS2812B ring around encoder"
                />

                <div className="field">
                  <span>LED Animation Mode</span>
                  <Segmented
                    value={cfg.tft.led_mode}
                    onChange={(v) => updateTft({ led_mode: v })}
                    options={[
                      { value: 0, label: "Cyan" },
                      { value: 1, label: "Chase" },
                      { value: 2, label: "Amber" },
                      { value: 3, label: "Rainbow" },
                    ]}
                  />
                </div>

                <div className="divider" />

                <Toggle
                  checked={cfg.tft.beep_m}
                  onChange={(v) => updateTft({ beep_m: v })}
                  label="Buzzer Master"
                  hint="Global mute/unmute for all chimes"
                />
                <Toggle
                  checked={cfg.tft.beep_t}
                  onChange={(v) => updateTft({ beep_t: v })}
                  label="Touch Click"
                />
                <Toggle
                  checked={cfg.tft.beep_e}
                  onChange={(v) => updateTft({ beep_e: v })}
                  label="Encoder Beep"
                />
                <Toggle
                  checked={cfg.tft.beep_a}
                  onChange={(v) => updateTft({ beep_a: v })}
                  label="Agent Alert Chime"
                />
              </section>
            </div>

            <div className="action-bar">
              <button
                className="btn-sec btn-lg"
                disabled={!status.connected}
                onClick={async () => {
                  await apiTriggerCalibrate();
                  notify("5-point touch calibration started on TFT35");
                }}
              >
                <Crosshair size={16} /> 5-Point Touch Calibrate
              </button>
              <button
                className="btn-sec btn-lg"
                onClick={async () => {
                  await apiApplyTft(cfg.tft, false);
                  notify("Applied live preview to TFT35");
                }}
              >
                <Sparkles size={16} /> Preview on TFT
              </button>
              <button
                className="btn-prim btn-lg"
                onClick={async () => {
                  await apiApplyTft(cfg.tft, true);
                  notify("Saved settings to W25Q64 Flash");
                }}
              >
                <Save size={16} /> Save to W25Q64 Flash
              </button>
            </div>
          </div>
        )}

        {tab === "agents" && (
          <div className="stack-col">
            <section className="card">
              <div className="section-head">
                <div>
                  <h3>Local AI Agents HTTP Bridge</h3>
                  <p className="muted">
                    Listening on <code>127.0.0.1:17350</code> for Claude,
                    Antigravity, Cursor, Codex &amp; Copilot
                  </p>
                </div>
                <div className="row-gap wrap">
                  <button
                    className="btn-sec"
                    onClick={() => {
                      apiSendTestAgent("claude", "Claude Code");
                      notify("Sent test Claude prompt");
                    }}
                  >
                    Test Claude
                  </button>
                  <button
                    className="btn-sec"
                    onClick={() => {
                      apiSendTestAgent("antigravity", "Antigravity");
                      notify("Sent test Antigravity prompt");
                    }}
                  >
                    Test Antigravity
                  </button>
                  <button
                    className="btn-sec"
                    onClick={() => {
                      apiSendTestAgent("cursor", "Cursor Agent");
                      notify("Sent test Cursor prompt");
                    }}
                  >
                    Test Cursor
                  </button>
                </div>
              </div>

              <div className="code-wrap">
                <pre className="code-box">{curlSnippet}</pre>
                <button
                  className="btn-sec"
                  onClick={() => copyText("curl", curlSnippet)}
                >
                  {copiedKey === "curl" ? (
                    <>
                      <Check size={14} color="#4ade80" /> Copied
                    </>
                  ) : (
                    <>
                      <Copy size={14} /> Copy curl
                    </>
                  )}
                </button>
              </div>
            </section>

            <section className="card">
              <h3>Connected Agents ({agents.length})</h3>
              {agents.length === 0 ? (
                <div className="empty-state">
                  No active agents yet. Trigger a hook or use a Test button above.
                </div>
              ) : (
                <div className="agent-list">
                  {agents.map((a) => (
                    <div key={a.id} className="agent-row">
                      <div>
                        <strong>{a.name}</strong>{" "}
                        <span className="muted">
                          ({a.kind} · {a.model})
                        </span>
                        <div className="muted">{a.msg}</div>
                      </div>
                      <span className="pill pill-ok">
                        {a.decision ? a.decision.toUpperCase() : a.state}
                      </span>
                    </div>
                  ))}
                </div>
              )}
            </section>
          </div>
        )}

        {tab === "os" && diag && (
          <div className="stack-col">
            <section className="card">
              <div className="section-head">
                <div>
                  <h3>
                    {diag.os} Environment ({diag.session_type})
                  </h3>
                  <p className="muted">
                    Automatic permission &amp; driver diagnostics
                  </p>
                </div>
              </div>

              <div className="field">
                <span>Appearance Theme</span>
                <Segmented
                  value={themeMode === "system" ? 0 : themeMode === "dark" ? 1 : 2}
                  onChange={(v) => setThemeMode(v === 0 ? "system" : v === 1 ? "dark" : "light")}
                  options={[
                    { value: 0, label: "Auto (System)" },
                    { value: 1, label: "Dark" },
                    { value: 2, label: "Light" },
                  ]}
                />
              </div>

              <Toggle
                checked={autostart}
                onChange={async (next) => {
                  await apiSetAutostart(next);
                  setAutostart(next);
                  notify(next ? "Autostart enabled" : "Autostart disabled");
                }}
                label="Launch on System Login (Tray)"
                hint="Starts minimized in the system tray"
              />
            </section>

            <section className="card">
              <h3>Permissions &amp; Capabilities</h3>
              <div className="diag-list">
                {diag.items.map((it) => (
                  <div key={it.key} className="diag-row">
                    <div className="diag-left">
                      {it.ok ? (
                        <CheckCircle2 size={20} color="#4ade80" />
                      ) : (
                        <AlertTriangle size={20} color="#f59e0b" />
                      )}
                      <div>
                        <strong>{it.label}</strong>
                        <div className="muted">{it.detail}</div>
                        {it.fix_hint && (
                          <div className="hint-row">
                            <span className="hint">{it.fix_hint}</span>
                            <button
                              className="btn-mini"
                              onClick={() => copyText(it.key, it.fix_hint)}
                            >
                              {copiedKey === it.key ? "Copied" : "Copy"}
                            </button>
                          </div>
                        )}
                      </div>
                    </div>
                    <span className={`pill ${it.ok ? "pill-ok" : "pill-warn"}`}>
                      {it.ok ? "READY" : "CHECK"}
                    </span>
                  </div>
                ))}
              </div>
            </section>
          </div>
        )}
      </main>

      {toast && <div className="toast">{toast}</div>}
    </div>
  );
}
