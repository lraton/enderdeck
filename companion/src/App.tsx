import React, { useEffect, useRef, useState } from "react";
import {
  AlertTriangle,
  Bot,
  Check,
  CheckCircle2,
  Copy,
  Crosshair,
  Download,
  ExternalLink,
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
  apiCheckForUpdates,
  apiDetectAgentHooks,
  apiGetAgents,
  apiGetAppVersion,
  apiGetAutostart,
  apiGetConfig,
  apiGetDiagnostics,
  apiGetStatus,
  apiInstallAgentHooks,
  apiInstallAndroidAdb,
  apiListInstalledApps,
  apiOpenExternalUrl,
  apiSaveMobilePages,
  apiSendTestAgent,
  apiTriggerCalibrate,
  apiSetAutoUpdate,
  apiSetAutostart,
  apiSetDeviceNotifications,
  apiSetSerial,
  apiSyncAllButtons,
  apiSyncMobileDeck,
  apiTestPcNotification,
  apiUninstallAgentHook,
  apiUpdateAndroidAppUsb,
  apiUpdateButton,
} from "./tauriBridge";
import {
  AgentRecord,
  CompanionConfig,
  ConnectionStatus,
  DeckButton,
  DetectedAgentHook,
  InstalledApp,
  MobilePage,
  OsDiagnostics,
  TftSettings,
  UpdateCheckResult,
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
  const [detectedHooks, setDetectedHooks] = useState<DetectedAgentHook[]>([]);
  const [hookBusy, setHookBusy] = useState(false);
  const [installedApps, setInstalledApps] = useState<InstalledApp[]>([]);
  const [appSearch, setAppSearch] = useState("");
  const [diag, setDiag] = useState<OsDiagnostics | null>(null);
  const [autostart, setAutostart] = useState(false);
  const [appVersion, setAppVersion] = useState(__APP_VERSION__);
  const [checkingUpdate, setCheckingUpdate] = useState(false);
  const [updateInfo, setUpdateInfo] = useState<UpdateCheckResult | null>(null);
  const [adbBusy, setAdbBusy] = useState(false);
  const [androidUpdateBusy, setAndroidUpdateBusy] = useState(false);
  const prevConnRef = useRef<{ serial: boolean; usb: boolean; initialized: boolean }>({
    serial: false,
    usb: false,
    initialized: false,
  });

  const [deckTarget, setDeckTarget] = useState<"tft" | "mobile">("tft");
  const targetAutoInitRef = useRef(false);
  const [deckPage, setDeckPage] = useState<0 | 1>(0);
  const [mobilePageIdx, setMobilePageIdx] = useState(0);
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

  const refreshHooks = async () => {
    const list = await apiDetectAgentHooks();
    setDetectedHooks(list);
  };

  useEffect(() => {
    apiGetConfig().then(setCfg);
    apiGetStatus().then(setStatus);
    apiGetDiagnostics().then(setDiag);
    apiGetAutostart().then(setAutostart);
    apiGetAppVersion().then(setAppVersion);
    apiListInstalledApps().then(setInstalledApps);
    refreshHooks();

    const id = setInterval(() => {
      apiGetStatus().then(setStatus);
      apiGetAgents().then(setAgents);
    }, 1500);
    return () => clearInterval(id);
  }, []);

  useEffect(() => {
    if (tab === "agents") {
      refreshHooks();
    }
  }, [tab]);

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

  useEffect(() => {
    if (!status) return;
    const prev = prevConnRef.current;
    if (!prev.initialized) {
      prevConnRef.current = {
        serial: status.connected,
        usb: status.usb_connected,
        initialized: true,
      };
      return;
    }
    const enabled = cfg?.device_notifications ?? true;
    if (enabled) {
      if (status.connected !== prev.serial) {
        notify(
          status.connected
            ? `TFT35 connected (${status.port ?? "serial"})`
            : "TFT35 disconnected"
        );
      } else if (status.usb_connected !== prev.usb) {
        notify(
          status.usb_connected
            ? "Android phone connected via USB"
            : "Android phone disconnected"
        );
      }
    }
    prevConnRef.current = {
      serial: status.connected,
      usb: status.usb_connected,
      initialized: true,
    };
  }, [status?.connected, status?.usb_connected, status?.port, cfg?.device_notifications]);

  useEffect(() => {
    if (!status || targetAutoInitRef.current) return;
    targetAutoInitRef.current = true;
    if (status.usb_connected && !status.connected) {
      setDeckTarget("mobile");
    }
  }, [status?.usb_connected, status?.connected]);

  useEffect(() => {
    if (!cfg?.auto_update) return;
    let cancelled = false;
    const run = async () => {
      const res = await apiCheckForUpdates(
        diag?.os,
        status?.fw_version,
        status?.usb_fw_version
      );
      if (!cancelled) {
        setUpdateInfo(res);
      }
    };
    const timer = setTimeout(run, 2500);
    const interval = setInterval(run, 6 * 60 * 60 * 1000);
    return () => {
      cancelled = true;
      clearTimeout(timer);
      clearInterval(interval);
    };
  }, [cfg?.auto_update, diag?.os, status?.fw_version, status?.usb_fw_version]);

  const runUpdateCheck = async (silent = false) => {
    setCheckingUpdate(true);
    try {
      const res = await apiCheckForUpdates(
        diag?.os,
        status?.fw_version,
        status?.usb_fw_version
      );
      setUpdateInfo(res);
      if (!silent) {
        if (res.status === "error") {
          notify(res.error || "Update check failed");
        } else if (res.status === "available" && res.firmwareStatus === "available") {
          notify(`Companion & Firmware v${res.latestVersion} available`);
        } else if (res.status === "available") {
          notify(`Companion update v${res.latestVersion} available`);
        } else if (res.firmwareStatus === "available") {
          notify(`Firmware update v${res.latestVersion} available`);
        } else {
          notify(`Up to date (v${res.currentVersion})`);
        }
      }
    } finally {
      setCheckingUpdate(false);
    }
  };

  if (!cfg || !status) {
    return <div className="loading">Loading EnderDeck Companion...</div>;
  }

  const mobilePages: MobilePage[] =
    cfg.mobile_pages && cfg.mobile_pages.length > 0
      ? cfg.mobile_pages
      : [
          {
            name: "Apps",
            cols: 4,
            rows: 2,
            buttons: cfg.buttons.filter((b) => b.page === 0),
          },
          {
            name: "Dev & Media",
            cols: 4,
            rows: 2,
            buttons: cfg.buttons.filter((b) => b.page === 1),
          },
        ];
  const safeMobilePageIdx = Math.min(mobilePageIdx, mobilePages.length - 1);
  const activeMobilePage = mobilePages[safeMobilePageIdx];

  const pageButtons =
    deckTarget === "tft"
      ? cfg.buttons.filter((b) => b.page === deckPage)
      : activeMobilePage.buttons;
  const activeBtn =
    pageButtons.find((b) => b.index === selectedIdx) || pageButtons[0];

  const setMobilePagesState = (nextPages: MobilePage[]) => {
    setCfg({ ...cfg, mobile_pages: nextPages });
  };

  const updateSelected = (patch: Partial<DeckButton>) => {
    if (!activeBtn) return;
    const updated = { ...activeBtn, ...patch };
    if (deckTarget === "tft") {
      setCfg({
        ...cfg,
        buttons: cfg.buttons.map((b) =>
          b.page === updated.page && b.index === updated.index ? updated : b
        ),
      });
    } else {
      const nextPages = mobilePages.map((pg, pIdx) =>
        pIdx === safeMobilePageIdx
          ? {
              ...pg,
              buttons: pg.buttons.map((b) =>
                b.index === updated.index ? updated : b
              ),
            }
          : pg
      );
      setMobilePagesState(nextPages);
    }
  };

  const resizeMobilePage = (pageIdx: number, nextCols: number, nextRows: number) => {
    const cols = Math.max(3, Math.min(6, nextCols));
    const rows = Math.max(2, Math.min(4, nextRows));
    const total = cols * rows;
    const curPage = mobilePages[pageIdx];
    const nextBtns: DeckButton[] = [];
    for (let i = 0; i < total; i++) {
      const existing = curPage.buttons.find((b) => b.index === i);
      if (existing) {
        nextBtns.push({ ...existing, page: pageIdx, index: i });
      } else {
        nextBtns.push({
          page: pageIdx,
          index: i,
          id: `custom_${pageIdx}_${i}`,
          label: `Tile ${i + 1}`,
          color: SWATCHES[i % SWATCHES.length],
          action_type: "none",
          action_value: "",
        });
      }
    }
    const nextPages = mobilePages.map((pg, idx) =>
      idx === pageIdx ? { ...pg, cols, rows, buttons: nextBtns } : pg
    );
    setMobilePagesState(nextPages);
    if (selectedIdx >= total) {
      setSelectedIdx(0);
    }
  };

  const addMobilePage = () => {
    if (mobilePages.length >= 12) {
      notify("Maximum 12 mobile pages");
      return;
    }
    const newIdx = mobilePages.length;
    const cols = activeMobilePage.cols;
    const rows = activeMobilePage.rows;
    const total = cols * rows;
    const buttons: DeckButton[] = Array.from({ length: total }, (_, i) => ({
      page: newIdx,
      index: i,
      id: `custom_${newIdx}_${i}`,
      label: `Tile ${i + 1}`,
      color: SWATCHES[i % SWATCHES.length],
      action_type: "none",
      action_value: "",
    }));
    const nextPages = [
      ...mobilePages,
      { name: `Page ${newIdx + 1}`, cols, rows, buttons },
    ];
    setMobilePagesState(nextPages);
    setMobilePageIdx(newIdx);
    setSelectedIdx(0);
  };

  const removeMobilePage = (pageIdx: number) => {
    if (mobilePages.length <= 1) return;
    const nextPages = mobilePages
      .filter((_, idx) => idx !== pageIdx)
      .map((pg, newIdx) => ({
        ...pg,
        buttons: pg.buttons.map((b) => ({ ...b, page: newIdx })),
      }));
    setMobilePagesState(nextPages);
    setMobilePageIdx(Math.max(0, Math.min(safeMobilePageIdx, nextPages.length - 1)));
    setSelectedIdx(0);
  };

  const copyTftToMobilePage = (pageIdx: number) => {
    const tftBtns = cfg.buttons.filter((b) => b.page === (pageIdx % 2));
    const curPage = mobilePages[pageIdx];
    const total = curPage.cols * curPage.rows;
    const nextBtns: DeckButton[] = Array.from({ length: total }, (_, i) => {
      const src = tftBtns.find((b) => b.index === i);
      if (src) {
        return { ...src, page: pageIdx, index: i };
      }
      const existing = curPage.buttons.find((b) => b.index === i);
      return (
        existing ?? {
          page: pageIdx,
          index: i,
          id: `custom_${pageIdx}_${i}`,
          label: `Tile ${i + 1}`,
          color: SWATCHES[i % SWATCHES.length],
          action_type: "none",
          action_value: "",
        }
      );
    });
    const nextPages = mobilePages.map((pg, idx) =>
      idx === pageIdx ? { ...pg, buttons: nextBtns } : pg
    );
    setMobilePagesState(nextPages);
    notify("Copied TFT35 layout to page");
  };

  const saveButton = async () => {
    if (!activeBtn) return;
    if (deckTarget === "tft") {
      await apiUpdateButton(activeBtn);
      notify(`Synced "${activeBtn.label}" to TFT35`);
    } else {
      await apiSaveMobilePages(mobilePages);
      notify(`Synced "${activeBtn.label}" & mobile pages to phone`);
    }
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
          <span
            className={`pill ${
              status.connected || status.usb_connected ? "pill-ok" : "pill-warn"
            }`}
          >
            <span className="pill-dot" />
            {status.connected && status.usb_connected
              ? `LIVE · ${status.port} + Android USB`
              : status.connected
              ? `LIVE · ${status.port} (v${status.fw_version ?? "?"})`
              : status.usb_connected
              ? `LIVE · Android USB (v${status.usb_fw_version ?? "?"})`
              : status.usb_state === "unauthorized"
              ? "ALLOW USB DEBUG ON PHONE"
              : status.usb_state === "tunnel_ready"
              ? "ANDROID USB READY · OPEN APP"
              : "SEARCHING TFT35 / USB"}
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
          {(updateInfo?.status === "available" ||
            updateInfo?.firmwareStatus === "available") && (
            <span className="tab-badge-dot" aria-label="Update available" />
          )}
        </button>
      </nav>

      <main className="content">
        {tab === "deck" && (
          <div className="deck-layout">
            <section className="card deck-stage">
              <div className="target-bar">
                <div className="seg-group">
                  <button
                    type="button"
                    className={`seg-btn ${deckTarget === "tft" ? "seg-btn-on" : ""}`}
                    onClick={() => {
                      setDeckTarget("tft");
                      setSelectedIdx(0);
                    }}
                  >
                    TFT35 (4×2 · 2 Pages)
                  </button>
                  <button
                    type="button"
                    className={`seg-btn ${deckTarget === "mobile" ? "seg-btn-on" : ""}`}
                    onClick={() => {
                      setDeckTarget("mobile");
                      setSelectedIdx(0);
                    }}
                  >
                    Mobile Phone (N Pages × N Tiles)
                  </button>
                </div>
              </div>

              <div className="section-head">
                <div>
                  <h3>
                    {deckTarget === "tft"
                      ? "TFT35 Rapid Keys"
                      : `Mobile Deck · ${activeMobilePage.name} (${activeMobilePage.cols}×${activeMobilePage.rows})`}
                  </h3>
                  <p className="muted">
                    Tap a tile to customize its icon, color, and PC action
                  </p>
                </div>
                <div className="row-gap">
                  {deckTarget === "tft" ? (
                    <>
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
                    </>
                  ) : (
                    <>
                      <button
                        className="btn-sec"
                        onClick={() => copyTftToMobilePage(safeMobilePageIdx)}
                      >
                        Copy from TFT35
                      </button>
                      <button
                        className="btn-sec"
                        onClick={async () => {
                          await apiSaveMobilePages(mobilePages);
                          await apiSyncMobileDeck();
                          notify(`Synced ${mobilePages.length} pages to phone`);
                        }}
                      >
                        <Send size={14} /> Sync Phone
                      </button>
                    </>
                  )}
                </div>
              </div>

              {deckTarget === "mobile" && (
                <div className="mobile-page-controls">
                  <div className="mobile-page-tabs">
                    {mobilePages.map((pg, idx) => (
                      <button
                        key={idx}
                        type="button"
                        className={`seg-btn ${
                          safeMobilePageIdx === idx ? "seg-btn-on" : ""
                        }`}
                        onClick={() => {
                          setMobilePageIdx(idx);
                          setSelectedIdx(0);
                        }}
                      >
                        {pg.name || `Page ${idx + 1}`}
                      </button>
                    ))}
                    <button
                      type="button"
                      className="btn-mini"
                      onClick={addMobilePage}
                    >
                      + Add Page
                    </button>
                    {mobilePages.length > 1 && (
                      <button
                        type="button"
                        className="btn-mini"
                        onClick={() => removeMobilePage(safeMobilePageIdx)}
                      >
                        - Remove
                      </button>
                    )}
                  </div>

                  <div className="mobile-grid-bar">
                    <label className="field-inline">
                      <span>Page Name</span>
                      <input
                        className="input-sm"
                        value={activeMobilePage.name}
                        maxLength={20}
                        onChange={(e) => {
                          const name = e.target.value;
                          setMobilePagesState(
                            mobilePages.map((pg, idx) =>
                              idx === safeMobilePageIdx ? { ...pg, name } : pg
                            )
                          );
                        }}
                      />
                    </label>
                    <label className="field-inline">
                      <span>Cols</span>
                      <select
                        className="input-sm"
                        value={activeMobilePage.cols}
                        onChange={(e) =>
                          resizeMobilePage(
                            safeMobilePageIdx,
                            Number(e.target.value),
                            activeMobilePage.rows
                          )
                        }
                      >
                        {[3, 4, 5, 6].map((c) => (
                          <option key={c} value={c}>
                            {c}
                          </option>
                        ))}
                      </select>
                    </label>
                    <label className="field-inline">
                      <span>Rows</span>
                      <select
                        className="input-sm"
                        value={activeMobilePage.rows}
                        onChange={(e) =>
                          resizeMobilePage(
                            safeMobilePageIdx,
                            activeMobilePage.cols,
                            Number(e.target.value)
                          )
                        }
                      >
                        {[2, 3, 4].map((r) => (
                          <option key={r} value={r}>
                            {r}
                          </option>
                        ))}
                      </select>
                    </label>
                  </div>
                </div>
              )}

              <div className="bezel-preview">
                <div
                  className="deck-grid"
                  style={
                    deckTarget === "mobile"
                      ? {
                          gridTemplateColumns: `repeat(${activeMobilePage.cols}, minmax(0, 1fr))`,
                        }
                      : undefined
                  }
                >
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

                {deckTarget === "tft" && (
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
                )}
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

                {activeBtn.action_type === "app" && (
                  <div className="field app-picker">
                    <div className="row-between">
                      <span>
                        Installed Applications ({installedApps.length})
                      </span>
                      <button
                        type="button"
                        className="btn-mini"
                        onClick={async () => {
                          const apps = await apiListInstalledApps();
                          setInstalledApps(apps);
                          notify(`Found ${apps.length} applications`);
                        }}
                      >
                        <RefreshCw size={12} /> Refresh
                      </button>
                    </div>
                    <input
                      className="input-lg"
                      value={appSearch}
                      placeholder="Filter installed apps..."
                      onChange={(e) => setAppSearch(e.target.value)}
                    />
                    <div className="app-picker-list">
                      {installedApps
                        .filter((a) => {
                          const q = appSearch.trim().toLowerCase();
                          if (!q) return true;
                          return (
                            a.name.toLowerCase().includes(q) ||
                            a.target.toLowerCase().includes(q)
                          );
                        })
                        .map((app) => {
                          const selected = activeBtn.action_value === app.target;
                          return (
                            <button
                              key={`${app.source}-${app.name}-${app.target}`}
                              type="button"
                              className={`app-picker-item ${
                                selected ? "app-picker-item-on" : ""
                              }`}
                              onClick={() =>
                                updateSelected({ action_value: app.target })
                              }
                            >
                              <span className="app-picker-name">{app.name}</span>
                              <span className="app-picker-source">
                                {app.source}
                              </span>
                            </button>
                          );
                        })}
                    </div>
                  </div>
                )}

                <button className="btn-prim btn-lg" onClick={saveButton}>
                  <Save size={16} />{" "}
                  {deckTarget === "tft"
                    ? "Apply & Sync to TFT35"
                    : "Apply & Sync to Phone"}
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
                  <h3>Auto-Setup Agent Hooks</h3>
                  <p className="muted">
                    Scan installed AI agents on this PC and install EnderDeck
                    status hooks automatically
                  </p>
                </div>
                <div className="row-gap wrap">
                  <button
                    type="button"
                    className="btn-sec"
                    disabled={hookBusy}
                    onClick={async () => {
                      await refreshHooks();
                      notify("Rescanned installed AI agents");
                    }}
                  >
                    <RefreshCw size={14} /> Rescan
                  </button>
                  <button
                    type="button"
                    className="btn-prim"
                    disabled={
                      hookBusy ||
                      !detectedHooks.some(
                        (h) => h.detected && h.supports_auto_install
                      )
                    }
                    onClick={async () => {
                      setHookBusy(true);
                      try {
                        const res = await apiInstallAgentHooks();
                        await refreshHooks();
                        if (res.errors.length > 0) {
                          notify(`Hook setup error: ${res.errors[0]}`);
                        } else if (res.installed.length > 0) {
                          notify(
                            `Installed hooks for ${res.installed.join(", ")}`
                          );
                        } else {
                          notify("No auto-installable agents detected");
                        }
                      } catch (err) {
                        notify(
                          err instanceof Error
                            ? err.message
                            : "Failed to install hooks"
                        );
                      } finally {
                        setHookBusy(false);
                      }
                    }}
                  >
                    <Sparkles size={14} /> Auto-Install Hooks
                  </button>
                </div>
              </div>

              <div className="agent-list">
                {detectedHooks.map((h) => (
                  <div key={h.kind} className="agent-row">
                    <div>
                      <div className="hook-title-row">
                        <strong>{h.name}</strong>
                        <span
                          className={`pill ${
                            h.detected ? "pill-ok" : "pill-muted"
                          }`}
                        >
                          {h.detected ? "Detected" : "Not found"}
                        </span>
                        {h.installed && (
                          <span className="pill pill-ok">Hook Active</span>
                        )}
                      </div>
                      <div className="muted">{h.detail}</div>
                      <div className="hook-meta">
                        <code>{h.config_path}</code>
                      </div>
                    </div>
                    <div className="row-gap">
                      {h.installed ? (
                        <button
                          type="button"
                          className="btn-sec"
                          disabled={hookBusy}
                          onClick={async () => {
                            setHookBusy(true);
                            try {
                              const msg = await apiUninstallAgentHook(h.kind);
                              await refreshHooks();
                              notify(msg);
                            } catch (err) {
                              notify(
                                err instanceof Error
                                  ? err.message
                                  : "Failed to remove hook"
                              );
                            } finally {
                              setHookBusy(false);
                            }
                          }}
                        >
                          Remove
                        </button>
                      ) : h.supports_auto_install ? (
                        <button
                          type="button"
                          className="btn-sec"
                          disabled={hookBusy}
                          onClick={async () => {
                            setHookBusy(true);
                            try {
                              const res = await apiInstallAgentHooks([h.kind]);
                              await refreshHooks();
                              if (res.errors.length > 0) {
                                notify(res.errors[0]);
                              } else {
                                notify(`Installed ${h.name} hooks`);
                              }
                            } catch (err) {
                              notify(
                                err instanceof Error
                                  ? err.message
                                  : "Failed to install hook"
                              );
                            } finally {
                              setHookBusy(false);
                            }
                          }}
                        >
                          Install
                        </button>
                      ) : (
                        <span className="pill pill-muted">Manual</span>
                      )}
                    </div>
                  </div>
                ))}
              </div>
            </section>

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
              <Toggle
                checked={cfg.device_notifications ?? true}
                onChange={async (next) => {
                  setCfg({ ...cfg, device_notifications: next });
                  await apiSetDeviceNotifications(next);
                  notify(
                    next
                      ? "Device connect/disconnect notifications enabled"
                      : "Device connect/disconnect notifications disabled"
                  );
                }}
                label="Device Connect / Disconnect Notifications"
                hint="Show OS notifications on this PC when TFT35 or Android phone connects or disconnects"
              />
              <div className="row-gap">
                <button
                  type="button"
                  className="btn-sec"
                  onClick={async () => {
                    await apiTestPcNotification();
                    notify("Sent test PC OS notification");
                  }}
                >
                  Test PC Notification
                </button>
              </div>
            </section>

            <section className="card">
              <div className="section-head">
                <div>
                  <h3>Android USB Mobile Deck (Cable Mode)</h3>
                  <p className="muted">
                    {status.usb_state === "connected"
                      ? `Connected over USB cable (v${status.usb_fw_version ?? "?"}) · Device ${status.usb_device ?? "Android"}`
                      : status.usb_state === "tunnel_ready"
                      ? `USB tunnel active for ${status.usb_device ?? "Android"} — open EnderDeck on your phone`
                      : status.usb_state === "unauthorized"
                      ? `Phone detected (${status.usb_device ?? "Android"}) — tap "Allow USB debugging" on your phone screen`
                      : status.adb_available
                      ? "ADB ready — plug Android phone via USB cable with USB Debugging enabled"
                      : "ADB (Android Platform-Tools) is not installed on this PC yet"}
                  </p>
                </div>
                <span
                  className={`pill ${
                    status.usb_state === "connected" || status.usb_state === "tunnel_ready"
                      ? "pill-ok"
                      : "pill-warn"
                  }`}
                >
                  {status.usb_state === "connected"
                    ? "CONNECTED"
                    : status.usb_state === "tunnel_ready"
                    ? "PHONE READY"
                    : status.usb_state === "unauthorized"
                    ? "ALLOW ON PHONE"
                    : status.adb_available
                    ? "WAITING CABLE"
                    : "ADB MISSING"}
                </span>
              </div>

              <div className="row-gap wrap">
                {!status.adb_available && (
                  <button
                    type="button"
                    className="btn-prim"
                    disabled={adbBusy}
                    onClick={async () => {
                      setAdbBusy(true);
                      try {
                        const adbPath = await apiInstallAndroidAdb();
                        const [st, dg] = await Promise.all([
                          apiGetStatus(),
                          apiGetDiagnostics(),
                        ]);
                        setStatus(st);
                        setDiag(dg);
                        notify(`Android ADB installed at ${adbPath}`);
                      } catch (err) {
                        notify(
                          err instanceof Error
                            ? err.message
                            : "Failed to install Android ADB"
                        );
                      } finally {
                        setAdbBusy(false);
                      }
                    }}
                  >
                    <Download size={14} />
                    {adbBusy ? "Installing ADB..." : "Install Android ADB Tools (1-Click)"}
                  </button>
                )}
                <button
                  type="button"
                  className="btn-sec"
                  onClick={async () => {
                    const [st, dg] = await Promise.all([
                      apiGetStatus(),
                      apiGetDiagnostics(),
                    ]);
                    setStatus(st);
                    setDiag(dg);
                    notify("Refreshed Android USB status");
                  }}
                >
                  <RefreshCw size={14} /> Refresh USB Status
                </button>
              </div>
            </section>

            <section className="card">
              <div className="section-head">
                <div>
                  <h3>App &amp; Firmware Updates</h3>
                  <p className="muted">
                    Companion <code>v{appVersion}</code> · TFT35 Firmware{" "}
                    {status.connected && status.fw_version ? (
                      <code>v{status.fw_version.replace(/^[vV]/, "")}</code>
                    ) : (
                      "Not connected"
                    )}
                    {" · "}Android App{" "}
                    {status.usb_connected && status.usb_fw_version ? (
                      <code>v{status.usb_fw_version.replace(/^[vV]/, "")}</code>
                    ) : (
                      "Not connected"
                    )}
                    {updateInfo && (
                      <>
                        {" "}
                        · Last checked{" "}
                        {new Date(updateInfo.checkedAt).toLocaleTimeString()}
                      </>
                    )}
                  </p>
                </div>
                <button
                  type="button"
                  className="btn-sec"
                  disabled={checkingUpdate}
                  onClick={() => runUpdateCheck(false)}
                >
                  <RefreshCw
                    size={14}
                    className={checkingUpdate ? "spin" : undefined}
                  />
                  {checkingUpdate ? "Checking..." : "Check for Updates"}
                </button>
              </div>

              <Toggle
                checked={cfg.auto_update ?? true}
                onChange={async (next) => {
                  setCfg({ ...cfg, auto_update: next });
                  await apiSetAutoUpdate(next);
                  notify(
                    next
                      ? "Automatic update checks enabled"
                      : "Automatic update checks disabled"
                  );
                }}
                label="Automatic Updates"
                hint="Automatically check Companion & TFT35 firmware releases on launch and every 6 hours"
              />

              {updateInfo && updateInfo.status === "available" && (
                <div className="update-banner update-available">
                  <div className="diag-left">
                    <Download size={20} color="#4ade80" />
                    <div>
                      <strong>
                        Update available: v{updateInfo.latestVersion}
                      </strong>
                      <div className="muted">
                        {updateInfo.releaseNotes
                          ? updateInfo.releaseNotes.split("\n")[0].slice(0, 140)
                          : "A newer EnderDeck Companion release is ready to download."}
                      </div>
                    </div>
                  </div>
                  <div className="update-actions">
                    <button
                      type="button"
                      className="btn-prim"
                      onClick={() =>
                        apiOpenExternalUrl(
                          updateInfo.downloadUrl ?? updateInfo.releaseUrl
                        )
                      }
                    >
                      <Download size={14} /> Download Update
                    </button>
                    <button
                      type="button"
                      className="btn-sec"
                      onClick={() => apiOpenExternalUrl(updateInfo.releaseUrl)}
                    >
                      <ExternalLink size={14} /> Release Notes
                    </button>
                  </div>
                </div>
              )}

              {updateInfo && updateInfo.status === "up-to-date" && (
                <div className="update-banner update-ok">
                  <div className="diag-left">
                    <CheckCircle2 size={18} color="#4ade80" />
                    <span>
                      EnderDeck Companion v{updateInfo.currentVersion} is up to
                      date.
                    </span>
                  </div>
                </div>
              )}

              {updateInfo && updateInfo.status === "error" && (
                <div className="update-banner update-err">
                  <div className="diag-left">
                    <AlertTriangle size={18} color="#f59e0b" />
                    <div>
                      <strong>Update check failed</strong>
                      <div className="muted">{updateInfo.error}</div>
                    </div>
                  </div>
                  <button
                    type="button"
                    className="btn-sec"
                    onClick={() => apiOpenExternalUrl(updateInfo.releaseUrl)}
                  >
                    <ExternalLink size={14} /> Open Releases
                  </button>
                </div>
              )}

              {updateInfo &&
                updateInfo.status !== "error" &&
                updateInfo.firmwareStatus === "available" && (
                  <div className="update-banner update-available">
                    <div className="diag-left">
                      <Download size={20} color="#4ade80" />
                      <div>
                        <strong>
                          TFT35 Firmware update available: v
                          {updateInfo.firmwareCurrentVersion} → v
                          {updateInfo.latestVersion}
                        </strong>
                        <div className="muted">
                          Copy <code>{updateInfo.firmwareFileName}</code> to a
                          FAT32 SD card and reset the TFT35.
                        </div>
                      </div>
                    </div>
                    <button
                      type="button"
                      className="btn-prim"
                      onClick={() =>
                        apiOpenExternalUrl(
                          updateInfo.firmwareDownloadUrl ??
                            updateInfo.releaseUrl
                        )
                      }
                    >
                      <Download size={14} /> Download Firmware (.bin)
                    </button>
                  </div>
                )}

              {updateInfo &&
                updateInfo.status !== "error" &&
                updateInfo.firmwareStatus === "up-to-date" && (
                  <div className="update-banner update-ok">
                    <div className="diag-left">
                      <CheckCircle2 size={18} color="#4ade80" />
                      <span>
                        TFT35 Firmware v{updateInfo.firmwareCurrentVersion} is up
                        to date.
                      </span>
                    </div>
                  </div>
                )}

              {updateInfo &&
                updateInfo.status !== "error" &&
                updateInfo.firmwareStatus === "disconnected" && (
                  <div className="update-banner update-ok">
                    <div className="diag-left">
                      <AlertTriangle size={18} color="#f59e0b" />
                      <span>
                        TFT35 not connected — connect via USB-TTL to check
                        installed firmware.
                      </span>
                    </div>
                    {updateInfo.firmwareDownloadUrl && (
                      <button
                        type="button"
                        className="btn-sec"
                        onClick={() =>
                          apiOpenExternalUrl(
                            updateInfo.firmwareDownloadUrl ??
                              updateInfo.releaseUrl
                          )
                        }
                      >
                        <Download size={14} /> Download Latest .bin
                      </button>
                    )}
                  </div>
                )}

              {updateInfo &&
                updateInfo.status !== "error" &&
                updateInfo.androidDownloadUrl && (
                  <div
                    className={`update-banner ${
                      updateInfo.androidStatus === "available"
                        ? "update-available"
                        : "update-ok"
                    }`}
                  >
                    <div className="diag-left">
                      {updateInfo.androidStatus === "available" ? (
                        <Download size={20} color="#4ade80" />
                      ) : (
                        <CheckCircle2 size={18} color="#4ade80" />
                      )}
                      <div>
                        <strong>
                          {updateInfo.androidStatus === "available"
                            ? `Android App update available: v${updateInfo.androidCurrentVersion} → v${updateInfo.latestVersion}`
                            : updateInfo.androidStatus === "up-to-date"
                            ? `Android App v${updateInfo.androidCurrentVersion} is up to date (or push latest rolling APK)`
                            : "Android Mobile App (USB Auto-Update)"}
                        </strong>
                        <div className="muted">
                          {status.adb_available && status.usb_device
                            ? `Ready to install over USB (${status.usb_device}) via adb install -r`
                            : "Connect phone via USB with ADB enabled for 1-click in-place update"}
                        </div>
                      </div>
                    </div>
                    <div className="update-actions">
                      {status.adb_available && status.usb_device && (
                        <button
                          type="button"
                          className="btn-prim"
                          disabled={androidUpdateBusy}
                          onClick={async () => {
                            if (!updateInfo.androidDownloadUrl) return;
                            setAndroidUpdateBusy(true);
                            try {
                              const msg = await apiUpdateAndroidAppUsb(
                                updateInfo.androidDownloadUrl
                              );
                              notify(msg);
                            } catch (err) {
                              notify(
                                err instanceof Error
                                  ? err.message
                                  : "Android USB update failed"
                              );
                            } finally {
                              setAndroidUpdateBusy(false);
                            }
                          }}
                        >
                          <Download size={14} />
                          {androidUpdateBusy
                            ? "Updating Phone..."
                            : updateInfo.androidStatus === "available"
                            ? "Update Phone over USB (ADB)"
                            : "Push Latest APK via USB"}
                        </button>
                      )}
                      <button
                        type="button"
                        className="btn-sec"
                        onClick={() =>
                          apiOpenExternalUrl(
                            updateInfo.androidDownloadUrl ??
                              updateInfo.releaseUrl
                          )
                        }
                      >
                        <Download size={14} /> Download APK
                      </button>
                    </div>
                  </div>
                )}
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
