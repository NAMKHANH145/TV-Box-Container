# COMPAT.md — Yêu cầu tương thích (`v2.4.1`)

`minicontainer` là container runtime cho Linux, không hỗ trợ hệ điều hành khác hay cgroup v1. Nếu một điều kiện bắt buộc bị thiếu, `minicontainer check` sẽ báo `MISSING` kèm dòng `fix:` và thoát với mã khác 0.

## Yêu cầu bắt buộc

| Yêu cầu | Lý do | Lệnh kiểm tra |
|---|---|---|
| Kernel Linux ≥ 5.0 | user namespaces, cgroup v2, seccomp mới | `uname -r` |
| cgroup v2 tại `/sys/fs/cgroup` | giới hạn memory/cpu/pids/io (**không fallback v1**) | `cat /sys/fs/cgroup/cgroup.controllers` |
| Bật user namespaces | ánh xạ UID/GID bên trong container | `cat /proc/sys/user/max_user_namespaces` |
| Quyền `root` | `chroot`, tạo cgroup và mount | `id -u` → `0` |
| `/bin/sh` trong rootfs/image | mở shell, chạy lệnh | `test -x /opt/rootfs/bin/sh` |
| Hỗ trợ `xattr` trên phân vùng dữ liệu | giữ file capabilities khi giải nén layer | `setfattr -n user.test -v 1 /var/lib/test` |
| Quyền ghi `/run` và `/var/lib` | lưu trạng thái và kho image | `minicontainer check --json` |

## Yêu cầu theo tính năng

| Tính năng | Cần có | Kiểm tra |
|---|---|---|
| `--net=bridge` | `ip` (iproute2) và `iptables` có NAT | `command -v ip iptables && iptables -t nat -L` |
| `pull` từ registry | `curl` và kết nối HTTPS ra ngoài | `minicontainer check` |
| `--seccomp=FILE.json` | hồ sơ JSON dùng các syscall có trong bảng hỗ trợ | `minicontainer run --seccomp=profile.json ...` |
| `shell` / `exec <id>` | `/bin/sh` trong image và container đang chạy | `minicontainer shell <id>` |

## Kiến trúc CPU

| Kiến trúc | Bản build | Trạng thái |
|---|---|---|
| `x86_64` | musl static (CI) / glibc static (local) | Hỗ trợ đầy đủ (kiểm chứng trên laptop Ubuntu & Fedora) |
| `aarch64` | musl static (CI / Buildroot) | Hỗ trợ đầy đủ (kiểm chứng trên TV Box S905W `6.18.38-meson64`) |
| `armv7l` | musl static (CI) | Thử nghiệm (chỉ build CI, chưa đo phần cứng thật) |
| `riscv64` | musl static (CI, `-no-pie`) | Thử nghiệm (chỉ build CI, chưa đo phần cứng thật) |

## Hệ thống tệp & thiết bị

| Mục | Hỗ trợ |
|---|---|
| Rootfs Buildroot / Alpine / glibc | Có (xử lý được symlink tuyệt đối `/bin/sh -> /bin/busybox`; ảnh glibc cần tự kèm loader/lib) |
| Lưu trữ image & đổi gốc | Kho image dùng overlayfs; runtime đổi gốc bằng `chroot` (không dùng `pivot_root` do `EPERM` dưới userns) |
| Ghi bên trong container | Thư mục hệ thống thuộc root máy chủ nên chỉ đọc với UID `65534`. Từ `v2.4.1`, runtime tự tạo `/app` (`0755`, `65534:65534`) khi không bật `--read-only`; ngoài ra có thể ghi `/tmp` hoặc dùng `-v` |
| Đường dẫn tới rootfs | Mọi thư mục cha phải có bit thực thi `o+x` để UID `65534` đi qua được (bản `v2.4.1` báo rõ thư mục chặn thay vì `Permission denied` chung chung) |
| `--read-only` | Khoá chỉ đọc rootfs, gắn tmpfs cho `/tmp`, `/run`, `/dev/shm` |
| Image tự hạ quyền (`nginx`, `mosquitto`) | Lỗi `setgroups`/`initgroups: EPERM` do userns 1-UID; cần cấu hình chạy `user root` bên trong |
| `--device=SRC[:DST[:rwm]]` | Bind-mount node char/block có sẵn; ánh xạ container gid 0 sang host gid của thiết bị (các thiết bị phải cùng gid). Node `0600 root:root` vẫn `EACCES`. `:r` chỉ khoá ở mức mount, không có device-cgroup allowlist |
| Bind tệp thường `-v HOST_FILE:CTR_FILE` | Có; tự tạo tệp đích thay vì thư mục |
| Bind chỉ đọc `:ro` | Thử remount truyền thống trước, fallback sang `mount_setattr(MOUNT_ATTR_RDONLY)` |

## Mạng

| Mục | Hỗ trợ |
|---|---|
| `--net=host` | Có (dùng chung mạng máy chủ) |
| `--net=isolated` | Có (netns riêng, tự bật `lo`) |
| `--net=bridge` | Có (`mcbr0` `10.88.0.0/16`, veth + NAT MASQUERADE ra ngoài) |
| Phân giải tên | Không có DNS server riêng; tên container được ghi vào `/etc/hosts` (kèm IP/tên/hostname của chính container) |
| Mở cổng `-p HOST:CTR[/udp]` | Cần `--net=bridge`; hỗ trợ cả từ LAN (`PREROUTING`) và localhost (`OUTPUT` + `route_localnet`) |
| Cổng < 1024 trong container | Không (thiếu `CAP_NET_BIND_SERVICE`) |
| `--user <uid khác 0>` | Không (userns chỉ ánh xạ 1 UID: `0 -> 65534`) |

## Không hỗ trợ (chủ đích)

- Kernel cgroup v1, hệ điều hành không phải Linux, chế độ rootless.
- Giả lập CPU (QEMU) khi chạy container — dùng `ship --arch=...` để mang đúng rootfs cho từng CPU.
- Các lệnh đã loại bỏ từ `v2.4.0`: `sdk`, `init`, `oci-run`, `service`, `metrics`/journald, `watchdog` CLI, `export`/`import`, `load`/`save`, chữ ký minisign (`--sig`/`--verify`), `compose`, OTA A/B.
- `docker run` chỉ là lớp dịch cờ tương thích tập con sang `run`, không phải Docker daemon.
- GPU, swap accounting, NUMA, Kubernetes, Swarm, live migration, checkpoint/restore.

## Môi trường đã kiểm chứng

Chi tiết từng bộ test và số liệu xem [progress/VERIFICATION_LOG.md](progress/VERIFICATION_LOG.md):

- **CI `v2.4.1` / `5606fd4` (4 arch `musl` static, gate `368,640 B`):** `x86_64` `309,160 B`, `riscv64` `317,616 B`, `armv7l` `321,012 B`, `aarch64` `329,656 B` (đều dưới ngưỡng 360 KiB).
- **TV Box S905W (`aarch64`, kernel `6.18.38-meson64`, 1.8 GB RAM):** `test.sh` **166/0/1**, `test-compat.sh` **13/0/1**, `smoke-ui.sh` **30/0/0**, `smoke-docker.sh` **23/0**, `bench.sh` 1000 lượt **P50=63 / P95=73 / P99=78 ms**, stress 20x SIGINT **0 rò rỉ**. Đã kiểm chứng `ship --unpack` chéo từ laptop tự cài lại `nano` native `aarch64`.
- **Laptop `x86_64` (Ubuntu, kernel `6.8.0-124-generic`):** `local-test.sh` **163/0/4**, `test-compat.sh` **13/0/1**, `smoke-ui.sh` **32/0/0**, `smoke-docker.sh` **23/0**, `bench.sh` 1000 lượt **P50=3 / P95=5 / P99=6 ms**.
- **Fedora 44 `x86_64` (`homeserver`, kernel `7.2.9-200.fc44.x86_64`):** `test-compat.sh` **13/0/1**, `bench.sh` 1000 lượt **P50=19 / P95=24 / P99=26 ms**, `TEST_HEAVY` chiều `aarch64 -> x86_64` **6/0**.
- **Jetson Nano (`aarch64`, kernel `4.9.337-tegra`):** `check --json` từ chối đúng do thiếu kernel ≥ 5.0 và cgroup v2.
