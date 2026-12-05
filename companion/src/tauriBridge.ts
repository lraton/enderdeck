import { invoke } from "@tauri-apps/api/core";
import { enable, disable, isEnabled } from "@tauri-apps/plugin-autostart";
import {
  AgentRecord,
  CompanionConfig,
  ConnectionStatus,
  DeckButton,
  OsDiagnostics,
  TftSettings,
} from "./types";

const isTauri = () =>
  typeof window !== "undefined" && "__TAURI_INTERNALS__" in window;

const DEFAULT_CFG: CompanionConfig = {
  preferred_port: null,
  baud_rate: 115200,
  autostart: false,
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
