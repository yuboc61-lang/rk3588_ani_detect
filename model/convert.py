"""Run on x86_64 Linux. Build first: Toolkit2 simulation uses the in-memory graph."""
from pathlib import Path
import sys
import numpy as np
from rknn.api import RKNN

base = Path(__file__).resolve().parent
build = base.parent / 'build'

def check(status):
    if status != 0:
        raise RuntimeError(f'RKNN status {status}')

r = RKNN(verbose=False)
try:
    check(r.config(target_platform='rk3588', quantized_dtype='w16a16i_dfp',
                   mean_values=[[0, 0, 0]], std_values=[[255, 255, 255]]))
    check(r.load_onnx(model=str(base / 'animals.onnx')))
    check(r.build(do_quantization=True, dataset=str(build / 'cal.txt')))
    check(r.export_rknn(str(base / 'animals-rk3588-i16.rknn')))
    if sys.argv[1:]:
        check(r.init_runtime())
        for path in map(Path, sys.argv[1:]):
            rgb = np.fromfile(path, np.uint8).reshape(1, 320, 320, 3)
            heads = r.inference(inputs=[rgb], data_format=['nhwc'])
            with path.with_suffix('.sim').open('wb') as out:
                for h, n in zip(heads, (40, 20, 10), strict=True):
                    if h.shape != (1, 74, n, n) or not np.isfinite(h).all():
                        raise ValueError(h.shape)
                    h.astype(np.float32).tofile(out)
            print('simulated', path)
finally:
    r.release()
