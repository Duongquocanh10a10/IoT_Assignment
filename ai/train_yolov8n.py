"""Train a custom YOLOv8n leaf-disease detection model for Smart Greenhouse (T09).

Usage:
    cd gateway
    .\\.venv\\Scripts\\python.exe ..\\ai\\train_yolov8n.py --data ..\\ai\\datasets\\leaf\\data.yaml --epochs 40

After training finishes, the best weights are automatically copied to `ai/models/best.pt`,
which `gateway/app/vision/engine.py` loads automatically on startup.
"""

from __future__ import annotations

import argparse
import shutil
from pathlib import Path

from ultralytics import YOLO


def main() -> None:
    parser = argparse.ArgumentParser(description="Fine-tune YOLOv8n on greenhouse leaf dataset")
    parser.add_argument("--data", type=str, required=True, help="Path to YOLO data.yaml")
    parser.add_argument("--epochs", type=int, default=40)
    parser.add_argument("--imgsz", type=int, default=416)
    parser.add_argument("--batch", type=int, default=16)
    parser.add_argument("--device", type=str, default="cpu", help="cpu or 0 for CUDA GPU")
    args = parser.parse_args()

    repo_root = Path(__file__).resolve().parent.parent
    out_dir = repo_root / "ai" / "runs"
    target_best = repo_root / "ai" / "models" / "best.pt"
    target_best.parent.mkdir(parents=True, exist_ok=True)

    model = YOLO(str(repo_root / "ai" / "models" / "yolov8n.pt"))
    results = model.train(
        data=args.data,
        epochs=args.epochs,
        imgsz=args.imgsz,
        batch=args.batch,
        device=args.device,
        project=str(out_dir),
        name="greenhouse_leaf_v8n",
        exist_ok=True,
    )

    best_pt = Path(results.save_dir) / "weights" / "best.pt"
    if best_pt.exists():
        shutil.copy2(best_pt, target_best)
        print(f"[OK] Exported trained weights to: {target_best}")
    else:
        print(f"[WARN] best.pt not found in {best_pt.parent}")


if __name__ == "__main__":
    main()
