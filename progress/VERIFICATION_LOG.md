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

## 2026-12-19 — branch `fix/ship-on-dinh` (từ `main` 5606fd4; sandbox x86_64, chưa chạy trên thiết bị)

- **Máy đo:** như mục 2026-12-18 (sandbox x86_64, cgroup lai → bản build chỉ để thử bỏ qua ghi controller,
  không commit). Docker Hub bị chặn ở sandbox nên variant `aarch64` luôn bị `skipping` (đúng hành vi khi mất mạng).
- **Build:** `make` (glibc static), 0 warning.
- **Tái hiện trên `main` 5606fd4 bằng PTY** (container đang chạy, 40–200 MB file riêng, Ship → Pack):
  - output của `ship` chỉ hiện một lần khi xong (stdout vào pipe bị đệm) → màn hình đứng ở `Packing ...`;
  - Ctrl-C thoát luôn menu, để lại `demo.tar.gz.part` (55 MB) và `/var/tmp/mc-ship-*`;
  - phím gõ trong lúc chờ bị in ra màn hình (`^[^[1`, `^[[B`);
  - không tái hiện được việc container tự dừng: 3 lần pack (có cả Ctrl-C và gõ phím lung tung) container vẫn `RUNNING`.
- **Bản sửa, cùng kịch bản PTY:** các bước hiện ở giây 6, 7, 13 thay vì chỉ ở cuối; phím gõ không hiện và không bị
  chạy lại; Ctrl-C → `Packing cancelled`, menu còn, 0 `.part`, 0 thư mục tạm; container vẫn `RUNNING`.
  Giả lập `sudo` (`SUDO_UID` của user `tuser`): file vào `/home/tuser/ship/demo.tar.gz`, chủ `tuser`.
  Vòng đủ Pack → Look inside → Unpack (`demo-1`, STOPPED) → `start` → `RUNNING`, file riêng còn nguyên.
- **`smoke-ui.sh`:** **34 PASS / 0 FAIL / 0 SKIP** (2 bài mới). Chạy 2 bài mới với `main` 5606fd4: cả hai FAIL.
- **`smoke-docker.sh`:** **23 PASS / 0 FAIL**.
- **`local-test.sh` (bản build thử):** bản sửa và `main` 5606fd4 giống hệt từng dòng: `PASS=144 FAIL=7 SKIP=15`
  (7 FAIL là các bài cần controller cgroup v2) → không có hồi quy.
- **Còn phải làm trên TV Box / laptop Khánh:** pack `x86_64 + aarch64` có mạng thật, `test.sh`, `smoke-ui.sh`.

### 2026-12-19 (tiếp) — test theo luồng người dùng bằng PTY + giả lập màn hình

- **Cách đo:** driver Python mở menu trong pty 24×80, giả lập màn hình bằng `pyte` (có thêm alt-screen `?1049`
  như xterm), bấm phím theo kịch bản và chụp màn hình sau mỗi bước. Image Alpine 3.19.9 thật (minirootfs lấy
  từ `github.com/alpinelinux/docker-alpine`, nạp bằng `pull --offline`); container chạy thật bằng bản build
  thử (bỏ ghi controller cgroup). `apk add` không có mạng (dl-cdn bị chặn ở sandbox).
- **Lỗi tìm được trên `main` 5606fd4 (+ commit Ship trước):** tiêu đề bị cuộn mất; form biến mất khi sửa ô;
  Esc sau Logs về danh sách; con trỏ Images rò sang Doctor; Stop container mặc định mất 3,1 s không báo gì;
  sau Stop menu vẫn báo RUNNING (zombie do subreaper); xoá container cuối tự mở Create; Copy báo
  `(it printed nothing)`; Install packages in câu lệnh `chroot`; tên mặc định trùng bị đổi sau khi Create.
- **SIGHUP:** container `sh -c 'sleep 3600; echo app-exited'` chạy `run -d` từ một session leader trên pty
  (giống menu dưới `sudo`), rồi session đó thoát: `main` gốc → **STOPPED**, log `Hangup` + `app-exited`;
  bản sửa → **RUNNING**, log trống. Tạo qua menu rồi thoát menu: `main` gốc log `Hangup`, bản sửa không.
  (Dựng bằng `script -qec` không tái hiện được nên chưa đưa vào `test.sh`.)
- **Luồng dài sau khi sửa (một mạch, không lỗi):** Create → shell → exit → Create lần 2 (form hiện sẵn
  `hup4-1`) → Containers → Restart → Ship pack → Unpack → Start & enter bản giải nén (`/etc/alpine-release`
  = `3.19.9`) → exit về Actions → Remove → Quit. Stop: 0,02 s, Actions hiện STOPPED ngay.
- **`smoke-ui.sh`:** **35 PASS / 0 FAIL / 0 SKIP** (root, chạy 3 lần liền đều vậy); non-root (uid 65534)
  **34 PASS / 0 FAIL / 1 SKIP**. Bài luồng mới FAIL trên `main` 5606fd4 (`restores=2 actions=1`).
- **`smoke-docker.sh`:** **23 PASS / 0 FAIL**.
- **`local-test.sh` (bản build thử):** bản sửa và `main` 5606fd4 giống hệt từng dòng, `PASS=144 FAIL=7 SKIP=15`.

- **Sửa test (2026-12-19 tối):** trên máy WSL của Tuấn, `sudo make check` → `smoke-ui` 34/1 (`menu pty ship pack`):
  biến `SUDO_*` của người gõ `sudo` lọt vào test nên Ship lưu vào `~/ship` thật của họ thay vì HOME của test
  (để lại `bundle.tar.gz` 929 B). `smoke-ui.sh` giờ bỏ `SUDO_*` ở đầu. Sandbox: giả lập `sudo` 35/0/0,
  root 35/0/0, uid 65534 34/0/1, không còn file sót.

### 2026-12-20 — test đầy đủ: ba loại chip, Ship qua lại, vận hành (sandbox x86_64 + qemu-user, chưa chạy trên thiết bị)

- **Cách dựng:**
  - binary aarch64 và armv7l build bằng `zig cc` (musl, static), chạy qua qemu-user (binfmt `F`);
  - registry HTTPS tự dựng trên `localhost:5443`, xác thực token như Docker Hub, chứa Alpine 3.19.9 thật cho
    amd64 / arm64 / arm v7 (minirootfs từ `github.com/alpinelinux/docker-alpine`);
  - qemu-user không tạo được namespace (`clone: Invalid argument`), nên các bước theo CPU (pull, pack, unpack,
    inspect) chạy bằng chính binary của CPU đó, còn khởi động container dùng binary x86_64 bản thử (bỏ chặn
    rootfs khác CPU bằng `MC_TEST_ALLOW_FOREIGN`, chỉ có ở bản thử), chương trình bên trong chạy qua binfmt.
- **Build:** x86_64 / aarch64 / armv7l với `-Wall -Wextra`: 0 warning sau khi sửa 2 chỗ clang chỉ ra
  (`wizard.c` tràn 32-bit, `bridge.c` khai báo sau nhãn). gcc (glibc static): 0 warning.
- **Smoke trên cả ba CPU:** `smoke-ui` **35/0/0**, `smoke-docker` **23/0** cho mỗi CPU.
- **Ma trận Ship (25/25):** pull chọn đúng arm64 / amd64 / arm v7; Mac (aarch64) pack 3 bản → PC (x86_64)
  unpack, chạy `x86_64`, thấy ghi chú và file 3 MB đúng sha256, ghi thêm dòng → pack 2 bản → Mac unpack cạnh
  bản gốc, chạy `aarch64`, đủ 2 dòng, bản gốc không đổi; TV Box (armv7l) unpack file 3 bản, chạy `armv7l`;
  từ chối file không có armv7l (nêu các CPU có trong file, không tạo gì); file cắt cụt bị từ chối, không
  container dở; unpack lần nữa ra tên mới; xoá container chưa start; không sót thư mục tạm; mọi container xoá được.
- **Tình huống xấu:** variant bị sửa → `sha256 mismatch`, không tạo container; registry tắt + base đã có →
  vẫn 2 bản (`from the local copy`); registry tắt + chưa có base → bỏ aarch64 có lý do, vẫn đóng x86_64;
  `--arch=sparc` → từ chối, không sót gì; thư mục đích không tồn tại → `cannot write`; container đã dừng vẫn pack.
- **Wrapper Mac (`minicontainer-mac`) với `limactl` giả (máy ảo = chính máy này):** `-o ~/Desktop/...`,
  `-o` tương đối, `--inspect`, `--unpack` file ngoài home đều đúng, thư mục trung chuyển sạch.
  Chưa kiểm: Lima thật, bash 3.2 của macOS.
- **Menu ở 60×20 và 120×40:** tiêu đề luôn hiện, không dòng nào tràn khung.
- **`local-test.sh` (bản thử x86_64):** `PASS=148 FAIL=7 SKIP=15` (TONG 170). So với `main` 5606fd4 (144/7/15)
  chỉ khác 4 bài mới, đều PASS; 7 FAIL là các bài cần controller cgroup, giống hệt `main`.
- **Không kiểm được ở đây:** `apk add` / cài gói và phát lại gói khi ship (không có mạng tới dl-cdn), Lima thật
  trên Mac, TV Box thật.
- **Trên máy WSL của Tuấn (bản `6ab3934`):** `smoke-docker` 23/0, `smoke-ui` 35/0/0, `local-test`
  `PASS=168 FAIL=0 SKIP=3`. Khi thử Ship trong menu: tên file `x86_64 + aarch64` được nhận → sửa (kiểm tên,
  hỏi lại). Sau sửa: `smoke-ui` **36/0/0** (thêm bài tên sai; FAIL trên bản trước), uid 65534 35/0/1,
  aarch64 và armv7l (qemu-user) 36/0/0 và `smoke-docker` 23/0; 0 warning trên ba CPU.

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
