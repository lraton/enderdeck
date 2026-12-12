#!/usr/bin/env python3
"""Download the original Bad Apple!! shadow art PV and build compact Android assets.

Outputs:
  - mobile/app/src/main/assets/bad_apple.bin.gz  (1-bit XOR-delta frames, 96x72 @ 15 FPS)
  - mobile/app/src/main/assets/bad_apple.mp3     (mono 22050 Hz 48kbps MP3 audio)
"""

from __future__ import annotations

import gzip
import json
import shutil
import struct
import subprocess
import tempfile
import urllib.parse
import urllib.request
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
ASSETS_DIR = REPO_ROOT / "mobile" / "app" / "src" / "main" / "assets"
OUT_BIN_GZ = ASSETS_DIR / "bad_apple.bin.gz"
OUT_MP3 = ASSETS_DIR / "bad_apple.mp3"

ARCHIVE_ITEMS = [
    "bad-apple-pv_202307",
    "dagobah_Bad_Apple_HQ",
    "BadApple_201809",
]

DIRECT_FALLBACK_URLS = [
    "https://archive.org/download/BadApple_201809/Bad%20Apple.mp4",
    "https://archive.org/download/dagobah_Bad_Apple_HQ/Bad_Apple_HQ.mp4",
]

VIDEO_EXTS = (".mp4", ".webm", ".ogv", ".mkv")

WIDTH = 96
HEIGHT = 72
FPS = 15


def find_archive_mp4_url() -> list[str]:
    urls: list[str] = []
    for item in ARCHIVE_ITEMS:
        meta_url = f"https://archive.org/metadata/{item}"
        try:
            req = urllib.request.Request(meta_url, headers={"User-Agent": "EnderDeck-Build/1.0"})
            with urllib.request.urlopen(req, timeout=20) as resp:
                data = json.loads(resp.read().decode("utf-8"))
        except Exception as exc:
            print(f"[bad-apple] metadata fetch failed for {item}: {exc}")
            continue

        files = data.get("files") or []
        videos = [
            f for f in files
            if isinstance(f, dict) and str(f.get("name", "")).lower().endswith(VIDEO_EXTS)
        ]
        if not videos:
            continue

        videos.sort(
            key=lambda f: (
                0 if str(f.get("name", "")).lower().endswith(".mp4") else 1,
                int(f.get("size") or 0),
            )
        )
        chosen = videos[0]["name"]
        encoded = urllib.parse.quote(chosen)
        urls.append(f"https://archive.org/download/{item}/{encoded}")

    for fb in DIRECT_FALLBACK_URLS:
        if fb not in urls:
            urls.append(fb)
    if not urls:
        raise RuntimeError("Could not locate Bad Apple!! video on Internet Archive")
    return urls


def download_video(urls: list[str], dest: Path) -> None:
    curl = shutil.which("curl")
    last_err: Exception | None = None
    for url in urls:
        print(f"[bad-apple] trying {url}")
        try:
            if curl:
                subprocess.run(
                    [curl, "-fsSL", "--retry", "3", "--connect-timeout", "20", url, "-o", str(dest)],
                    check=True,
                )
            else:
                req = urllib.request.Request(url, headers={"User-Agent": "EnderDeck-Build/1.0"})
                with urllib.request.urlopen(req, timeout=120) as resp, dest.open("wb") as fh:
                    shutil.copyfileobj(resp, fh)
            if dest.is_file() and dest.stat().st_size > 100_000:
                return
        except Exception as exc:
            last_err = exc
            print(f"[bad-apple] download failed from {url}: {exc}")
    raise RuntimeError(f"All Bad Apple!! download attempts failed: {last_err}")


def pack_frames_bap1(raw_gray: bytes, width: int, height: int, fps: int) -> bytes:
    pixels_per_frame = width * height
    frame_count = len(raw_gray) // pixels_per_frame
    packed_size = pixels_per_frame // 8

    out = bytearray()
    out.extend(struct.pack(">4sHHHI", b"BAP1", width, height, fps, frame_count))

    prev_packed = bytearray(packed_size)
    for f in range(frame_count):
        base = f * pixels_per_frame
        cur_packed = bytearray(packed_size)
        for byte_idx in range(packed_size):
            px_base = base + byte_idx * 8
            b = 0
            for bit in range(8):
                if raw_gray[px_base + bit] >= 128:
                    b |= 1 << (7 - bit)
            cur_packed[byte_idx] = b
            out.append(b ^ prev_packed[byte_idx])
        prev_packed = cur_packed

    return bytes(out)


def main() -> int:
    if shutil.which("ffmpeg") is None:
        raise RuntimeError("ffmpeg is required on PATH to build Bad Apple!! assets")

    ASSETS_DIR.mkdir(parents=True, exist_ok=True)
    candidate_urls = find_archive_mp4_url()

    with tempfile.TemporaryDirectory() as tmp:
        tmp_dir = Path(tmp)
        mp4_path = tmp_dir / "bad_apple_src.mp4"
        raw_path = tmp_dir / "frames.gray"

        download_video(candidate_urls, mp4_path)

        subprocess.run(
            [
                "ffmpeg", "-y", "-i", str(mp4_path),
                "-vf", f"scale={WIDTH}:{HEIGHT},fps={FPS},format=gray",
                "-f", "rawvideo", "-pix_fmt", "gray", str(raw_path),
            ],
            check=True,
        )

        subprocess.run(
            [
                "ffmpeg", "-y", "-i", str(mp4_path),
                "-vn", "-ac", "1", "-ar", "22050", "-b:a", "48k",
                str(OUT_MP3),
            ],
            check=True,
        )

        raw_gray = raw_path.read_bytes()
        bap1 = pack_frames_bap1(raw_gray, WIDTH, HEIGHT, FPS)
        with gzip.open(OUT_BIN_GZ, "wb", compresslevel=9) as gz:
            gz.write(bap1)

    print(
        f"[bad-apple] built {OUT_BIN_GZ} ({OUT_BIN_GZ.stat().st_size} bytes) "
        f"and {OUT_MP3} ({OUT_MP3.stat().st_size} bytes)"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
