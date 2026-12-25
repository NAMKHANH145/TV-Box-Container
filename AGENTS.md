# AGENTS.md — Bàn giao dự án minicontainer (`v2.5.0`)

> Đọc file này trước khi làm bất cứ gì. `minicontainer` là container runtime zero-daemon bằng C
> cho TV Box Amlogic S905W (`aarch64`, 1.8 GB RAM, kernel `6.18.38-meson64`, cgroup v2) và Linux `x86_64`.

## 1. Tài liệu cần đọc (theo thứ tự)

1. `README.md` — tổng quan, cài đặt nhanh, cheat sheet, giới hạn & hiệu năng.
2. `GUIDE.md` — build, deploy, từng lệnh CLI, TUI menu, troubleshooting.
3. `COMPAT.md` — ma trận yêu cầu kernel/arch/tính năng & những gì không hỗ trợ.
4. `FINAL.md` — kiến trúc module, luồng syscall của `run`, bẫy kernel (§5–§7).
5. `CHANGELOG.md` & `progress/VERIFICATION_LOG.md` — thay đổi và số đo kiểm chứng thật.
6. `progress/HISTORY.md` — tóm tắt lịch sử Phase 1–16 và các phiên bản cũ.

## 2. Trạng thái v2.5.0 (2026-12-20)

- **Nền Slim-First (`v2.4.0`):** lõi `toi-gian` + UX/`ship`/`shipwheel`/`mac/`/`TEST_HEAVY/` +
  khôi phục có chọn lọc `catalog/` v2 (16 image, 5 nhóm), `--seccomp=strict` (dùng chung bảng tên syscall `sc_names[]` trong `seccomp.c` cho mọi CPU, bỏ 5 file sinh tự động & `generate_seccomp.py`), `docker run` facade.
- **Cập nhật `v2.5.0` & `ship-on-dinh-V2`:**
  - Báo lỗi rõ `needs root` (kèm lệnh `sudo`), kiểm tra quyền `o+x` trên đường dẫn rootfs, `umask(022)`, bỏ `Quick Run` khỏi menu.
  - Tự tạo workspace `/app` (`0755`, `65534:65534`) khi không bật `--read-only`; `shell` tự `cd /app`.
  - Gộp 1 lần nhấn Enter trong `Doctor -> Run all checks`.
  - Thêm mục `Install packages (apk / apt)` trong menu container (ghi `packages` + `Dockerfile`).
  - Nâng cấp `ship` đa CPU & ổn định PTY (`fix/ship-on-dinh` + `ship-on-dinh-V2`): container chạy nền gọi `setsid()` độc lập với terminal, tắt subreaper trong menu + `pid_running()`, sửa hiển thị/điều hướng TUI, `stdout` line-buffered, `Ctrl-C` chỉ huỷ pack, `sudo` lưu vào `~/ship/` của user, kiểm tra tên tệp `ship` chặt chẽ, chọn sẵn CPU của máy hiện tại (`<- this machine`), tái dùng base offline, gói mang theo `image-ref` để máy nhận (không có image nền) vẫn ship tiếp offline cùng CPU hoặc tự tải base bằng `/proc/self/exe` khi ship sang CPU khác, `rm`/`gc` dùng chung `state_unlink_all()` (kèm `image-ref`, `packages`, `Dockerfile`) xoá sạch không để "container ma", bỏ qua `SIGPIPE`, lọc đệ quy `apk info -q -R`, giữ DB gói đích sạch, tự cài lại gói native khi `ship --unpack`.
- **Đã bỏ (in `not part of this build`, exit 1):** `sdk`, `init`, `oci-run`, `service`, `metrics`/journald,
  `watchdog` CLI (`--disk`/`--health-cmd` của `run` vẫn còn), `export`/`import`, `load`/`save`, minisign (`--sig`/`--verify`).

## 3. Cây làm việc

```
build/src/*.c        27 file .c, 5 .h (seccomp strict nằm trong seccomp.c, không còn file sinh tự động)
build/Makefile       make / make check / make tools / make deploy BOX=... SSHPASS_FILE=... / make clean
build/test.sh        full integration matrix (cần root + cgroup v2 + /opt/rootfs)
build/local-test.sh  chạy test.sh trên host Linux thường (cần root + /bin/busybox)
build/test-compat.sh --device / file bind / :ro / gid / docker facade
build/smoke-docker.sh / build/smoke-ui.sh   smoke tests không cần root
build/bench.sh / soak.sh / release.sh
TEST_HEAVY/          8 bài ship workload nặng cross-CPU (no emulation) + shipwheel.c
mac/                 minicontainer-mac (wrapper Lima VM cho macOS)
catalog/             apps.json v2 (5 nhóm starter image)
.github/workflows/   CI 4 arch musl (gate 368.640 B = 360 KiB) + smoke + local-test + release
```

Entry point: `build/src/main.c` → `run.c` (supervisor) → `ns.c` (thân container).

## 4. Quy ước bắt buộc (không vi phạm)

- **Không hard-code IP hay mật khẩu** trong code, script, tài liệu hay commit. Dùng biến môi trường
  `BOX=`, `SSHPASS_FILE=`, `MC_PULL_URL=`. Trong tài liệu dùng placeholder `<IP_BOX>`.
- **Không force-push**, không sửa git config, không `git add -A` (stage theo tên file).
- Không commit binary, rootfs đã build, `build/buildroot/`, log (`.gitignore` đã có).
- Không xoá `build/buildroot/output/host/bin` — đó là toolchain musl mà `build/Makefile` dùng mặc định.
- Thao tác cần xác nhận trước: merge vào `main`, tag, release (shared state).
- Mọi số liệu mới phải đo thật và ghi vào `progress/VERIFICATION_LOG.md`, không bịa số.

## 5. Vòng kiểm chứng chuẩn

```bash
cd build && make clean && make && make tools && make check   # 0 warning + smoke-docker + smoke-ui

# Deploy lên box (BOX và SSHPASS_FILE qua env, không ghi vào repo)
make deploy BOX=<IP_BOX> SSHPASS_FILE=<file>
scp bomb breakout root@<IP_BOX>:/opt/rootfs/
scp test.sh soak.sh test-compat.sh bench.sh root@<IP_BOX>:/root/

ssh root@<IP_BOX> 'cd /root && MC=/usr/local/bin/minicontainer bash test.sh'
ssh root@<IP_BOX> 'cd /root && MC=/usr/local/bin/minicontainer ROOTFS=/opt/rootfs IMAGE=alpine-3.19 sh test-compat.sh'
```

- Không chạy `test.sh` song song với `soak.sh` (assertion cleanup toàn cục sẽ FAIL oan).
- Asset tải từ release mất bit `+x` → cần `chmod +x`.

## 6. Sự thật kỹ thuật dễ sai

- **cgroup v2 only:** `memory.max`, `cpu.max`, `pids.max`, `io.max`, `cgroup.procs`, `cgroup.kill`. Kernel < 5.0 hoặc thiếu cgroup v2 (`check` báo MISSING) không chạy được container.
- **Root switch dùng `chroot`**, không dùng `pivot_root` (`EPERM` dưới userns trên kernel box).
- **Thứ tự setup trong `ns.c`:** `setgid/setuid(0)` → `MS_REC|MS_PRIVATE /` → bind ro → `chroot/chdir` → `/proc` → `/dev` → netns → remount ro → seccomp → `execvp`. Seccomp phải đặt ngay trước `execvp`.
- **`--net=isolated|bridge`:** `lo` phải UP (`netns_lo_up()`). Port < 1024 không bind được trong container.
- **`-p HOST:CONTAINER`:** cần đủ DNAT `PREROUTING`, DNAT `OUTPUT`, `net.ipv4.conf.mcbr0.route_localnet=1` + MASQUERADE `127/8`.
- **Bind `-v HOST:CTR` & `:ro`:** `bind_target_make` tạo đích theo loại nguồn (file vs dir); `:ro` thử legacy trước rồi fallback `mount_setattr(MOUNT_ATTR_RDONLY)` (syscall 442 asm-generic).
- **`--device`:** map container gid 0 → host gid của device (nhiều device khác gid phải fail loudly; node `0600 root:root` vẫn `EACCES`).
- **Userns 1-uid (`0 -> 65534`):** `setgroups` bị `deny`, `--user <khác 0>` không dùng được; image drop privileges (`nginx`, `mosquitto`) phải cấu hình chạy root bên trong.
- **Image store & ship:**
  - Mountpoint `/proc` tạo ở host side (`namespace_prepare_filesystem`).
  - Guard arch resolve `/bin/sh` trong rootfs (`rootfs_elf_arch()`).
  - `ship --container` hỗ trợ multi-arch không giả lập (`shipwheel.c` tải wheel Python đúng libc/CPU đích; thư mục multi-CPU lọc giữ ELF đúng CPU cho cả biến thể native lẫn foreign; ELF đơn lẻ khác CPU bị từ chối).
- **CI gate:** `muslcc` build trong Docker (`368.640 B` = `360 KiB`); riscv64 cần `-no-pie`; **không** dùng kích thước Buildroot local hay glibc static để kết luận gate CI.
- **TUI & Signal:** không TTY không mở menu (exit 1); `test.sh` dựa vào `help` bắt đầu bằng `Usage:` và `wizard --help` chứa `preset`; signal handler ở `run.c` chỉ dùng hàm async-signal-safe.
