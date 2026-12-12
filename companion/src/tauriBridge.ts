import { invoke } from "@tauri-apps/api/core";
import { getVersion } from "@tauri-apps/api/app";
import { enable, disable, isEnabled } from "@tauri-apps/plugin-autostart";
import {
  AgentRecord,
  CompanionConfig,
  ConnectionStatus,
  DeckButton,
  DetectedAgentHook,
  HookActionSummary,
  InstalledApp,
  MobilePage,
  OsDiagnostics,
  TftSettings,
  UpdateCheckResult,
} from "./types";

const isTauri = () =>
  typeof window !== "undefined" && "__TAURI_INTERNALS__" in window;

const DEFAULT_CFG: CompanionConfig = {
  preferred_port: null,
  baud_rate: 115200,
  autostart: false,
  auto_update: true,
  device_notifications: true,
  tft: {
    bright: 80,
    led_en: true,
    led_mode: 0,
    beep_m: true,
    beep_t: true,
    beep_e: true,
    beep_a: true,
    style: 0,
    dim: 0,
    knob: 0,
    baud: 0,
    start_mod: 0,
    start_page: 0,
  },
  buttons: [
    { page: 0, index: 0, id: "browser", label: "Browser", color: 0x38bdf8, action_type: "url", action_value: "https://google.com" },
    { page: 0, index: 1, id: "terminal", label: "Terminal", color: 0x3fd975, action_type: "app", action_value: "terminal" },
    { page: 0, index: 2, id: "files", label: "Files", color: 0xf59e0b, action_type: "app", action_value: "files" },
    { page: 0, index: 3, id: "editor", label: "Editor", color: 0xa78bfa, action_type: "app", action_value: "code" },
    { page: 0, index: 4, id: "mail", label: "Mail", color: 0x38bdf8, action_type: "url", action_value: "mailto:" },
    { page: 0, index: 5, id: "music", label: "Music", color: 0xef4444, action_type: "media", action_value: "play" },
    { page: 0, index: 6, id: "calc", label: "Calc", color: 0xf59e0b, action_type: "app", action_value: "calc" },
    { page: 0, index: 7, id: "settings", label: "Settings", color: 0x94a3b8, action_type: "none", action_value: "" },
    { page: 1, index: 0, id: "git_sync", label: "Git Sync", color: 0xf59e0b, action_type: "shell", action_value: "git status" },
    { page: 1, index: 1, id: "docker", label: "Docker", color: 0x38bdf8, action_type: "shell", action_value: "docker ps" },
    { page: 1, index: 2, id: "build", label: "Build", color: 0x3fd975, action_type: "none", action_value: "" },
    { page: 1, index: 3, id: "tests", label: "Run Tests", color: 0xa78bfa, action_type: "none", action_value: "" },
    { page: 1, index: 4, id: "obs_rec", label: "OBS Rec", color: 0xef4444, action_type: "none", action_value: "" },
    { page: 1, index: 5, id: "mic_mute", label: "Mic Mute", color: 0xef4444, action_type: "media", action_value: "mic_mute" },
    { page: 1, index: 6, id: "screenshot", label: "Snip", color: 0xf59e0b, action_type: "none", action_value: "" },
    { page: 1, index: 7, id: "lock_pc", label: "Lock PC", color: 0x64748b, action_type: "none", action_value: "" },
  ],
  mobile_pages: [
    {
      name: "Apps",
      cols: 4,
      rows: 2,
      buttons: [
        { page: 0, index: 0, id: "browser", label: "Browser", color: 0x38bdf8, action_type: "url", action_value: "https://google.com" },
        { page: 0, index: 1, id: "terminal", label: "Terminal", color: 0x3fd975, action_type: "app", action_value: "terminal" },
        { page: 0, index: 2, id: "files", label: "Files", color: 0xf59e0b, action_type: "app", action_value: "files" },
        { page: 0, index: 3, id: "editor", label: "Editor", color: 0xa78bfa, action_type: "app", action_value: "code" },
        { page: 0, index: 4, id: "mail", label: "Mail", color: 0x38bdf8, action_type: "url", action_value: "mailto:" },
        { page: 0, index: 5, id: "music", label: "Music", color: 0xef4444, action_type: "media", action_value: "play" },
        { page: 0, index: 6, id: "calc", label: "Calc", color: 0xf59e0b, action_type: "app", action_value: "calc" },
        { page: 0, index: 7, id: "settings", label: "Settings", color: 0x94a3b8, action_type: "none", action_value: "" },
      ],
    },
    {
      name: "Dev & Media",
      cols: 4,
      rows: 2,
      buttons: [
        { page: 1, index: 0, id: "git_sync", label: "Git Sync", color: 0xf59e0b, action_type: "shell", action_value: "git status" },
        { page: 1, index: 1, id: "docker", label: "Docker", color: 0x38bdf8, action_type: "shell", action_value: "docker ps" },
        { page: 1, index: 2, id: "build", label: "Build", color: 0x3fd975, action_type: "none", action_value: "" },
        { page: 1, index: 3, id: "tests", label: "Run Tests", color: 0xa78bfa, action_type: "none", action_value: "" },
        { page: 1, index: 4, id: "obs_rec", label: "OBS Rec", color: 0xef4444, action_type: "none", action_value: "" },
        { page: 1, index: 5, id: "mic_mute", label: "Mic Mute", color: 0xef4444, action_type: "media", action_value: "mic_mute" },
        { page: 1, index: 6, id: "screenshot", label: "Snip", color: 0xf59e0b, action_type: "none", action_value: "" },
        { page: 1, index: 7, id: "lock_pc", label: "Lock PC", color: 0x64748b, action_type: "none", action_value: "" },
      ],
    },
  ],
};

export async function apiGetConfig(): Promise<CompanionConfig> {
  if (!isTauri()) return DEFAULT_CFG;
  return invoke("get_config");
}

export async function apiGetStatus(): Promise<ConnectionStatus> {
  if (!isTauri()) {
    return {
      connected: false,
      port: null,
      fw_version: null,
      available_ports: ["COM3", "COM5"],
      usb_connected: false,
      usb_device: null,
      usb_fw_version: null,
      adb_available: false,
      usb_state: "no_adb",
    };
  }
  return invoke("get_status");
}

export async function apiGetAgents(): Promise<AgentRecord[]> {
  if (!isTauri()) return [];
  return invoke("get_agents");
}

export async function apiGetDiagnostics(): Promise<OsDiagnostics> {
  if (!isTauri()) {
    return {
      os: "Browser Preview",
      session_type: "Web",
      items: [
        {
          key: "preview",
          label: "Tauri Runtime",
          ok: true,
          detail: "Running in UI preview mode (start with cargo tauri dev for serial)",
          fix_hint: "",
        },
      ],
    };
  }
  return invoke("get_diagnostics");
}

export async function apiSetSerial(port: string | null, baud: number): Promise<void> {
  if (!isTauri()) return;
  return invoke("set_serial_port", { port, baud });
}

export async function apiUpdateButton(btn: DeckButton): Promise<void> {
  if (!isTauri()) return;
  return invoke("update_deck_button", { btn });
}

export async function apiSyncAllButtons(): Promise<void> {
  if (!isTauri()) return;
  return invoke("sync_all_buttons");
}

export async function apiSaveMobilePages(pages: MobilePage[]): Promise<void> {
  if (!isTauri()) return;
  return invoke("save_mobile_pages", { pages });
}

export async function apiSyncMobileDeck(): Promise<void> {
  if (!isTauri()) return;
  return invoke("sync_mobile_deck");
}

export async function apiApplyTft(tft: TftSettings, saveFlash: boolean): Promise<void> {
  if (!isTauri()) return;
  return invoke("apply_tft_settings", { tft, saveFlash });
}

export async function apiTriggerCalibrate(): Promise<void> {
  if (!isTauri()) return;
  return invoke("trigger_touch_calibrate");
}

export async function apiSendTestAgent(kind: string, name: string): Promise<void> {
  if (!isTauri()) return;
  return invoke("send_test_agent", { kind, name });
}

export async function apiDetectAgentHooks(): Promise<DetectedAgentHook[]> {
  if (!isTauri()) {
    return [
      {
        kind: "antigravity",
        name: "Antigravity",
        detected: true,
        installed: false,
        supports_auto_install: true,
        config_path: "~/.gemini/config/hooks.json",
        detail: "Detected Antigravity (~/.gemini)",
      },
      {
        kind: "claude",
        name: "Claude Code",
        detected: false,
        installed: false,
        supports_auto_install: true,
        config_path: "~/.claude/settings.json",
        detail: "Not detected on this PC",
      },
    ];
  }
  return invoke("detect_agent_hooks");
}

export async function apiInstallAgentHooks(kinds?: string[]): Promise<HookActionSummary> {
  if (!isTauri()) {
    return {
      installed: kinds ?? ["Antigravity"],
      skipped: [],
      errors: [],
      script_path: "enderdeck-agent-hook.ps1",
    };
  }
  return invoke("install_agent_hooks", { kinds: kinds ?? null });
}

export async function apiUninstallAgentHook(kind: string): Promise<string> {
  if (!isTauri()) return `Removed ${kind} hook (preview)`;
  return invoke("uninstall_agent_hook", { kind });
}

export async function apiListInstalledApps(): Promise<InstalledApp[]> {
  if (!isTauri()) {
    return [
      { name: "Terminal", target: "terminal", source: "Preset" },
      { name: "File Explorer", target: "files", source: "Preset" },
      { name: "Calculator", target: "calc", source: "Preset" },
      { name: "Visual Studio Code", target: "code", source: "Preset" },
    ];
  }
  return invoke("list_installed_apps");
}

export async function apiInstallAndroidAdb(): Promise<string> {
  if (!isTauri()) return "ADB installed (preview)";
  return invoke("install_android_adb");
}

export async function apiGetAutostart(): Promise<boolean> {
  if (!isTauri()) return false;
  try {
    return await isEnabled();
  } catch {
    return false;
  }
}

export async function apiSetAutostart(on: boolean): Promise<void> {
  if (!isTauri()) return;
  if (on) await enable();
  else await disable();
}

const FALLBACK_APP_VERSION = __APP_VERSION__;
const GITHUB_REPO = "lraton/enderdeck";
const RELEASES_PAGE_URL = `https://github.com/${GITHUB_REPO}/releases`;
const SEMVER_TAG_RE = /^v?(\d+\.\d+(?:\.\d+)?(?:-[0-9A-Za-z.-]+)?)$/i;

interface GitHubAsset {
  name?: string;
  browser_download_url?: string;
}

interface GitHubRelease {
  tag_name?: string;
  html_url?: string;
  body?: string;
  published_at?: string;
  draft?: boolean;
  assets?: GitHubAsset[];
}

export async function apiGetAppVersion(): Promise<string> {
  if (!isTauri()) return FALLBACK_APP_VERSION;
  try {
    return await getVersion();
  } catch {
    return FALLBACK_APP_VERSION;
  }
}

export async function apiSetAutoUpdate(enabled: boolean): Promise<void> {
  if (!isTauri()) return;
  return invoke("set_auto_update", { enabled });
}

export async function apiSetDeviceNotifications(enabled: boolean): Promise<void> {
  if (!isTauri()) return;
  return invoke("set_device_notifications", { enabled });
}

export async function apiTestPcNotification(): Promise<void> {
  if (!isTauri()) return;
  return invoke("test_pc_notification");
}

export async function apiUpdateAndroidAppUsb(apkUrl: string): Promise<string> {
  if (!isTauri()) return "Preview mode";
  return invoke("update_android_app_usb", { apkUrl });
}

export async function apiOpenExternalUrl(url: string): Promise<void> {
  if (!isTauri()) {
    window.open(url, "_blank", "noopener,noreferrer");
    return;
  }
  return invoke("open_external_url", { url });
}

function compareSemver(a: string, b: string): number {
  const parse = (v: string) => {
    const trimmed = v.trim().replace(/^[vV]/, "");
    const dashIdx = trimmed.indexOf("-");
    const coreStr = dashIdx === -1 ? trimmed : trimmed.slice(0, dashIdx);
    const preStr = dashIdx === -1 ? "" : trimmed.slice(dashIdx + 1);
    const core = coreStr.split(".").map((n) => parseInt(n, 10) || 0);
    const pre = preStr ? preStr.split(".").filter(Boolean) : [];
    return { core, pre };
  };
  const pa = parse(a);
  const pb = parse(b);
  const len = Math.max(pa.core.length, pb.core.length, 3);
  for (let i = 0; i < len; i++) {
    const da = pa.core[i] ?? 0;
    const db = pb.core[i] ?? 0;
    if (da > db) return 1;
    if (da < db) return -1;
  }
  if (pa.pre.length === 0 && pb.pre.length === 0) return 0;
  if (pa.pre.length === 0) return 1;
  if (pb.pre.length === 0) return -1;
  const preLen = Math.max(pa.pre.length, pb.pre.length);
  for (let i = 0; i < preLen; i++) {
    const ia = pa.pre[i];
    const ib = pb.pre[i];
    if (ia === undefined) return -1;
    if (ib === undefined) return 1;
    const na = /^\d+$/.test(ia) ? parseInt(ia, 10) : null;
    const nb = /^\d+$/.test(ib) ? parseInt(ib, 10) : null;
    if (na !== null && nb !== null) {
      if (na > nb) return 1;
      if (na < nb) return -1;
    } else if (na !== null) {
      return -1;
    } else if (nb !== null) {
      return 1;
    } else {
      const cmp = ia.localeCompare(ib);
      if (cmp !== 0) return cmp > 0 ? 1 : -1;
    }
  }
  return 0;
}

function extractVersionFromAssets(assets: GitHubAsset[] | undefined): string | null {
  if (!assets || assets.length === 0) return null;
  let best: string | null = null;
  for (const a of assets) {
    const name = a.name ?? "";
    const m = name.match(/_(\d+\.\d+\.\d+(?:-[0-9A-Za-z.-]+)?)_/);
    if (!m) continue;
    const ver = m[1];
    if (!best || compareSemver(ver, best) > 0) {
      best = ver;
    }
  }
  return best;
}

function pickAssetUrl(
  assets: GitHubAsset[] | undefined,
  osName?: string,
  preferredVersion?: string
): string | null {
  if (!assets || assets.length === 0) return null;
  const verFiltered = preferredVersion
    ? assets.filter((a) => (a.name ?? "").includes(`_${preferredVersion}_`))
    : [];
  const pool = verFiltered.length > 0 ? verFiltered : assets;
  const os = (osName ?? "").toLowerCase();
  const findExt = (ext: string) =>
    pool.find((a) => a.name?.toLowerCase().endsWith(ext))?.browser_download_url ?? null;

  if (os.includes("win")) {
    return findExt(".exe") ?? findExt(".msi");
  }
  if (os.includes("mac") || os.includes("darwin")) {
    const universalDmg = pool.find((a) => {
      const n = a.name?.toLowerCase() ?? "";
      return n.endsWith(".dmg") && n.includes("universal");
    })?.browser_download_url;
    return universalDmg ?? findExt(".dmg");
  }
  if (os.includes("linux")) {
    return findExt(".appimage") ?? findExt(".deb");
  }
  return findExt(".exe") ?? findExt(".dmg") ?? findExt(".appimage") ?? findExt(".deb");
}

function pickFirmwareAsset(
  assets: GitHubAsset[] | undefined
): { url: string; name: string } | null {
  if (!assets || assets.length === 0) return null;
  const preferred = assets.find((a) => {
    const n = a.name?.toLowerCase() ?? "";
    return n.endsWith(".bin") && (n.includes("enderdeck") || n.includes("tft35"));
  });
  const fallback = assets.find((a) => a.name?.toLowerCase().endsWith(".bin"));
  const chosen = preferred ?? fallback;
  if (chosen?.browser_download_url && chosen.name) {
    return { url: chosen.browser_download_url, name: chosen.name };
  }
  return null;
}

function pickAndroidApkAsset(
  assets: GitHubAsset[] | undefined
): string | null {
  if (!assets || assets.length === 0) return null;
  const preferred = assets.find((a) => {
    const n = a.name?.toLowerCase() ?? "";
    return n.endsWith(".apk") && n.includes("enderdeck");
  });
  const fallback = assets.find((a) => a.name?.toLowerCase().endsWith(".apk"));
  return (preferred ?? fallback)?.browser_download_url ?? null;
}

export async function apiCheckForUpdates(
  osName?: string,
  fwVersion?: string | null,
  androidVersion?: string | null
): Promise<UpdateCheckResult> {
  const currentVersion = await apiGetAppVersion();
  const firmwareCurrentVersion = fwVersion?.trim().replace(/^[vV]/, "") || null;
  const androidCurrentVersion = androidVersion?.trim().replace(/^[vV]/, "") || null;
  const checkedAt = new Date().toISOString();
  const headers = { Accept: "application/vnd.github+json" };

  try {
    const listRes = await fetch(
      `https://api.github.com/repos/${GITHUB_REPO}/releases?per_page=20`,
      { headers, cache: "no-store" }
    );
    if (!listRes.ok) {
      throw new Error(`GitHub API returned HTTP ${listRes.status}`);
    }
    const releases = (await listRes.json()) as GitHubRelease[];
    interface ReleaseCandidate {
      release: GitHubRelease;
      version: string;
      isRolling: boolean;
    }
    const candidates: ReleaseCandidate[] = [];
    for (const r of releases) {
      if (r.draft) continue;
      const tag = (r.tag_name ?? "").trim();
      if (SEMVER_TAG_RE.test(tag)) {
        candidates.push({
          release: r,
          version: tag.replace(/^[vV]/, ""),
          isRolling: false,
        });
      } else if (tag === "latest") {
        const assetVer = extractVersionFromAssets(r.assets);
        if (assetVer) {
          candidates.push({
            release: r,
            version: assetVer,
            isRolling: true,
          });
        }
      }
    }

    const chosen = candidates.reduce<ReleaseCandidate | null>((best, cur) => {
      if (!best) return cur;
      const cmp = compareSemver(cur.version, best.version);
      if (cmp > 0) return cur;
      if (cmp === 0 && best.isRolling && !cur.isRolling) return cur;
      return best;
    }, null);

    if (!chosen) {
      const rolling = releases.find((r) => !r.draft && r.tag_name === "latest") ?? null;
      const fwAsset = pickFirmwareAsset(rolling?.assets);
      const apkUrl = pickAndroidApkAsset(rolling?.assets);
      return {
        status: "up-to-date",
        currentVersion,
        latestVersion: currentVersion,
        releaseUrl: rolling?.html_url || RELEASES_PAGE_URL,
        downloadUrl: null,
        releaseNotes: null,
        publishedAt: rolling?.published_at ?? null,
        checkedAt,
        firmwareStatus: firmwareCurrentVersion ? "up-to-date" : "disconnected",
        firmwareCurrentVersion,
        firmwareDownloadUrl: fwAsset?.url ?? rolling?.html_url ?? RELEASES_PAGE_URL,
        firmwareFileName: fwAsset?.name ?? "BIGTREE_TFT35_V3.0_E3.EnderDeck.bin",
        androidStatus: androidCurrentVersion ? "up-to-date" : "disconnected",
        androidCurrentVersion,
        androidDownloadUrl: apkUrl,
      };
    }

    const release = chosen.release;
    const rolling = releases.find((r) => !r.draft && r.tag_name === "latest") ?? null;
    const latestVersion = chosen.version;
    const releaseUrl = release.html_url || RELEASES_PAGE_URL;
    const isNewer = compareSemver(latestVersion, currentVersion) > 0;
    const fwAsset = pickFirmwareAsset(release.assets);
    const fwNewer = firmwareCurrentVersion
      ? compareSemver(latestVersion, firmwareCurrentVersion) > 0
      : false;
    const firmwareStatus = !firmwareCurrentVersion
      ? "disconnected"
      : fwNewer
      ? "available"
      : "up-to-date";

    const apkUrl =
      pickAndroidApkAsset(release.assets) ?? pickAndroidApkAsset(rolling?.assets);
    const androidNewer = androidCurrentVersion
      ? compareSemver(latestVersion, androidCurrentVersion) > 0
      : false;
    const androidStatus = !androidCurrentVersion
      ? "disconnected"
      : androidNewer
      ? "available"
      : "up-to-date";

    return {
      status: isNewer ? "available" : "up-to-date",
      currentVersion,
      latestVersion,
      releaseUrl,
      downloadUrl: isNewer ? pickAssetUrl(release.assets, osName, latestVersion) ?? releaseUrl : null,
      releaseNotes: release.body?.trim() || null,
      publishedAt: release.published_at ?? null,
      checkedAt,
      firmwareStatus,
      firmwareCurrentVersion,
      firmwareDownloadUrl: fwAsset?.url ?? releaseUrl,
      firmwareFileName: fwAsset?.name ?? "BIGTREE_TFT35_V3.0_E3.EnderDeck.bin",
      androidStatus,
      androidCurrentVersion,
      androidDownloadUrl: apkUrl,
    };
  } catch (err) {
    return {
      status: "error",
      currentVersion,
      latestVersion: null,
      releaseUrl: RELEASES_PAGE_URL,
      downloadUrl: null,
      releaseNotes: null,
      publishedAt: null,
      checkedAt,
      error: err instanceof Error ? err.message : "Failed to check for updates",
      firmwareStatus: "error",
      firmwareCurrentVersion,
      firmwareDownloadUrl: null,
      firmwareFileName: null,
      androidStatus: "error",
      androidCurrentVersion,
      androidDownloadUrl: null,
    };
  }
}
