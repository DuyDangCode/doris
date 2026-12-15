#!/usr/bin/env python3
"""
Tạo 6 file âm thanh MP3 chuẩn cho DFPlayer Mini (thư mục firmware/audio/mp3/).
- 0001.mp3 .. 0005.mp3: Giọng nói tiếng Việt (dùng edge-tts nếu đã cài).
- 0006.mp3: Còi hú 2 tần số dự phòng (tạo bằng stdlib Python + ffmpeg, không cần pip).
"""

import argparse
import asyncio
import math
import os
import shutil
import struct
import subprocess
import sys
import wave
from pathlib import Path

OUT_DIR = Path(__file__).resolve().parent / "mp3"

VOICE_TRACKS = {
    "0001.mp3": "Tối nay có nguy cơ ngập, hãy kê đồ lên cao.",
    "0002.mp3": "Nước đang vào nhà.",
    "0003.mp3": "Nước đang dâng. Đừng chạm vào ổ cắm.",
    "0004.mp3": "Mất điện. Một, ngắt cầu dao. Hai, kê đồ lên cao. Ba, dắt xe lên cao.",
    "0005.mp3": "Cảm biến bị lỗi.",
}


def generate_siren_mp3(out_path: Path, duration_s: float = 3.0) -> None:
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    wav_path = out_path.with_suffix(".wav")
    sample_rate = 22050
    total_samples = int(sample_rate * duration_s)

    with wave.open(str(wav_path), "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(sample_rate)
        frames = bytearray()
        for i in range(total_samples):
            t = i / sample_rate
            freq = 2400.0 if int(t / 0.25) % 2 == 0 else 1700.0
            sample = int(20000 * math.sin(2.0 * math.pi * freq * t))
            frames.extend(struct.pack("<h", sample))
        wf.writeframes(bytes(frames))

    ffmpeg = shutil.which("ffmpeg")
    if ffmpeg:
        subprocess.run(
            [ffmpeg, "-y", "-loglevel", "error", "-i", str(wav_path), "-b:a", "128k", str(out_path)],
            check=True,
        )
        wav_path.unlink(missing_ok=True)
        print(f"[OK] Đã tạo {out_path}")
    else:
        print(f"[WARN] Thiếu ffmpeg, đã lưu tạm file WAV tại {wav_path}")


async def generate_voices_edge_tts() -> bool:
    try:
        import edge_tts  # type: ignore
    except ImportError:
        return False

    OUT_DIR.mkdir(parents=True, exist_ok=True)
    for filename, text in VOICE_TRACKS.items():
        target = OUT_DIR / filename
        communicate = edge_tts.Communicate(text, "vi-VN-HoaiMyNeural")
        await communicate.save(str(target))
        print(f"[OK] Đã tạo {target}")
    return True


def main() -> int:
    parser = argparse.ArgumentParser(description="Tạo file MP3 cho DFPlayer Mini")
    parser.add_argument("--siren-only", action="store_true", help="Chỉ tạo file còi hú 0006.mp3")
    args = parser.parse_args()

    generate_siren_mp3(OUT_DIR / "0006.mp3")
    if args.siren_only:
        return 0

    ok = asyncio.run(generate_voices_edge_tts())
    if not ok:
        print("\n[INFO] Chưa cài 'edge-tts'. Bạn có 2 cách tạo 5 file giọng nói 0001..0005.mp3:")
        print("  Cách 1 (khuyên dùng): pip install edge-tts && python3 firmware/audio/generate_voices.py")
        print("  Cách 2 (không cần cài): Dùng Web TTS miễn phí (xem firmware/audio/README.md)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
