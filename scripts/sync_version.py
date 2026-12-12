#!/usr/bin/env python3
"""Synchronize EnderDeck version across Companion and Firmware sources."""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path

SEMVER_RE = re.compile(r"^\d+\.\d+\.\d+(?:-[0-9A-Za-z.-]+)?$")
REPO_ROOT = Path(__file__).resolve().parent.parent


def normalize_version(raw: str) -> str:
    ver = raw.strip().lstrip("vV")
    if not SEMVER_RE.match(ver):
        raise ValueError(
            f"Invalid semver version '{raw}'. Expected e.g. 0.7.0 or v0.7.0-beta.1"
        )
    return ver


def update_json_version(path: Path, version: str) -> None:
    if not path.is_file():
        raise FileNotFoundError(f"Missing file: {path}")
    data = json.loads(path.read_text(encoding="utf-8"))
    data["version"] = version
    path.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")


def update_cargo_toml_package_version(path: Path, version: str) -> None:
    if not path.is_file():
        raise FileNotFoundError(f"Missing file: {path}")
    lines = path.read_text(encoding="utf-8").splitlines(keepends=True)
    in_package = False
    updated = False
    out: list[str] = []
    for line in lines:
        stripped = line.strip()
        if stripped.startswith("[") and stripped.endswith("]"):
            in_package = stripped == "[package]"
        elif in_package and not updated and re.match(r'^version\s*=\s*"[^"]*"', stripped):
            newline = "\r\n" if line.endswith("\r\n") else "\n" if line.endswith("\n") else ""
            line = f'version = "{version}"{newline}'
            updated = True
        out.append(line)
    if not updated:
        raise RuntimeError(f"Could not find [package] version in {path}")
    path.write_text("".join(out), encoding="utf-8")


def update_protocol_header(path: Path, version: str) -> None:
    if not path.is_file():
        raise FileNotFoundError(f"Missing file: {path}")
    content = path.read_text(encoding="utf-8")
    pattern = re.compile(r'(#define\s+ENDERDECK_FW_VERSION\s+)"[^"]*"')
    if not pattern.search(content):
        raise RuntimeError(f"Could not find ENDERDECK_FW_VERSION in {path}")
    new_content = pattern.sub(rf'\1"{version}"', content, count=1)
    path.write_text(new_content, encoding="utf-8")


def compute_version_code(version: str) -> int:
    core = version.split("-", 1)[0]
    major, minor, patch = (int(x) for x in core.split("."))
    return major * 10000 + minor * 100 + patch


def update_android_gradle(path: Path, version: str) -> None:
    if not path.is_file():
        raise FileNotFoundError(f"Missing file: {path}")
    content = path.read_text(encoding="utf-8")
    code = compute_version_code(version)
    code_re = re.compile(r"(versionCode\s*=\s*(?:ciVersionCode\s*\?:\s*)?)\d+")
    name_re = re.compile(r'(versionName\s*=\s*)"[^"]*"')
    if not code_re.search(content) or not name_re.search(content):
        raise RuntimeError(f"Could not find versionCode/versionName in {path}")
    content = code_re.sub(rf"\g<1>{code}", content, count=1)
    content = name_re.sub(rf'\1"{version}"', content, count=1)
    path.write_text(content, encoding="utf-8")


def main() -> int:
    if len(sys.argv) != 2:
        print("Usage: python scripts/sync_version.py <version>", file=sys.stderr)
        return 2

    try:
        version = normalize_version(sys.argv[1])
        tauri_conf = REPO_ROOT / "companion" / "src-tauri" / "tauri.conf.json"
        cargo_toml = REPO_ROOT / "companion" / "src-tauri" / "Cargo.toml"
        package_json = REPO_ROOT / "companion" / "package.json"
        protocol_h = REPO_ROOT / "src" / "proto" / "protocol.h"
        android_gradle = REPO_ROOT / "mobile" / "app" / "build.gradle.kts"

        update_json_version(tauri_conf, version)
        update_cargo_toml_package_version(cargo_toml, version)
        update_json_version(package_json, version)
        update_protocol_header(protocol_h, version)
        update_android_gradle(android_gradle, version)
    except Exception as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 1

    print(f"Synchronized EnderDeck version to {version}:")
    print("  - companion/src-tauri/tauri.conf.json")
    print("  - companion/src-tauri/Cargo.toml")
    print("  - companion/package.json")
    print("  - src/proto/protocol.h")
    print("  - mobile/app/build.gradle.kts")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
