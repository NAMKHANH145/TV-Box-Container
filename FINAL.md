# FINAL.md — Kiến trúc hệ thống `minicontainer` (`v2.5.0`)

Tài liệu tóm tắt kiến trúc hiện tại theo đúng mã nguồn trong `build/src/`: triết lý thiết kế, bản đồ module, luồng syscall của `run`, cơ chế chính và các bẫy kernel cần nhớ. Cách sử dụng xem [GUIDE.md](GUIDE.md), số liệu đo thực tế xem [progress/VERIFICATION_LOG.md](progress/VERIFICATION_LOG.md).

## 1. Tổng quan

- **Zero-daemon:** không có dịch vụ nền thường trực. Khi rảnh: `0` tiến trình, `0 MB` RAM.
- **Một tệp thực thi tĩnh:** 27 tệp `.c` và 5 tệp `.h` (~15.5K dòng; bảng seccomp `strict` tích hợp chung trong `seccomp.c`), biên dịch chéo bằng `musl` dưới ngưỡng CI `368,640 B` (`360 KiB`).
- **Gọi thẳng nhân Linux:** `clone()`, `setns()`, `chroot()`, `mount()`, `mount_setattr()`, ghi `cgroupfs`, `prctl()`/`seccomp()`, `execvp()`.
- **Công cụ ngoài được gọi qua `PATH` bằng mảng `argv` cố định** (không qua shell): `tar`, `curl`, `ip`, `iptables`, `sha256sum`...

## 2. Sơ đồ 4 tầng

```
Tầng giao diện  : main.c · cli.c · menu.c · wizard.c · preflight.c · docker.c
        │
Tầng điều phối  : run.c · state.c · log.c · exec.c · ship.c · shipwheel.c
        │
Tầng cơ chế     : ns.c · namespace_setup.c · cgroup_v2.c · disk.c · seccomp.c · bridge.c · img.c · pull.c · build.c · delta.c · layer.c · registry.c · multiarch.c
        │
Nhân Linux      : clone · setns · mount · chroot · cgroupfs · prctl · seccomp · execvp
```

## 3. Bản đồ module (`build/src/`)

| Nhóm | Tệp | Vai trò chính |
|---|---|---|
| Lối vào & UX | `main.c`, `cli.c`, `menu.c`, `wizard.c`, `preflight.c`, `docker.c` | Phân luồng lệnh, `PR_SET_CHILD_SUBREAPER`, `umask(022)`, kiểm tra quyền `root`, parse cờ, TUI ANSI/termios (kể cả cài gói `apk`/`apt`), wizard 7 bước, `check`, lớp dịch `docker run` |
| Thực thi lõi | `run.c`, `ns.c`, `namespace_setup.c`, `exec.c`, `state.c`, `log.c`, `common.c` | Supervisor cha, đồng bộ 2 ống `ready`/`go`, tạo workspace `/app` (`65534:65534`), cô lập 5–6 namespace, `shell`/`enter`/`exec` (tự `cd /app`), lưu trạng thái `/run/minicontainer/<id>`, log JSON |
| Tài nguyên & bảo mật | `cgroup_v2.c`, `disk.c`, `seccomp.c` | Ghi `memory.max`, `cpu.max`, `pids.max`, `io.max`, `cgroup.kill`; giám sát dung lượng thư mục (`--disk`); bộ lọc Seccomp mặc định (deny 21 syscall), JSON và `strict` allow-list dùng chung 1 bảng tên syscall cho cả 5 arch |
| Mạng | `bridge.c` | Mạng `isolated` (bật `lo`) và `bridge` (`mcbr0` `10.88.0.1/16`, `veth`, DNAT `PREROUTING`/`OUTPUT`, `route_localnet`, MASQUERADE, `/etc/hosts`) |
| Image & build | `img.c`, `pull.c`, `registry.c`, `layer.c`, `build.c`, `delta.c`, `multiarch.c` | Kho image `/var/lib/minicontainer/images`, tải OCI HTTPS + kiểm tra SHA-256 + tiếp nối tải (`curl -C -`), giải nén an toàn, build từ `Dockerfile`, giữ `manifest` để diff |
| Chuyển máy đa CPU | `ship.c`, `shipwheel.c` | Đóng gói container theo 1 hoặc nhiều CPU (`x86_64`, `aarch64`, `armv7l`, `riscv64`), lọc ELF đa CPU, đi đệ quy `apk info -q -R`, giữ DB gói đích sạch, tái cài gói native khi `unpack`, tải wheel Python đúng libc/CPU đích |
| Tiêu đề & JSON chung | `common.h`, `cgroup_v2.h`, `namespace_setup.h`, `shipwheel.h`, `jsmn.h`, `json.c` | Định nghĩa `MC_VERSION` (`2.5.0`), `struct cfg`, parser JSON 1 header (`jsmn`), giao diện nội bộ |

## 4. Luồng chạy của `run`

1. **Chuẩn bị (cha):** kiểm tra quyền `root` sớm → xác nhận đường dẫn rootfs có quyền `o+x` → đọc `rootfs_elf_arch()` chống chạy sai CPU → tạo cgroup v2 → tạo 2 ống `ready`/`go` → gọi `clone(NEWPID|NEWNS|NEWUTS|NEWIPC|NEWUSER [|NEWNET])`.
2. **Đồng bộ cha – con:** con ghi `ready` rồi chờ `go`. Cha ghi `setgroups=deny`, `uid_map` (`0 -> 65534`), `gid_map` (`0 -> 65534` hoặc gid của `--device`), gắn PID con vào `cgroup.procs`, tạo mạng `bridge` nếu bật, rồi gửi `go`.
3. **Thân container (`ns.c`, đúng thứ tự):**
   `setgid/setuid(0)` → `MS_REC|MS_PRIVATE /` → bind `-v`/`--device` và `:ro` → tạo `/app` nếu ghi được → `chroot`/`chdir` → mount `/proc` → dựng `/dev` → cấu hình mạng (`lo`/`eth0`) → khoá `--read-only` (tmpfs `/tmp`, `/run`, `/dev/shm`) → đặt `rlimit` & tước capabilities → nạp **seccomp ngay trước `execvp`**.
4. **Theo dõi & dọn dẹp:**
   - Chạy trực tiếp (foreground): signal handler chỉ đặt cờ/gửi `SIGKILL` (async-signal-safe); chờ qua `pidfd_open` + `epoll` (hoặc `waitpid`); xong dọn sạch cgroup, mount, veth.
   - Chạy nền (`-d`): lưu state/mạng/argv vào `/run/minicontainer/<id>/`, tách tiến trình ghi log hoặc giám sát đĩa/sức khoẻ nếu bật, in ID rồi thoát.

## 5. Luồng `ship` đa kiến trúc (không giả lập)

- **Đóng gói (`--container <id> --arch=...`):** đối chiếu rootfs container với `manifest` của image gốc → bỏ qua file runtime sinh (`/proc`, `/dev`, `/tmp`, `/run`, `etc/hosts`, `etc/resolv.conf`). Với biến thể CPU khác:
  - Chép file dữ liệu/script nguyên vẹn.
  - Gói `pip` có ELF: `shipwheel.c` tải wheel chính chủ đúng CPU/libc đích.
  - Gói hệ thống (`packages`/`Dockerfile` ghi khi cài qua menu): đi đệ quy `apk info -q -R` để bỏ binary/thư viện ngoại lai và **bỏ qua `lib/apk/db/`, `etc/apk/world`, `var/lib/dpkg/`** để DB gói đích nguyên vẹn.
  - Thư mục có nhiều binary theo CPU: chỉ giữ binary đúng CPU đích; binary đơn lẻ khác CPU bị từ chối.
- **Giải nén (`--unpack`):** chọn đúng biến thể khớp `MC_ARCH`, kiểm tra SHA-256, tách rootfs riêng `/var/lib/minicontainer/containers/<name>/rootfs`, tự chạy cài lại gói `apk`/`apt` native nếu có công thức `packages`, tạo container ở trạng thái `STOPPED`.

## 6. Các bẫy kernel & hệ thống quan trọng

- **cgroup v2 only:** kernel < 5.0 hoặc thiếu cgroup v2 sẽ không chạy được.
- **`chroot` thay cho `pivot_root`:** `pivot_root` trả `EPERM` dưới userns trên kernel TV Box.
- **Seccomp phải đặt cuối cùng:** đặt trước `mount`/`chroot` sẽ tự chặn chính mình.
- **Bridge + `-p HOST:CTR`:** cần đủ DNAT `PREROUTING`, DNAT `OUTPUT`, `route_localnet=1` trên `mcbr0` và MASQUERADE `127/8`.
- **Bind `:ro`:** thử remount truyền thống trước, fallback `mount_setattr(MOUNT_ATTR_RDONLY)` (syscall 442 asm-generic).
- **Pre-usr-merge distro (vd Ubuntu 18.04):** gọi helper qua `PATH`, không hard-code `/usr/bin/tar`.
- **CI gate:** chỉ đo bằng `muslcc` trong Docker (`368,640 B`), không dùng kích thước Buildroot hay glibc static.
