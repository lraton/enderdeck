import React from "react";
import {
  Box,
  Calculator,
  Camera,
  CheckCircle2,
  Code2,
  Folder,
  GitBranch,
  Globe,
  Hammer,
  Lock,
  Mail,
  MicOff,
  Music,
  Play,
  Settings,
  Terminal,
  Video,
  Zap,
} from "lucide-react";

export interface IconPreset {
  id: string;
  label: string;
  render: (color: string, size?: number) => React.ReactNode;
}

export const ICON_PRESETS: IconPreset[] = [
  { id: "browser", label: "Browser", render: (c, s = 22) => <Globe size={s} color={c} /> },
  { id: "terminal", label: "Terminal", render: (c, s = 22) => <Terminal size={s} color={c} /> },
  { id: "files", label: "Files", render: (c, s = 22) => <Folder size={s} color={c} /> },
  { id: "editor", label: "Editor", render: (c, s = 22) => <Code2 size={s} color={c} /> },
  { id: "mail", label: "Mail", render: (c, s = 22) => <Mail size={s} color={c} /> },
  { id: "music", label: "Music", render: (c, s = 22) => <Music size={s} color={c} /> },
  { id: "calc", label: "Calc", render: (c, s = 22) => <Calculator size={s} color={c} /> },
  { id: "settings", label: "Settings", render: (c, s = 22) => <Settings size={s} color={c} /> },
  { id: "git_sync", label: "Git", render: (c, s = 22) => <GitBranch size={s} color={c} /> },
  { id: "docker", label: "Docker", render: (c, s = 22) => <Box size={s} color={c} /> },
  { id: "build", label: "Build", render: (c, s = 22) => <Hammer size={s} color={c} /> },
  { id: "tests", label: "Tests", render: (c, s = 22) => <CheckCircle2 size={s} color={c} /> },
  { id: "obs_rec", label: "Record", render: (c, s = 22) => <Video size={s} color={c} /> },
  { id: "mic_mute", label: "Mic", render: (c, s = 22) => <MicOff size={s} color={c} /> },
  { id: "screenshot", label: "Snip", render: (c, s = 22) => <Camera size={s} color={c} /> },
  { id: "lock_pc", label: "Lock", render: (c, s = 22) => <Lock size={s} color={c} /> },
  { id: "zap", label: "Macro", render: (c, s = 22) => <Zap size={s} color={c} /> },
  { id: "play", label: "Action", render: (c, s = 22) => <Play size={s} color={c} /> },
];

export function renderDeckIcon(id: string, color: string, size = 24): React.ReactNode {
  const norm = id.trim().toLowerCase();
  const found = ICON_PRESETS.find((p) => p.id === norm);
  if (found) return found.render(color, size);
  if (norm.includes("code") || norm.includes("vs")) return <Code2 size={size} color={color} />;
  if (norm.includes("spot") || norm.includes("audio")) return <Music size={size} color={color} />;
  if (norm.includes("git")) return <GitBranch size={size} color={color} />;
  if (norm.includes("term") || norm.includes("sh")) return <Terminal size={size} color={color} />;
  if (norm.includes("web") || norm.includes("url")) return <Globe size={size} color={color} />;
  return <Zap size={size} color={color} />;
}
