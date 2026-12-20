# Lịch sử phát triển (`v1.0.0` → `v2.5.0`)

Các file kế hoạch/phase riêng lẻ (`PLAN*.md`, `TASK.md`, `REF_MANUAL.md`, `progress/PHASE1..16.md`,
`progress/PLAN-2..4.md`, `progress/RESEARCH-*.md`, `progress/UX-AUDIT-*.md`, `progress/SOAK_LIVE.md`)
đã được gộp vào đây để giữ cây tài liệu gọn nhẹ. Chi tiết từng file cũ vẫn tra được qua
`git log --all -- <path>`.

| Mốc | Nội dung chính |
|---|---|
| **Phase 1–16 / v1.0–v1.4** (Oct 2026) | POC `clone`/`chroot`/cgroup v2 → hardening (`pids.max`, `io.max`, `/dev`, `chroot` vs `pivot_root`, userns 1-uid `0->65534`, seccomp BPF tay), musl static (~57–149 KB), `--detach`, `ps`/`stats`/`stop`/`rm`, `test.sh` 21→84 case, tách module & `Makefile`. |
| **v1.5.0 – v2.1.0** (Oct–Dec 2026) | OCI image store (`pull` registry, `build` Dockerfile, `exec`/`shell`/`cp`, bridge `mcbr0` + NAT + `route_localnet`), `seccomp=strict` + JSON profile, `sdk`/`ota`/metrics/watchdog (một số sau này tách bỏ), CI 4 arch `muslcc`. |
| **v2.2.0** (2026-12-06) | `--device` (map host gid thiết bị), file bind & `:ro` qua `mount_setattr`, `docker run` facade, TUI toàn màn hình (`menu.c` + `setup`), bỏ `compose`/`update`; box S905W đo `test.sh` 203/0/1, `test-compat.sh` 14/0/0, `run /bin/true` 58–68 ms (vs Docker 1770 ms). |
| **v2.3.0 – v2.3.4** (2026-12-07..09) | `shell`/`enter` + `Enter it` từ menu; `ship --container` đóng gói rootfs nhiều CPU (`--arch=x86_64,aarch64`, no emulation) thay cho image bundle; `catalog/` JSON offline/online. |
| **herychu** (2026-12-09..13) | UX CLI (`did you mean`, `help <cmd>`, `check fix:`, volume picker, `Makefile` auto-toolchain), vá 3 lỗi `ship` (gấp đôi bundle, sai ref `alpine-3.19`, mất `acmd`), `shipwheel.c` (tải wheel Python native cho CPU đích không giả lập), giữ `ENV` qua `build`/`exec`/`ship`, `pull` resume, bỏ `alarm(30)` cho `tar`/`curl`, `TEST_HEAVY/`, `mac/minicontainer-mac`. |
| **toi-gian** (2026-12-12..13) | Cắt gọn từ `herychu` (giữ lõi runtime + `ship` + `shipwheel` + `menu`/`wizard`), vá 6 lỗi `ui_text_page` OOB và `local-test.sh` `setsid`. |
| **v2.4.0** (2026-12-16) | Nền `toi-gian` + khôi phục chọn lọc & nâng cấp `catalog` v2 (5 nhóm + gợi ý RAM + chọn ở `setup`/`wizard`), `--seccomp=strict` (vá `generate_seccomp.py` thiếu `arch_prctl`), `docker run` facade; vá `ship.c` lọc ELF ở cả biến thể native + `valid_arch()`, `UI_PAGE`/`ARRAY_LEN` trong `menu.c`, `elf_census` trong `TEST_HEAVY/heavy.sh`, dùng `PATH` cho helper binaries (`bridge..state.c`). |
| **v2.5.0** (2026-12-20) | Hợp nhất `fix/on-dinh-demo` và `fix/ship-on-dinh`: lỗi `needs root`, kiểm tra `o+x`, `umask(022)`, bỏ `Quick Run`; workspace `/app`, 1 lần Enter ở `Doctor`, cài gói `apk`/`apt` trong TUI (`packages` + `Dockerfile`); container `-d` gọi `setsid()` độc lập terminal, sửa luồng PTY/menu; `ship` đa CPU (4 lựa chọn CPU, tiến độ trực tiếp, `Ctrl-C` huỷ sạch, lưu `~/ship/` của user dưới `sudo`, kiểm tra tên tệp, tái dùng base offline, `rm` container chưa `start`, lọc đệ quy `apk info -q -R`, giữ DB gói đích sạch, tự cài lại gói native khi `unpack`). |
