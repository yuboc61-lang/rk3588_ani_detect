"""Generate float32 NCHW heads for the same C parser as the NPU."""
import sys
from pathlib import Path
import numpy as np
import onnxruntime as ort

session = ort.InferenceSession(str(Path(__file__).resolve().parents[1]/'model/animals.onnx'),
                               providers=['CPUExecutionProvider'])
for path in map(Path,sys.argv[1:]):
    x=np.fromfile(path,np.uint8).reshape(1,320,320,3).transpose(0,3,1,2)
    with path.with_suffix('.ort').open('wb') as f:
        for out in session.run(None,{'rgb':x.astype(np.float32)/255}):
            out.tofile(f)
