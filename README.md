# RK3588 动物目标检测

室内静态图片原型。输入 JPEG 或 PNG，输出类别、置信度、原图像素坐标 x1 y1 x2 y2 和绿色边框 PPM 图。只检测鸟、猫、狗、马、羊、牛、象、熊、斑马、长颈鹿。当前没有鹿、野猪等专用类别，也无法判定保护等级。

## 当前工作区快速复查

在 /home/wayne/workspace/homework 下运行以下命令。已缓存三张图的 ONNX 和 Toolkit2 输出，可直接用 C 端重新解码。

```sh
. build/env/bin/activate
cmake -S . -B build/cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build/cmake --target verify
# 完整重建与模拟，会重新导出 model/animals-rk3588-i16.rknn
cmake --build build/cmake --target simulate
```

## 从新仓库复现

推荐 Linux x86_64、Python 3.12、CMake 3.20+、gcc 和 curl。首次联网获取依赖，需可用的 OpenCV 运行库。ARM 主机若使用 Ubuntu 26.04 arm64，安装依赖后先执行下方可选脚本。此机原生 aarch64 Toolkit2 在 build 阶段尝试访问 RKNPU 并崩溃，已用 QEMU user 运行 x86_64 Toolkit2，通过 build/x 隔离模拟过程。板端无需 QEMU。

```sh
python3.12 -m venv build/env
. build/env/bin/activate
pip install cmake==3.31.6
pip install -r model_train/requirements.txt
# 仅本项目使用的 Ubuntu arm64 非瑞芯微主机执行
# bash model_train/arm-host.sh
cmake -S . -B build/cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build/cmake --target data
cmake --build build/cmake --target simulate
```

cmake --build build/cmake --target data 通过 dataset/prepare.py 下载并校验 COCO128 和 YOLOv8n 权重。训练 110 张，验证 15 张，另留 3 张到 input/，前 8 张训练图用于量化校准。可通过 cmake --build build/cmake --target reference 单独生成 ONNX 基准。cmake --build build/cmake --target verify 复查现有结果。缓存、数据、refer、test 和 build 均不提交。

### 换一张图

在激活的虚拟环境下先执行 cmake --build build/cmake --target data detect。x86_64 主机使用 python，本机模拟命令自动选用 build/x。

```sh
img=input/bear.jpg
build/detect prep "$img" build/sample.rgb
sim=python
if test -x build/x; then sim=build/x; fi
"$sim" model/convert.py build/sample.rgb
build/detect decode "$img" build/sample.sim build/result.ppm
```

可向 convert.py 一次传入多个 .rgb 以分摊构建时间。Toolkit2 在同一个会话内通过 init_runtime() 模拟构建图，未在主机加载导出的二进制上板运行。

## 板端运行

在 RK3588 Linux arm64 环境下执行 cmake --build build/cmake --target board。CMake 获取固定版本的头文件、stb_image 与 librknnrt.so。需 Linux UAPI 的 drm/drm.h。将 build/board 与 build/librknnrt.so 保持同目录，并准备模型与输入图。

```sh
cmake -S . -B build/cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build/cmake --target board
# 仅在确认是 RKNPU 节点后，按实际设备路径查询版本
# build/probe /dev/dri/renderD129
build/board npu input/bear.jpg model/animals-rk3588-i16.rknn build/out.ppm
```

src/probe.c 使用 [Linux develop-6.1 RKNPU ioctl](https://github.com/rockchip-linux/kernel/tree/develop-6.1/drivers/rknpu) 查询驱动版本。内核接口负责设备、内存和任务提交，模型加载与调度交给 [RKNN Runtime](https://github.com/airockchip/rknn-toolkit2/tree/master/rknpu2) 的 C API。src/npu.c 检查张量类型与布局，提交 UINT8 NHWC RGB，使用运行库转换并请求浮点输出。板端程序仅验证了编译链接。

## 模型与训练

分发的 ONNX 和 RKNN 来自 Ultralytics YOLOv8n COCO 预训练权重。导出时保留原始 COCO 编号 14–23 的分类卷积和全部回归通道。训练脚本仍使用完整 80 类映射。以下操作会重新生成模型，建议先保存现有版本。

```sh
. build/env/bin/activate
export YOLO_CONFIG_DIR="$PWD/build/config"
cmake --build build/cmake --target data
python model_train/export.py                 # 从官方预训练权重导出
python model_train/train.py --epochs 1 --fraction 0.1
# 如需改用微调结果，请按实际训练目录指定 best.pt
# python model_train/export.py build/train/animals/weights/best.pt
cmake --build build/cmake --target simulate
```

小样本训练仅验证流程。COCO128 来自 COCO 训练集，可能与预训练数据重叠。正式评价需独立相机陷阱图像、空场负样本及按地点划分的测试集。权重与代码使用请遵循 [Ultralytics 许可](https://github.com/ultralytics/ultralytics/blob/v8.3.40/LICENSE) 及 [COCO 许可说明](https://cocodataset.org/#termsofuse)。

## 输入输出与实测

src/image.c 等比例缩放并补灰到 320×320。ONNX 输入按 255 归一化。model/convert.py 使用 [RKNN Toolkit2](https://github.com/airockchip/rknn-toolkit2) 2.5.0、rk3588 和 w16a16i_dfp，配置 std_values 完成同样归一化。导出文件标记输入和三个输出均为 INT16。编译器打印 Lut fuse dtype not support yet!, dtype: 5，构建和模拟仍返回成功。硬件上的融合、兼容性和时延待测。

src/main.c 处理步长 8、16、32 的 NCHW 原始输出，各有 64 个边框分布通道和 10 个分类 logits。DFL 期望解码、sigmoid、置信度阈值 0.25、同类 NMS IoU 阈值 0.45。模拟和 ONNX 中间文件是三个连续 float32 数组，按 40、20、10 排列。

|输入|ONNX 主目标|INT16 模拟主目标|模拟框坐标|ONNX / 模拟框数|
|---|---:|---:|---|---|
|bear.jpg|0.89176|0.89183|222.7 77.2 500.9 348.1|1 / 1|
|zebra.jpg|0.93531|0.93554|0.4 21.7 437.0 401.6|1 / 1|
|giraffe.jpg|0.79754|0.80698|377.0 64.2 598.5 355.5|2 / 1|

回归检查要求主类别正确、置信度差不超过 0.05、坐标最大差不超过 3 像素。三张图通过。长颈鹿图 ONNX 的第二个框得分 0.33763，模拟未保留该框。结果仅反映样例主目标一致性，不代表召回率或 mAP。输出图在 build/*-sim.ppm。
