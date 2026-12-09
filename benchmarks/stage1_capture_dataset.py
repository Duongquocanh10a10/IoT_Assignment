"""Stage 1 Camera Test & Dataset Capture Utility for ESP32-S3 N16R8 CAM.

Usage examples:
  # 1. Verify /info & benchmark 20 /capture requests (latency mean/min/max)
  python benchmarks/stage1_capture_dataset.py --ip 192.168.1.50 --benchmark 20

  # 2. Interactively capture labeled images for Stage 4 YOLOv8n fine-tuning
  python benchmarks/stage1_capture_dataset.py --ip 192.168.1.50 --out ai/datasets/stage1_cam
"""

from __future__ import annotations

import argparse
import json
import statistics
import time
import urllib.error
import urllib.request
from datetime import datetime
from pathlib import Path

CLASSES = {
    "1": "healthy_leaf",
    "2": "diseased_leaf",
    "3": "yellowing_leaf",
    "4": "pest_or_intruder",
}


def fetch_json(url: str, timeout: float = 5.0) -> dict:
    with urllib.request.urlopen(url, timeout=timeout) as resp:
        return json.loads(resp.read().decode("utf-8"))


def fetch_jpeg(url: str, timeout: float = 5.0) -> tuple[bytes, float, str]:
    t0 = time.perf_counter()
    with urllib.request.urlopen(url, timeout=timeout) as resp:
        data = resp.read()
        cam_ms = resp.headers.get("X-Capture-Ms", "?")
    elapsed_ms = (time.perf_counter() - t0) * 1000.0
    return data, elapsed_ms, cam_ms


def run_benchmark(base_url: str, count: int) -> None:
    print(f"[Benchmark] Querying {base_url}/info ...")
    info = fetch_json(f"{base_url}/info")
    print(json.dumps(info, indent=2, ensure_ascii=False))

    latencies: list[float] = []
    sizes_kb: list[float] = []
    print(f"\n[Benchmark] Fetching {count} frames from {base_url}/capture ...")
    for i in range(1, count + 1):
        data, ms, cam_ms = fetch_jpeg(f"{base_url}/capture?t={int(time.time()*1000)}")
        kb = len(data) / 1024.0
        latencies.append(ms)
        sizes_kb.append(kb)
        print(f"  #{i:02d}: {kb:5.1f} KB | HTTP total={ms:6.1f} ms | Cam={cam_ms} ms")

    print("\n=== STAGE 1 CAMERA BENCHMARK SUMMARY ===")
    print(f"  Frames   : {len(latencies)}/{count}")
    print(f"  Latency  : avg={statistics.mean(latencies):.1f} ms | min={min(latencies):.1f} ms | max={max(latencies):.1f} ms")
    print(f"  JPEG Size: avg={statistics.mean(sizes_kb):.1f} KB | min={min(sizes_kb):.1f} KB | max={max(sizes_kb):.1f} KB")


def run_interactive_capture(base_url: str, out_dir: Path) -> None:
    for cls_name in CLASSES.values():
        (out_dir / cls_name).mkdir(parents=True, exist_ok=True)

    print(f"[Capture] Connected target: {base_url}/capture")
    print("[Capture] Output folder   :", out_dir.resolve())
    print("  Press class key + Enter to snap & save:")
    for key, name in CLASSES.items():
        print(f"    [{key}] -> {name}")
    print("    [i] -> show /info")
    print("    [q] -> quit\n")

    counts = {name: len(list((out_dir / name).glob("*.jpg"))) for name in CLASSES.values()}
    while True:
        cmd = input("Key (1/2/3/4/i/q): ").strip().lower()
        if cmd == "q":
            print("[Capture] Done. Saved totals:", counts)
            break
        if cmd == "i":
            print(json.dumps(fetch_json(f"{base_url}/info"), indent=2, ensure_ascii=False))
            continue
        if cmd not in CLASSES:
            print("Invalid key. Use 1, 2, 3, 4, i, or q.")
            continue

        cls_name = CLASSES[cmd]
        try:
            data, ms, cam_ms = fetch_jpeg(f"{base_url}/capture?t={int(time.time()*1000)}")
            ts = datetime.now().strftime("%Y%m%d_%H%M%S_%f")[:-3]
            out_path = out_dir / cls_name / f"{cls_name}_{ts}.jpg"
            out_path.write_bytes(data)
            counts[cls_name] += 1
            print(f"  Saved {out_path.name} ({len(data)/1024:.1f} KB, {ms:.0f} ms, cam={cam_ms} ms) | total[{cls_name}]={counts[cls_name]}")
        except (urllib.error.URLError, TimeoutError) as exc:
            print(f"  [ERROR] Capture failed: {exc}")


def main() -> None:
    parser = argparse.ArgumentParser(description="Stage 1 ESP32-S3 CAM test & dataset capture")
    parser.add_argument("--ip", required=True, help="Camera IP address (e.g. 192.168.4.1 or 192.168.1.50)")
    parser.add_argument("--port", type=int, default=80, help="Camera HTTP port (default: 80)")
    parser.add_argument("--benchmark", type=int, default=0, help="Run N /capture benchmark requests")
    parser.add_argument("--out", default="ai/datasets/stage1_cam", help="Output folder for interactive capture")
    args = parser.parse_args()

    base_url = f"http://{args.ip}:{args.port}"
    if args.benchmark > 0:
        run_benchmark(base_url, args.benchmark)
    else:
        run_interactive_capture(base_url, Path(args.out))


if __name__ == "__main__":
    main()
