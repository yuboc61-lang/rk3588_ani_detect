#!/bin/bash
# Optional Ubuntu arm64 host workaround. Run from project root with Python 3.12.
set -eu
cd build
test "$(env/bin/python -c 'import sys;print(sys.version_info[:2])')" = "(3, 12)"
if ! test -x qemu/usr/bin/qemu-x86_64; then
    apt-get download qemu-user
    dpkg-deb -x qemu-user*deb qemu
fi
for pkg in g/glibc/libc6_2.36-9+deb12u14 g/gcc-12/libstdc++6_12.2.0-14+deb12u1 g/gcc-12/libgcc-s1_12.2.0-14+deb12u1 z/zlib/zlib1g_1.2.13.dfsg-1; do
    deb="${pkg##*/}.amd64"
    test -f "$deb" || curl -fsSL "https://deb.debian.org/debian/pool/main/${pkg}_amd64.deb" -o "$deb"
    dpkg-deb -x "$deb" root
done
ln -sf ../lib/x86_64-linux-gnu/ld-linux-x86-64.so.2 root/lib64/ld-linux-x86-64.so.2
if ! test -x python/bin/python3; then
    curl -fsSL https://github.com/astral-sh/python-build-standalone/releases/download/20250409/cpython-3.12.10%2B20250409-x86_64-unknown-linux-gnu-install_only_stripped.tar.gz | tar xz
fi
if ! test -d xpkg/rknn; then
    env/bin/pip install --no-deps --target=xpkg --platform manylinux2014_x86_64 --platform manylinux_2_28_x86_64 --platform linux_x86_64 --only-binary=:all: \
        rknn-toolkit2==2.5.0 numpy==1.26.4 scipy==1.14.1 onnx==1.17.0 onnxruntime==1.20.1 opencv-python-headless==4.10.0.84 fast-histogram protobuf==4.25.4 psutil Pillow==11.0.0 \
        'torch @ https://download.pytorch.org/whl/cpu/torch-2.2.0%2Bcpu-cp312-cp312-linux_x86_64.whl'
fi
cat >x <<'WRAPPER'
#!/bin/bash
b=$PWD/build
export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1 MKL_NUM_THREADS=1
exec "$b/qemu/usr/bin/qemu-x86_64" -L "$b/root" -E LD_LIBRARY_PATH=$b/root/lib/x86_64-linux-gnu:$b/root/usr/lib/x86_64-linux-gnu -E PYTHONPATH=$b/xpkg:$b/env/lib/python3.12/site-packages "$b/python/bin/python3" -u "$@"
WRAPPER
chmod +x x
