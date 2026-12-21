"""Export COCO YOLOv8n with three raw NCHW heads for C decoding."""
from pathlib import Path
import sys
import torch
from ultralytics import YOLO

root = Path(__file__).resolve().parents[1]
net = YOLO(sys.argv[1] if len(sys.argv)>1 else root/'build/yolov8n.pt').model.float().eval()
head = net.model[-1]
assert head.nc == 80 and head.reg_max == 16 and list(head.stride) == [8,16,32]
assert [net.names[i] for i in range(14,24)] == 'bird cat dog horse sheep cow elephant bear zebra giraffe'.split()
# Keep only animal class logits. The box distribution branches are unchanged.
for branch in head.cv3:
    conv = branch[-1]
    conv.weight = torch.nn.Parameter(conv.weight[14:24].detach().clone())
    conv.bias = torch.nn.Parameter(conv.bias[14:24].detach().clone())
    conv.out_channels = 10

def raw_heads(x):
    return tuple(torch.cat((head.cv2[i](f),head.cv3[i](f)),1) for i,f in enumerate(x))

head.forward = raw_heads
torch.set_num_threads(2)
torch.onnx.export(net, torch.zeros(1,3,320,320), str(root/'model/animals.onnx'),
                  opset_version=12,input_names=['rgb'],output_names=['s8','s16','s32'])
