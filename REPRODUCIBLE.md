# Tái tạo bản build phát hành (`REPRODUCIBLE.md`)

Binary phát hành là tệp tĩnh `musl` được CI build bằng image Docker `muslcc/x86_64:<target>` (ngưỡng kích thước tối đa **`368,640 B` = `360 KiB`**).

## Build bằng Docker (giống CI)

```bash
docker run --rm -v "$PWD":/io -w /io/build \
  muslcc/x86_64:aarch64-linux-musl \
  sh -c 'gcc -static -Os -Wall -ffunction-sections -fdata-sections -Wl,--gc-sections \
         -o minicontainer src/*.c && strip -s minicontainer'
```

Thay `aarch64-linux-musl` bằng `x86_64-linux-musl`, `armv7l-linux-musleabihf` hoặc `riscv64-linux-musl` (với `riscv64` thêm `-no-pie`).

## Build cục bộ (Buildroot musl)

```bash
cd build
make clean && make && make tools
stat -c '%n %s bytes' minicontainer
sha256sum minicontainer
```

## Xác minh tệp tải từ GitHub Release

```bash
curl -fsSLO https://github.com/NAMKHANH145/TV-Box-Container/releases/latest/download/SHA256SUMS.txt
curl -fsSLO https://github.com/NAMKHANH145/TV-Box-Container/releases/latest/download/minicontainer-linux-aarch64
sha256sum -c SHA256SUMS.txt --ignore-missing
chmod +x minicontainer-linux-aarch64
./minicontainer-linux-aarch64 --version
```

Dự án dùng `SHA256SUMS.txt` làm định danh kiểm chứng chính thức cho từng bản phát hành. (Hỗ trợ chữ ký minisign đã được gỡ bỏ từ `v2.4.0`.)
