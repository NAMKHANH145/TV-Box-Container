# VERIFICATION_LOG — Bằng chứng kiểm chứng `minicontainer`

> Nguyên tắc: mọi số liệu dưới đây đều đo trực tiếp trên phần cứng/môi trường ghi kèm; không hard-code IP/mật khẩu.

## Tóm tắt lịch sử (`v1.4.0` → `v2.3.4`, chi tiết xem `git log` / `progress/HISTORY.md`)

| Phiên bản / Mốc | Môi trường | Kích thước musl aarch64 | Kết quả đo nổi bật |
|---|---|---|---|
| `v1.4.0 – v1.5.2` | S905W (`6.18.38-meson64`) | ~149 KB (Buildroot) | `test.sh` 74/74 → 84/84; p50 `64 ms` vs Docker `1641 ms` |
| `v2.0.0 – v2.1.0` | S905W + CI `x86_64` | ~290 KB | OCI pull/build/bridge/NAT/seccomp JSON; `local-test` 186/0/10 |
| `v2.2.0` (2026-12-06) | S905W + Laptop | 329.584 B (`muslcc` 313.264 B) | `test.sh` **203/0/1**, `test-compat.sh` **14/0/0**, `run /bin/true` **58–68 ms** (Docker 1770 ms), chạy chung với Docker |
| `v2.3.0 – v2.3.4` | S905W + Laptop | 337.864 B (`muslcc`) | `shell`/`Enter it`, `ship --container` multi-arch, `test.sh` **201/0/1** (2.3.3) / **205/0/1** (2.3.4) |
| `herychu` (2026-12-13) | CI + Mac Lima VM | 362.424 B (`muslcc`) | CI 4 arch + `local-test` xanh (`49132186431`); `TEST_HEAVY` pack **8/8** trên Mac ARM VM (chưa verify x86_64) |
| `toi-gian` (2026-12-13) | Sandbox + Fork CI (`48964947131`) | 309.176 B (`muslcc`) | `local-test` 159/0/4 (Ubuntu) / 160/0/3 (Mac VM); chưa chạy TV Box |

---

## `v2.4.0` — Slim-First (2026-12-16)

### 1. Build & Kích thước (`build/src`: 32 file `.c` / 27 non-strict, 5 `.h`, 18.534 LOC / 14.849 non-strict)

| Toolchain / Arch | Size | sha256 (16 hex đầu) | Gate / Ghi chú |
|---|---|---|---|
| `muslcc aarch64-linux-musl` | **325 560 B** | `f5d4f2f8da535ddd` | Dưới gate `368 640 B` **43 080 B** |
| `muslcc x86_64-linux-musl` | **300 968 B** | `4e125fe2e35b500c` | Dưới gate `368 640 B` **67 672 B** |
| `muslcc armv7l-linux-musleabihf` | **316 916 B** | `e80ac9efd9704e45` | |
| `muslcc riscv64-linux-musl` | **309 408 B** | `395f35da9b0c435b` | |
| `buildroot local aarch64` | 350 072 B | — | 0 warning (tham chiếu local, không dùng cho gate CI) |
| `host gcc 11.4 x86_64 glibc` | 1 268 096 B | — | 0 warning |

### 2. Laptop `x86_64` (Ubuntu 22.04 host `6.8.0-124-generic` + container privileged `ubuntu:24.04`)

| Bộ test | Kết quả | Chi tiết |
|---|---|---|
| `smoke-docker.sh` / `smoke-ui.sh` | **23/0** · **30/0/0** | Binary `mc-x86_64-musl`; gồm catalog v2 lọc nhóm & `setup` pty |
| `install.sh` smoke + `qemu-aarch64-static` | **PASS** | `version --json` khớp `MC_VERSION` |
| `local-test.sh` (Ubuntu 24.04 privileged) | **163 PASS / 0 FAIL / 4 SKIP / 167** | Cả 2 case `--seccomp=strict` PASS; `mount leak=0`; T7 `20 ms` |
| `test-compat.sh` (Ubuntu 24.04 privileged) | **13 PASS / 0 FAIL / 1 SKIP** | `IMAGE=alpine-3.19`; chỉ skip `IR_ROOTFS` |
| `bench.sh` (`BR=/tmp/br`, 1000 lượt) | **P50=3ms P95=5ms P99=6ms** | `B1` avg `2381 us`, idle RSS `0 KB`, churn 100 chu kỳ `0 failed` (`Remaining cgroups: 1` trong Docker) |
| `ship` multi-CPU ELF + `valid_arch()` + bundle compat | **PASS** | `dualapp:1`: từng variant giữ đúng binary CPU; `--arch=badarch` bị từ chối; `main` (2.3.4) ↔ `2.4.0` PASS |

### 3. `TEST_HEAVY` trên Laptop `x86_64` (pack `x86_64,aarch64` + verify `x86_64`)

| Task | Pack (`x86_64,aarch64`) | Bundle | Verify `x86_64` | `elf_native` / `elf_foreign` | Peak RAM |
|---|---|---|---|---|---|
| `01_sklearn` | **PASS** (`numpy 2.5.5`, `scikit-learn 1.10.0`, `scipy 1.18.1` aarch64) | 226 MiB | **PASS** (`acc=0.9345`) | 946 / 0 | 110 MiB |
| `02_pytorch` | **PASS** (`MarkupSafe 3.0.3`, `torch 2.15.0+cpu` aarch64) | 520 MiB | **PASS** (`acc=0.945`) | 908 / 0 | 147 MiB |
| `04_onnxruntime` | **PASS** (5 wheel aarch64) | 194 MiB | **PASS** (`agreement=1.0`) | 772 / 0 | 35 MiB |
| `05_node` | **PASS** (`node v22.24.0`) | 150 MiB | **PASS** (`same_sha: true`) | 696 / 0 | 14 MiB |
| `06_go_multiarch` | **PASS** (`x86_64` & `aarch64` tách sạch) | 150 MiB | **PASS** (`other_cpu_binaries_left: ""`) | 40 / 0 | 5 MiB |
| `07_go_single` | **PASS** (`aarch64` bị từ chối đúng) | 148 MiB | **PASS** (`x86_64` chạy đúng) | 40 / 0 | 5 MiB |
| `08_java` | **PASS** (`temurin 21.0.13.1`) | 419 MiB | **PASS** (`MATCH`) | 975 / 0 | 53 MiB |

Kiểm tra `.so` trong variant `aarch64`: `01_sklearn` **198/198** `aarch64`, `02_pytorch` **17/17** `aarch64`. Idle sau mọi lượt: `processes=0`, `cgroups=0`. (`03_tensorflow` không chạy vì TV Box giới hạn 1.8 GB RAM / 0 swap.)

### 4. Kiểm chứng phần cứng thật qua Tailscale (`<DEV1>` S905W `aarch64`, `<DEV2>` Jetson `aarch64`, `<HOMESERVER>` Fedora 44 `x86_64`)

#### 4a. `<DEV1>` (TV Box Amlogic S905W `aarch64`, kernel `6.18.38-meson64`, 1.8 GiB RAM, 0 swap)

| Bộ test | Kết quả | Chi tiết |
|---|---|---|
| `minicontainer check` | **READY** (`ok` tất cả mục bắt buộc) | `userns enabled`, `cgroup v2 cpuset cpu io memory hugetlb pids rdma` |
| `smoke-docker.sh` / `smoke-ui.sh` | **23/0** · **30/0/0** | Đủ PTY menu, catalog v2, ship pack, cross-arch, update |
| `test.sh` | **166 PASS / 0 FAIL / 1 SKIP / 167** | Skip `P3.8`; `T7 latency 76 ms`, `mount leak = 0`, `Tio 3101 ms` |
| `test-compat.sh` | **13 PASS / 0 FAIL / 1 SKIP** | `--device`, file bind, `:ro` (`mount_setattr`), gid map; skip `IR_ROOTFS` |
| `bench.sh` (`BR=/opt/rootfs`, 1000 lượt) | **P50=63ms P95=73ms P99=78ms** | `B1` avg `16399 us`, idle RSS `0 KB`, `B4 IO 5MB@1M = 5.062 s`, churn 100 `0 failed / 0 cgroups` |
| Stress `20x SIGINT (Ctrl-C)` | **PASS (`0` rò rỉ cgroup)** | `leftover_cgroups=0` (4 state dừng được dọn sạch bằng `gc`) |

#### 4b. `<HOMESERVER>` (Fedora 44 `x86_64`, kernel `7.2.9-200.fc44.x86_64`, 7.7 GiB RAM, binfmt `qemu-aarch64` có sẵn trên host)

| Bộ test | Kết quả | Chi tiết |
|---|---|---|
| `minicontainer check` | **READY** (`ok` tất cả) | `cgroup v2`, `userns`, `xattr`, `iptables`, `curl` đủ |
| `smoke-docker.sh` / `smoke-ui.sh` | **23/0** · **9/0/2** | `script` không cài trên Fedora minimal nên skip 2 bài PTY |
| `test-compat.sh` (`ROOTFS=/tmp/hs-br`) | **13 PASS / 0 FAIL / 1 SKIP** | Skip `IR_ROOTFS` |
| `bench.sh` (`BR=/tmp/hs-br`, 1000 lượt) | **P50=19ms P95=24ms P99=26ms** | `B1` avg `7032 us`, idle RSS `0 KB`, churn 100 `0 failed` |
| `20x SIGINT (Ctrl-C)` | **PASS (`0` rò rỉ)** | `leftover_cgroups=0`, `processes=0` |

#### 4c. `<DEV2>` (Jetson Nano `t210ref` `aarch64`, L4T R32.7.6, kernel `4.9.337-tegra`, Ubuntu 18.04, 3.9 GiB RAM)

| Kiểm tra | Kết quả | Chi tiết |
|---|---|---|
| `check --json` | **Từ chối đúng `COMPAT.md`** | `kernel 4.9.337-tegra`: `MISSING`, `cgroup v2`: `MISSING`, `curl`: `no`; `arch`/`userns`/`xattr`/`iptables`: `ok` |
| `smoke-docker.sh` / `smoke-ui.sh` | **23/0** · **29/1/0** | `ship pack` & `ship cross-arch` PASS sau bản vá tìm lệnh theo `PATH` (`/bin/tar` trên pre-usr-merge); chỉ fail `menu pty update` do thiếu `curl` |
| `start`/`run` (giới hạn kernel) | **Fail tường minh** | `/sys/fs/cgroup/cgroup.subtree_control: Read-only file system` |
| Khứ hồi `<DEV1> → <DEV2> → <DEV1>` | **PASS 100%** | `<DEV1>` build+pack `box2d2` (`aarch64,x86_64`) → `<DEV2>` `ship --unpack`, kiểm tra `origin.sha256` (`OK`), ghi `d2.txt` + `d2.sha256`, `ship --container` trả về → `<DEV1>` `start` + `exec` đọc trọn 2 chữ ký & `sha256sum -c` `OK` |

#### 4d. `TEST_HEAVY` ship chéo hai chiều thật giữa các máy (`0` giả lập)

1. **Chiều `x86_64` (Laptop) → `<DEV1>` (S905W `aarch64`):** `heavy.sh verify` đạt **`PASS 7 / FAIL 0`** (`01_sklearn` `acc=0.9345`, `02_pytorch` `torch 2.15.0+cpu` `agreement=1.0`, `04_onnxruntime` `1.32.0` `max_abs_diff=0.0`, `05_node` `v22.24.0` `same_sha=true`, `06_go_multiarch` `other_cpu_binaries_left=""`, `07_go_single` bị từ chối đúng, `08_java` `21.0.13.1`); container `hv01` giữ `uid_map 0 65534 1`, `pids.max=64`, `Seccomp: 2`, runtime RSS `592–596 KiB`; idle sau chạy `0` process / `0` cgroup.
2. **Chiều `<DEV1>` (S905W `aarch64`) → `<HOMESERVER>` (Fedora 44 `x86_64`):**
   - Pack trực tiếp trên `<DEV1>` (`ARCHS=x86_64,aarch64`, không Docker daemon): **`PASS 6 / FAIL 0`** (`01_sklearn` 226 MiB / peak 123 MiB, `04_onnxruntime` 194 MiB / peak 55 MiB, `05_node` 150 MiB, `06_go_multiarch` 150 MiB, `07_go_single` từ chối `x86_64` đúng, `08_java` 419 MiB).
   - Verify trực tiếp trên `<HOMESERVER>` (`x86_64`, bất chấp host có `qemu-aarch64` binfmt): **`PASS 6 / FAIL 0`**, **0 ELF ngoại lai** mọi bài (`01_sklearn` `946/0`, `04_onnxruntime` `772/0`, `05_node` `696/0`, `06_go_multiarch` `40/0`, `07_go_single` bị từ chối đúng, `08_java` `975/0`), kết quả ML/SHA256 khớp 100% (`infer_s` `0.67 s` / `0.01 s`, runtime RSS `568–576 KiB`). Idle sau dọn dẹp trên cả `<DEV1>`, `<DEV2>`, `<HOMESERVER>`: `processes=0`, `cgroups=0`.

## 2026-12-18 — branch `fix/on-dinh-demo` (chỉ sandbox x86_64, chưa chạy trên thiết bị)

- **Máy đo:** sandbox Linux x86_64, nhân 6.18.44, chạy root. Cgroup ở chế độ lai: v2 chỉ có `hugetlb`, các bộ
  điều khiển khác do v1 giữ. Vì vậy chạy container thật cần một bản build **chỉ dùng để thử**, bỏ qua việc ghi
  controller cgroup; bản này không commit.
- **Build gốc:** `make` (glibc static), 0 warning.
- **`smoke-ui.sh`:** **32 PASS / 0 FAIL / 0 SKIP**, chạy cả root lẫn non-root (uid 65534). Có 2 bài mới:
  - không còn Quick Run, phím `0` thoát;
  - non-root `run` báo `needs root` kèm lệnh `sudo`.
- **`smoke-docker.sh`:** **23 PASS / 0 FAIL**, cả root lẫn non-root.
- **`local-test.sh` với bản build thử:**
  - bản sửa: `PASS=144 FAIL=7 SKIP=15`;
  - `main` gốc build cùng cách: `PASS=144 FAIL=7 SKIP=15`;
  - 7 bài FAIL trùng nhau ở cả hai bản (pids, CPU cap, stats, memory.high, cpu.weight, bridge), đều do sandbox
    thiếu controller cgroup v2 → không có hồi quy.
- **Tái hiện lỗi "Permission denied" trên `main` gốc (bản build thử):**
  - rootfs nằm sau thư mục `0750` → `mount /dev: Permission denied`. Bản sửa in ra thư mục bị chặn và cách sửa.
  - Thư mục kho `0700` → bản sửa tự thêm `o+x` (`700 → 701`).
- **Non-root `run` trên `main` gốc:** `/sys/fs/cgroup/cgroup.subtree_control: Permission denied`. Bản sửa báo
  `needs root` và in lại lệnh với `sudo`.
- **Còn phải làm trên TV Box trước demo:** `test.sh`, `smoke-ui.sh`, tạo container qua menu với `sudo minicontainer`.

## `v2.5.0` — UX, workspace `/app` & `ship` đa CPU (2026-12-19..20)

### 1. CI 4 kiến trúc (`muslcc`, GitHub Actions run `50390755036`, commit `5606fd4`, gate `368 640 B`)

| Kiến trúc | Kích thước | Trạng thái |
|---|---|---|
| `minicontainer-linux-x86_64` | **309 160 B** | Đạt (< 360 KiB) |
| `minicontainer-linux-riscv64` | **317 616 B** | Đạt (< 360 KiB) |
| `minicontainer-linux-armv7l` | **321 012 B** | Đạt (< 360 KiB) |
| `minicontainer-linux-aarch64` | **329 656 B** | Đạt (< 360 KiB) |

### 2. Kiểm chứng triển khai & E2E chéo (`5606fd4`)

- **Smoke tests (`5606fd4`):** `smoke-docker.sh` **23 PASS / 0 FAIL**, `smoke-ui.sh` **32 PASS / 0 FAIL / 0 SKIP** (chạy ngoài sandbox vì `/var/tmp` chỉ đọc trong sandbox).
- **Laptop `x86_64` (`6.8.0-124-generic`):** cài binary CI chính thức tại `/usr/local/bin/minicontainer` (`309 160 B`); kiểm thử PTY đầy đủ các màn TUI, `Install packages` (1 lần nhấn, ghi `packages`/`Dockerfile`), `Ship -> Pack` `x86_64 + aarch64`.
- **TV Box S905W `aarch64` (`6.18.38-meson64`):** cài binary CI chính thức (`329 656 B`); `ship --unpack` gói từ laptop tự động cài lại `nano` native `aarch64` (`GNU nano, version 8.4`), `uname -m` = `aarch64`, `/app/hello.sh` tồn tại, `shell` vào thẳng `/app`.
- **`homeserver` Fedora 44 `x86_64` (`7.2.9-200.fc44.x86_64`):** cài binary CI chính thức (`309 160 B`); `minicontainer check` đạt tất cả các mục `ok`.

### 3. Kiểm chứng nhánh `fix/ship-on-dinh` (2026-12-19..20, commit `197a380..b2bd92a`)

- **PTY & SIGHUP (`pyte` 24×80, `60×20`, `120×40`):** container chạy nền gọi `setsid()` nên vẫn `RUNNING` khi thoát menu hoặc đóng terminal; `Stop` tức thì (`0,02 s`), không báo nhầm zombie; `Ctrl-C` khi pack chỉ huỷ pack (`rc=130`, 0 tệp `.part`, 0 thư mục tạm); `sudo` lưu vào `~/ship/` của user.
- **Ma trận 3 CPU (`x86_64`, `aarch64`, `armv7l` qua `zig cc` + `qemu-user` + registry local):** **25/25** ca `ship` chéo đạt, tái sử dụng base offline, từ chối tệp cắt cụt/sai hash, xoá được container giải nén chưa `start`, tên tệp chứa khoảng trắng/`+` bị chặn và hỏi lại.
- **WSL `x86_64` (`6ab3934` / `b2bd92a`):** `smoke-docker.sh` **23/0**, `smoke-ui.sh` **36/0/0** (non-root **35/0/1**), `local-test.sh` **168 PASS / 0 FAIL / 3 SKIP**; 0 warning trên cả 3 CPU (`x86_64`, `aarch64`, `armv7l`).
- **Laptop `x86_64` (`v2.5.0` sau hợp nhất `b2bd92a`, `6.8.0-124-generic`):** `smoke-docker.sh` **23/0**, `smoke-ui.sh` **35/0/1** (non-root), kiểm thử PTY thật dưới `sudo` **15/15 PASS** (container sống sau khi đóng PTY & thoát menu, từ chối tên `x86_64 + aarch64` và hỏi lại, lưu vào `~/ship/` thuộc `uid=1000`, `rm` container giải nén chưa `start`, `stop` `0.10 s`).

### 2026-12-20 — Mac thật (Apple Silicon, Lima 2.3.1, máy ảo Ubuntu aarch64, kernel 7.0.0-48)

- `minicontainer-mac setup` / `update` từ `b2bd92a`: `check` đủ 11 mục `ok`, `arch aarch64`, cgroup v2 đủ controller.
- Trong máy ảo (bản build từ repo chép sang `/tmp/tvb`): `smoke-docker` **23/0**; `local-test.sh`
  **PASS=168 FAIL=0 SKIP=3** (TONG 171, giống WSL); `smoke-ui` **34/2**: `ship cancel` và `ship sudo home` -
  menu chọn sẵn x86_64, trên aarch64 thật phải tải base x86_64 từ Docker Hub nên bài test hết giờ (file vẫn
  tạo đúng chủ 4242). Dưới qemu-user bài đó qua vì `uname -m` báo CPU máy chủ.
- Sửa: chọn sẵn CPU của máy (`<- this machine`), test dùng `--version`. Sau sửa (sandbox): x86_64 36/0/0,
  aarch64 và armv7l (qemu) 36/0/0, uid 65534 35/0/1; 0 warning. Chưa chạy lại trên Mac.


### 2026-12-24 — gọn code + ship tiếp từ máy nhận (sandbox x86_64; aarch64/armv7l qua qemu-user)

- **Kích thước:** `build/src` 19 181 → 15 535 dòng (−19 %); bỏ thêm `generate_seccomp.py` (272 dòng).
- **seccomp:** filter mới so với filter cũ (bắt `prctl`, liệt kê từng lệnh BPF) trên x86_64, aarch64, armv7l,
  riscv64, i386: default và strict cùng tập syscall, cùng hành động, cùng độ dài (vd x86_64 strict 469 lệnh,
  default 47). `local-test`: `seccomp strict: allows echo` / `blocks mount` PASS như bản cũ.
- **Build:** 0 warning với cờ của Makefile trên x86_64; 0 warning cross (zig cc) cho aarch64, armv7l, riscv64, i386.
  `-Wextra`: 36 cảnh báo `-Wformat-truncation`, đúng bằng bản `a4e6878` (không có cảnh báo mới).
- **smoke-docker / smoke-ui:** x86_64, aarch64, armv7l đều **23/0** và **36/0/0**.
- **Ma trận ship** (Mac aarch64 → PC x86_64 → Mac, TV Box armv7l): **25/25**.
- **demo03** (PC → Mac → TV Box → Mac, TV Box → PC; máy nhận không có image nền): **17/17**. Bản `a4e6878` dừng
  ở bước Mac/TV Box ship tiếp (`has no base image in the store here`), đúng như log demo03.
- **local-test (bản thử sandbox):** `PASS=127 FAIL=29 SKIP=15`; bản `a4e6878` cùng máy, cùng lúc:
  `PASS=126 FAIL=30 SKIP=15`. Danh sách FAIL giống hệt (cgroup giả của sandbox), trừ bài mới
  `ship: a received container ... ships on, offline` (FAIL ở bản cũ, PASS ở bản mới). Bản thử bỏ vòng chờ
  của `gc` cho cả hai bản, vì cgroup giả ở đây không xoá được và mỗi lượt `gc` mất khoảng 8 phút.
- **Chưa kiểm:** Lima thật trên Mac, TV Box thật, mạng thật tới Docker Hub (sandbox chặn).

### 2026-12-25 — Kiểm chứng phần cứng thật nhánh `ship-on-dinh-V2` (Laptop `x86_64` ↔ `<DEV1>` TV Box S905W `aarch64`)

- **Kích thước CI `muslcc` (ngưỡng `368 640 B` = `360 KiB`):**
  - `x86_64-linux-musl`: **309 160 B**
  - `riscv64-linux-musl`: **321 720 B**
  - `armv7l-linux-musleabihf`: **325 116 B**
  - `aarch64-linux-musl`: **333 760 B** (dưới ngưỡng 34 880 B; Buildroot local `aarch64`: 362 368 B, 0 warning)
- **Kiểm tra tập syscall `seccomp.c`:** khớp 100% **234/234** syscall `strict` và **21/21** `deny` so với 5 tệp sinh cũ trên cả 5 kiến trúc (`x86_64`, `aarch64`, `arm`, `riscv64`, `i386`).
- **Laptop `x86_64` (`6.8.0-124-generic`):** `smoke-docker.sh` **23/0**, `smoke-ui.sh` (root) **36/0/0**, `local-test.sh` **168 PASS / 0 FAIL / 4 SKIP** (`T7 latency 15 ms`, `mount leak = 0`, bài `ship` tiếp offline từ máy nhận PASS).
- **Khứ hồi TUI tương tác thật qua PTY (Laptop `x86_64` ↔ `<DEV1>` S905W `aarch64`, mạng thật tới Docker Hub):**
  1. **Laptop TUI:** tạo `demo_v2` (`alpine-3.19`), vào `/app`, ghi `/app/laptop.txt`, cài `nano` qua TUI, thoát menu container vẫn `RUNNING`; từ chối tên `x86_64 + aarch64`, hiện `x86_64 <- this machine`, đóng gói `x86_64 + aarch64` vào `~/ship/demo_v2_lap.tar.gz` (`uid=1000`, kèm `image-ref`, `packages`, `Dockerfile`).
  2. **`<DEV1>` TV Box TUI (kho image trống `0 images`):** `Ship -> Unpack` tự cài `nano 7.2` native `aarch64`; `Start` vào shell xác nhận `uname -m = aarch64`, đọc `/app/laptop.txt`, ghi `/app/tvbox.txt`; màn chọn CPU đánh dấu và chọn sẵn `2  aarch64 <- this machine`; bấm Enter đóng gói offline thành công (`packing the whole container for aarch64`); chọn `5  x86_64 + aarch64` từ kho trống tự tải `alpine:3.19` (`arm64` + `amd64`) qua `image-ref` và đóng đủ 2 biến thể (`x86_64` + `aarch64`) trong 29 giây.
  3. **Laptop TUI (kho image trống `0 images`):** `Ship -> Unpack` gói từ TV Box tự cài `nano 7.2` native `x86_64`; `Start` xác nhận `uname -m = x86_64`, tồn tại đủ `/app/laptop.txt` + `/app/tvbox.txt` + `GNU nano 7.2`; `rm -f demo_v2` xoá sạch 12/12 tệp (kể cả `image-ref`, `packages`, `Dockerfile`), `0` container ma, `0` mount rò rỉ.
