export interface DeckButton {
  page: number;
  index: number;
  id: string;
  label: string;
  color: number;
  action_type: "app" | "shell" | "url" | "media" | "none";
  action_value: string;
}

export interface MobilePage {
  name: string;
  cols: number;
  rows: number;
  buttons: DeckButton[];
}

export interface TftSettings {
  bright: number;
  led_en: boolean;
  led_mode: number;
  beep_m: boolean;
  beep_t: boolean;
  beep_e: boolean;
  beep_a: boolean;
  style: number;
  dim: number;
  knob: number;
  baud: number;
  start_mod: number;
  start_page: number;
}

export interface CompanionConfig {
  preferred_port: string | null;
  baud_rate: number;
  autostart: boolean;
  auto_update: boolean;
  device_notifications: boolean;
  tft: TftSettings;
  buttons: DeckButton[];
  mobile_pages?: MobilePage[];
}

export interface ConnectionStatus {
  connected: boolean;
  port: string | null;
  fw_version: string | null;
  available_ports: string[];
  usb_connected: boolean;
  usb_device: string | null;
  usb_fw_version: string | null;
  adb_available: boolean;
  usb_state: string;
}

export interface AgentRecord {
  id: string;
  name: string;
  kind: string;
  model: string;
  state: string;
  msg: string;
  decision: string | null;
}

export interface DetectedAgentHook {
  kind: string;
  name: string;
  detected: boolean;
  installed: boolean;
  supports_auto_install: boolean;
  config_path: string;
  detail: string;
}

export interface HookActionSummary {
  installed: string[];
  skipped: string[];
  errors: string[];
  script_path: string;
}

export interface InstalledApp {
  name: string;
  target: string;
  source: string;
}

export interface PermissionItem {
  key: string;
  label: string;
  ok: boolean;
  detail: string;
  fix_hint: string;
}

export interface OsDiagnostics {
  os: string;
  session_type: string;
  items: PermissionItem[];
}

export interface UpdateCheckResult {
  status: "up-to-date" | "available" | "error";
  currentVersion: string;
  latestVersion: string | null;
  releaseUrl: string;
  downloadUrl: string | null;
  releaseNotes: string | null;
  publishedAt: string | null;
  checkedAt: string;
  error?: string;
  firmwareStatus: "up-to-date" | "available" | "disconnected" | "error";
  firmwareCurrentVersion: string | null;
  firmwareDownloadUrl: string | null;
  firmwareFileName: string | null;
  androidStatus: "up-to-date" | "available" | "disconnected" | "error";
  androidCurrentVersion: string | null;
  androidDownloadUrl: string | null;
}
