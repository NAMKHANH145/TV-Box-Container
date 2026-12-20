# minicontainer (`v2.4.1`)

[![Build and Release](https://github.com/NAMKHANH145/TV-Box-Container/actions/workflows/build.yml/badge.svg)](https://github.com/NAMKHANH145/TV-Box-Container/actions/workflows/build.yml)

Container runtime zero-daemon viết bằng C cho thiết bị Linux nhỏ: **một tệp thực thi tĩnh (~309–330 KB musl), không tiến trình nền, 0 MB RAM khi rảnh.** Chạy trực tiếp trên TV Box Amlogic S905W (`aarch64`, 1.8 GB RAM, kernel `6.18.38-meson64`) và Linux `x86_64`, khởi động lạnh container tối giản chỉ **~63 ms** trên TV Box (so với ~1.6–1.7 s của Docker).

Không cần nhớ cờ: gõ `sudo minicontainer` để mở menu toàn màn hình hướng dẫn tạo, vào shell, cài gói, dừng và đóng gói chuyển máy (`ship`).

## Cài đặt nhanh

```bash
# Cách 1: Tải bản phát hành (x86_64, aarch64, armv7l, riscv64) — tự kiểm tra SHA-256
curl -fsSL https://github.com/NAMKHANH145/TV-Box-Container/releases/latest/download/install.sh | sudo sh

# Cách 2: Build từ mã nguồn (chỉ cần gcc và make)
git clone https://github.com/NAMKHANH145/TV-Box-Container.git
cd TV-Box-Container/build && make && sudo make install
```

`make` tự chọn toolchain (Buildroot musl nếu có → `musl-gcc` → `cc`).

## Bắt đầu với 3 lệnh

```bash
sudo minicontainer check     # Kiểm tra kernel/cgroup/mạng; thiếu gì có dòng "fix:" chỉ cách sửa
sudo minicontainer setup     # Ghi cấu hình mặc định và gợi ý tải image đầu tiên
sudo minicontainer           # Mở menu toàn màn hình
```

Trong menu: **2 Create a container** → chọn image → `Create` để vào thẳng shell tại `/app` (thư mục ghi được mặc định). Gõ `exit` hoặc `Ctrl-D` để thoát mà container **vẫn chạy**; vào lại qua **1 Containers** → `s`.

Hoặc dùng CLI trực tiếp:

```bash
sudo minicontainer pull alpine:3.19
sudo minicontainer run -d --name app --image=alpine-3.19 sleep 3600
sudo minicontainer shell app
sudo minicontainer stop app && sudo minicontainer rm app
```

Gõ sai lệnh sẽ có gợi ý (`did you mean:`). Các lệnh cần root đều dừng sớm và in lại đúng lệnh với `sudo`.

## Bảng lệnh thường dùng

| Mục đích | Lệnh |
|---|---|
| Xem trạng thái / log | `ps` · `stats <id>` · `logs -f <id>` · `inspect <id>` |
| Quản lý image | `pull alpine:3.19` · `images` · `rmi <name>` · `build -t app:1 DIR` |
| Chạy container | `run [-d] [--name N] --image=IMG [--ram=64M] [--cpu=50] [--seccomp=strict] CMD...` |
| Cú pháp kiểu Docker | `docker run [--rm] [--device=...] [--cpus=0.5] IMAGE CMD...` (`--dry-run` để xem trước) |
| Vào shell / chạy lệnh | `shell <id>` · `exec <id> CMD...` |
| Sao chép tệp | `cp app:/etc/hosts ./hosts` · `cp ./a.txt app:/app/` |
| Dừng / chạy lại / xoá | `stop <id>...` · `start <id>` · `restart <id>` · `rm [-f] <id>...` |
| Mở cổng | `run --net=bridge -p 8080:8080 ...` (cổng trong container ≥ 1024) |
| Gắn thư mục / thiết bị | `-v /data:/data[:ro]` · `--device=/dev/input/event0` |
| Đóng gói chuyển máy | `ship --container app --arch=x86_64,aarch64 -o app.tar.gz` → `ship --unpack app.tar.gz` |
| Dọn dung lượng | `gc [--dry-run] [--all]` |
| Trợ giúp | `minicontainer help <lệnh>` · `minicontainer --help` |

## Điểm mới ở `v2.4.1`

- **Workspace `/app` mặc định ghi được** (chủ `65534:65534`) khi không bật `--read-only`; `shell` tự `cd /app` và giải thích rõ quyền ghi.
- **Cài gói trực tiếp trong menu (`Containers → <id> → Actions → Install packages`)**: chạy `apk`/`apt` trên máy chủ, lưu danh sách `packages` và tự sinh `Dockerfile` để tái tạo đúng gói khi chuyển sang CPU khác.
- **Container độc lập với terminal & sửa luồng TUI (`fix/ship-on-dinh`):** container chạy nền gọi `setsid()` nên đóng terminal/menu không làm dừng container; menu không còn báo nhầm zombie là `RUNNING`; giữ nguyên tiêu đề, con trỏ và luồng `Esc`; `Stop` tức thì.
- **Cải tiến `ship` đa kiến trúc:** bỏ trùng kiến trúc, lựa chọn 4 CPU (`x86_64`, `aarch64`, `armv7l`, `riscv64`), hiển thị tiến độ trực tiếp (`Ctrl-C` chỉ huỷ lần pack), dưới `sudo` lưu thẳng vào `~/ship/` của user, kiểm tra chặt tên tệp (chặn ký tự lạ như khoảng trắng/`+`), tái sử dụng base offline, lọc đệ quy `apk info -q -R`, giữ sạch DB gói đích và tự cài lại gói native khi `ship --unpack`.
- **Thông báo lỗi rõ ràng hơn**: tách rõ lỗi thiếu quyền `root` và đường dẫn rootfs bị chặn quyền `o+x`, bật `umask(022)` khi khởi động, gộp 1 lần nhấn Enter trong `Doctor -> Run all checks`, bỏ mục `Quick Run` dư thừa khỏi menu.

## Chuyển container khác kiến trúc (không giả lập)

```bash
sudo minicontainer ship --container app --arch=aarch64,x86_64 -o app.tar.gz
sudo minicontainer ship --unpack app.tar.gz && sudo minicontainer start app
```

- Script, dữ liệu, mã nguồn Python/JS, bytecode JVM: chép nguyên.
- Gói `pip` có mã máy (`numpy`, `torch`, `onnxruntime`...): `shipwheel.c` tự tải wheel chính chủ đúng CPU/libc đích.
- Gói hệ thống cài qua menu (`apk`/`apt`): bỏ qua binary ngoại lai, giữ sạch DB gói đích và tự cài lại native lúc `unpack`.
- Thư mục có nhiều binary theo CPU: giữ đúng binary của từng CPU; binary đơn lẻ khác CPU bị từ chối rõ ràng.

Chi tiết các bài kiểm chứng tải nặng: [TEST_HEAVY/](TEST_HEAVY/).

## Nền tảng hỗ trợ & giới hạn chính

- **Hỗ trợ:** Linux `aarch64` và `x86_64` (đã kiểm chứng phần cứng thật); `armv7l` và `riscv64` (build CI, thử nghiệm); Windows qua WSL2; macOS qua [mac/minicontainer-mac](mac/README.md) (máy ảo Lima).
- **Yêu cầu bắt buộc:** kernel ≥ 5.0, **cgroup v2** (không hỗ trợ v1), user namespaces, quyền `root`. Cần `iptables` cho `--net=bridge`, `curl` cho `pull`.
- **Giới hạn đã biết:** dùng `chroot` (không dùng `pivot_root`); userns ánh xạ 1 UID (`0 -> 65534`) nên `--user` khác 0 và image tự hạ quyền (`nginx`, `mosquitto`) cần chạy root bên trong; cổng trong container phải ≥ 1024; không có DNS server riêng trên bridge (phân giải qua `/etc/hosts`); không phải engine Docker đầy đủ (đã bỏ `compose`, `sdk`, `init`, `oci-run`, `service`, `metrics`, `watchdog` CLI, `export`/`import`, `load`/`save`, minisign).

Ma trận đầy đủ: [COMPAT.md](COMPAT.md).

## Hiệu năng tham khảo

Đo khởi động lạnh `/bin/true` và benchmark `bench.sh` (`progress/VERIFICATION_LOG.md`):

| Chỉ số | TV Box S905W (`aarch64`) | Laptop (`x86_64`) | Fedora (`x86_64`) |
|---|---|---|---|
| `bench.sh` 1000 lượt (P50 / P95 / P99) | **63 / 73 / 78 ms** | **3 / 5 / 6 ms** | **19 / 24 / 26 ms** |
| Docker đối chứng (P50, đo 20 lượt v2.2) | 1641–1770 ms | 568 ms | — |
| Tiến trình / RAM khi rảnh | **0 / 0 KB** | **0 / 0 KB** | **0 / 0 KB** |
| RSS runtime khi container chạy | ~512–596 KB | ~924 KB | ~568–576 KB |

## Build và kiểm thử

```bash
cd build
make                 # Build ./minicontainer (0 warning)
make check           # smoke-docker + smoke-ui (không cần root)
sudo make install    # Cài vào /usr/local/bin/minicontainer
```

Kiểm thử đầy đủ (cần `root` + cgroup v2): `bash build/local-test.sh` hoặc `bash build/test.sh` trên TV Box.

## Tài liệu

| Tệp | Nội dung |
|---|---|
| [GUIDE.md](GUIDE.md) | Hướng dẫn sử dụng đầy đủ: cài đặt, menu, CLI, mạng, `ship`, xử lý sự cố |
| [COMPAT.md](COMPAT.md) | Yêu cầu kernel/kiến trúc/tính năng và các giới hạn không hỗ trợ |
| [FINAL.md](FINAL.md) | Kiến trúc hiện tại, luồng syscall của `run`, bẫy kernel |
| [CHANGELOG.md](CHANGELOG.md) | Lịch sử thay đổi theo từng phiên bản |
| [REPRODUCIBLE.md](REPRODUCIBLE.md) | Cách tái tạo bản build phát hành `musl` 4 kiến trúc |
| [SECURITY.md](SECURITY.md) | Chính sách bảo mật và cách báo lỗi riêng |
| [CONTRIBUTING.md](CONTRIBUTING.md) | Quy tắc đóng góp và kiểm thử |
| [AGENTS.md](AGENTS.md) | Hướng dẫn bàn giao dự án cho cộng tác viên và AI agent |
| [progress/VERIFICATION_LOG.md](progress/VERIFICATION_LOG.md) | Số liệu kiểm chứng thực tế trên phần cứng |
| [progress/HISTORY.md](progress/HISTORY.md) | Tóm tắt lịch sử `v1.0.0` → `v2.4.1` |

## Giấy phép

MIT — xem [LICENSE](LICENSE).
