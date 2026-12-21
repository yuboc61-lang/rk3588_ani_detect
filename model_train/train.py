"""Optional COCO fine-tuning smoke test. Preserve the 80-class ID mapping."""
import argparse
from pathlib import Path
import yaml
from ultralytics import YOLO

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument('--epochs',type=int,default=1)
parser.add_argument('--fraction',type=float,default=1.0)
args = parser.parse_args()
net = YOLO(root/'build/yolov8n.pt')
cfg = root/'dataset/local.yaml'
cfg.write_text(yaml.safe_dump(dict(path=str(cfg.parent),train='train.txt',val='val.txt',names=net.names)))
net.train(data=str(cfg),epochs=args.epochs,fraction=args.fraction,imgsz=320,batch=4,
          workers=0,project=str(root/'build/train'),name='animals',plots=False,amp=False)
