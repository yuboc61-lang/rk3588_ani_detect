PY ?= python3
SIM ?= $(if $(wildcard build/x),build/x,$(PY))
CFLAGS ?= -O2 -std=c11 -Wall -Wextra
RK = https://raw.githubusercontent.com/airockchip/rknn-toolkit2/2c723177a94fac65cbc036d722907ddbc91980cf/rknpu2/runtime/Linux/librknn_api
COMMON = src/main.c src/image.c
SAMPLES = build/bear.rgb build/zebra.rgb build/giraffe.rgb
export YOLO_CONFIG_DIR := $(CURDIR)/build/config
.PHONY: all board data reference simulate verify
all: build/detect
board: build/board build/probe
build:
	mkdir -p $@
build/stb_image.h: | build
	curl -fsSL https://raw.githubusercontent.com/nothings/stb/f0569113c93ad095470c54bf34a17b36646bbbb5/stb_image.h -o $@
build/rknn_api.h: | build
	curl -fsSL $(RK)/include/rknn_api.h -o $@
build/librknnrt.so: | build
	curl -fsSL $(RK)/aarch64/librknnrt.so -o $@
build/rknpu_ioctl.h: | build
	curl -fsSL https://raw.githubusercontent.com/rockchip-linux/kernel/77168c8d5ab82399f65a80e9f807b50ba37cf483/drivers/rknpu/include/rknpu_ioctl.h -o $@
build/detect: $(COMMON) src/image.h build/stb_image.h
	$(CC) $(CFLAGS) -Ibuild $(COMMON) -lm -o $@
build/board: $(COMMON) src/npu.c src/image.h build/stb_image.h build/rknn_api.h build/librknnrt.so
	$(CC) $(CFLAGS) -DBOARD -Ibuild $(COMMON) src/npu.c -Lbuild -lrknnrt -lm -Wl,-rpath,'$$ORIGIN' -o $@
build/probe: src/probe.c build/rknpu_ioctl.h
	$(CC) $(CFLAGS) -Ibuild $< -o $@
data:
	$(PY) dataset/prepare.py
reference: data build/detect
	for f in bear zebra giraffe; do build/detect prep input/$$f.jpg build/$$f.rgb || exit 1; done
	$(PY) model_train/reference.py $(SAMPLES)
simulate: reference
	$(SIM) model/convert.py $(SAMPLES)
	$(PY) model_train/verify.py
verify: build/detect
	$(PY) model_train/verify.py
.DELETE_ON_ERROR:
