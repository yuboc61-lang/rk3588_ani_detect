"""Bootstrap the small training fixture and deterministic local holdout."""
import hashlib, shutil, subprocess, zipfile
from pathlib import Path

data = Path(__file__).resolve().parent
root = data.parent
build = root/'build'
build.mkdir(exist_ok=True)

def fetch(name,url,digest):
    path = build/name
    if not path.exists():
        subprocess.run(['curl','-fL','--retry','3',url,'-o',str(path)],check=True)
    if hashlib.sha256(path.read_bytes()).hexdigest()!=digest:
        raise ValueError(f'checksum mismatch: {path}')
    return path

assets='https://github.com/ultralytics/assets/releases/download/'
archive=fetch('coco128.zip',assets+'v0.0.0/coco128.zip','61e5e3028863d8ffc3b81d6a514603954889f0edd5e4b44c4ce60b2da99aeb8e')
fetch('yolov8n.pt',assets+'v8.3.0/yolov8n.pt','f59b3d833e2ff32e194b5bb8e08d211dc7c5bdf144b90d2c8412c47ccfc83b36')
images=data/'coco128/images/train2017'
if not images.exists():
    with zipfile.ZipFile(archive) as z:
        z.extractall(data)
tests={502:'bear',34:'zebra',25:'giraffe'}
pool=[]
for p in sorted(images.glob('*.jpg')):
    if int(p.stem) in tests:
        out=root/'input'/(tests[int(p.stem)]+'.jpg')
        if not out.exists():
            shutil.copyfile(p,out)
    else:
        pool.append(p)
assert len(pool)==125
for path,items in [(data/'train.txt',pool[:110]),(data/'val.txt',pool[110:]),(build/'cal.txt',pool[:8])]:
    path.write_text(''.join(str(item)+'\n' for item in items))
