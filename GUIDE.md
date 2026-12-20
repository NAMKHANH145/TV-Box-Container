# GUIDE.md — Hướng dẫn sử dụng `minicontainer` (`v2.5.0`)

Hướng dẫn ngắn gọn cho người dùng và người triển khai: cài đặt, menu TUI, các lệnh CLI chính, mạng, `ship` đa CPU, kiểm thử và xử lý sự cố. Kiến trúc nội bộ xem [FINAL.md](FINAL.md).

Mọi lệnh tạo/chạy container trên máy đích đều cần `root` (`sudo`). Khi không có quyền root, chương trình dừng ngay và in lại đúng lệnh với `sudo`.

---

## 1. Bắt đầu nhanh (3 lệnh)

```bash
sudo minicontainer check     # Kiểm tra điều kiện máy; thiếu gì có dòng "fix:" chỉ cách sửa
sudo minicontainer setup     # Ghi cấu hình mặc định (/etc/minicontainer/ui.conf) và gợi ý tải image
sudo minicontainer           # Mở menu toàn màn hình
```

- **Menu chính** (phím `↑↓` hoặc `j/k`, `Enter` chọn, `1-8`/`0` phím tắt, `q`/`Esc` quay lại):
  `1 Containers`, `2 Create a container`, `3 Images`, `4 Settings`, `5 Doctor`, `6 Ship`, `7 Update`, `8 Help`, `0 Quit`.
- **Luồng thường dùng:** `2 Create a container` → chọn image (từ danh mục 16 app hoặc kho cục bộ) → `Create` → vào thẳng shell tại `/app` (thư mục làm việc ghi được mặc định). Gõ `exit` hoặc `Ctrl-D` để quay ra, container **vẫn chạy** (kể cả khi bạn thoát menu hoặc đóng terminal, vì container chạy nền đã tách session qua `setsid()`). Vào lại qua `1 Containers` → `s`.
- **Không có TTY** (pipe, script, CI): menu không mở, chỉ in hướng dẫn và thoát với mã `1`.

---

## 2. Yêu cầu & Build

### Yêu cầu môi trường

- **Máy đích:** Linux `aarch64` / `x86_64` (khuyến nghị), kernel ≥ 5.0, **cgroup v2**, bật user namespaces, quyền `root`.
- **Công cụ tuỳ chọn:** `ip` + `iptables` (cho `--net=bridge`), `curl` (cho `pull`). Không cần `gcc`, `Docker`, `runc` hay thư viện động.

### Build từ mã nguồn

```bash
cd build
make                 # Tự chọn toolchain: Buildroot musl -> musl-gcc -> cc
make check           # Chạy smoke-docker + smoke-ui (không cần root)
make tools           # Build bomb + breakout để chạy test.sh
sudo make install    # Cài vào /usr/local/bin/minicontainer (đổi qua PREFIX= / DESTDIR=)
```

Build giống CI (4 kiến trúc `musl` tĩnh, ngưỡng gate **368,640 B = 360 KiB**):

```bash
docker run --rm -v "$PWD":/io -w /io/build muslcc/x86_64:aarch64-linux-musl \
  sh -c 'gcc -static -Os -Wall -ffunction-sections -fdata-sections -Wl,--gc-sections \
         -o minicontainer src/*.c && strip -s minicontainer'
```

*(Thay tag bằng `x86_64-linux-musl`, `armv7l-linux-musleabihf` hoặc `riscv64-linux-musl`; riêng `riscv64` thêm `-no-pie`.)*

---

## 3. Deploy lên TV Box

Không hard-code IP hoặc mật khẩu trong repo. Truyền qua biến môi trường:

```bash
cd build
make deploy BOX=<IP_BOX> SSHPASS_FILE=/path/to/passfile
```

Hoặc copy thủ công (nếu file đang chạy bị `Text file busy`, copy sang `/tmp/` rồi `mv -f`):

```bash
scp build/minicontainer root@<IP_BOX>:/tmp/minicontainer.new
ssh root@<IP_BOX> 'chmod +x /tmp/minicontainer.new && mv -f /tmp/minicontainer.new /usr/local/bin/minicontainer'
```

Asset tải từ GitHub Release có thể mất bit thực thi → nhớ chạy `chmod +x`.

---

## 4. Các lệnh CLI chính

### 4.1. `wizard` — hỏi đáp 7 bước

```bash
sudo minicontainer wizard
```

Chọn lần lượt image, tên, RAM, CPU, mạng (kèm cổng nếu `bridge`), volume và lệnh. Nhấn Enter để nhận mặc định; cuối cùng in lại lệnh `run` tương đương và hỏi chạy ngay.

### 4.2. `run` — chạy container

```bash
# Chạy nền với giới hạn tài nguyên và mở cổng
sudo minicontainer run -d --name web --image=alpine-3.19 \
  --ram=64M --cpu=50 --pids=64 --net=bridge -p 8080:8080 sleep 3600

# Chạy một lệnh rồi tự xoá
sudo minicontainer run --rm --image=alpine-3.19 /bin/sh -c 'uname -m'
```

| Cờ | Ý nghĩa |
|---|---|
| `--image=NAME` / `--rootfs=DIR` | Chọn image trong kho hoặc thư mục rootfs trực tiếp |
| `--name=ID` | Tên container (trùng sẽ tự thêm `-1`, `-2`...) |
| `-d`, `--detach` | Chạy nền độc lập với terminal (`setsid`), lưu state tại `/run/minicontainer/<id>/` |
| `--rm` | Tự xoá khi container kết thúc |
| `--ram=SIZE` / `-m` / `--memory` | Trần RAM cứng (`memory.max`, nhận hậu tố `K`/`M`/`G`) |
| `--cpu=N` | % của 1 nhân (`1–100`, ghi `cpu.max`) |
| `--pids=N` | Số tiến trình tối đa (`pids.max`, mặc định 64) |
| `--io=SIZE` | Băng thông đĩa (`io.max`) |
| `--disk=SIZE` | Giám sát dung lượng thư mục ở userspace (vượt sẽ bị `cgroup.kill`) |
| `--read-only` | Khoá chỉ đọc `/`, gắn tmpfs cho `/tmp`, `/run`, `/dev/shm` |
| `--net=host\|isolated\|bridge` | Chế độ mạng (mặc định `host`) |
| `-p HOST:CTR[/udp]` | Mở cổng (bắt buộc `--net=bridge`; cổng trong container ≥ 1024) |
| `-v HOST:CTR[:ro]` | Bind-mount thư mục hoặc tệp thường; `:ro` khoá chỉ đọc |
| `--device=SRC[:DST[:rwm]]` | Gắn node char/block (mọi thiết bị phải cùng host gid) |
| `--seccomp=default\|strict\|off\|FILE.json` | Bộ lọc lời gọi hệ thống |
| `--health-cmd CMD` | Lệnh kiểm tra sức khoẻ chạy trên **host** mỗi 5 s (không qua shell) |

### 4.3. Quản lý vòng đời & tương tác

```bash
sudo minicontainer ps [--json]
sudo minicontainer stats <id> [--json]
sudo minicontainer logs [-f] <id>
sudo minicontainer inspect <id>
sudo minicontainer shell <id> [cmd...]   # alias: enter; tự cd /app, exit không tắt container
sudo minicontainer exec <id> <cmd...>
sudo minicontainer cp <id>:/path ./local # hoặc chiều ngược lại
sudo minicontainer stop [--timeout N] <id>...
sudo minicontainer start <id>...
sudo minicontainer restart <id>...
sudo minicontainer rm [-f] <id>...
```

- **Workspace `/app`:** tự tạo (`0755`, chủ `65534:65534`) khi không bật `--read-only`. Thư mục hệ thống (`/`, `/home`, `/etc`, `/usr`) vẫn chỉ đọc đối với UID `65534`.
- **Cài thêm gói hệ thống (`apk`/`apt`):** mở menu → `1 Containers` → chọn container → `Actions` → `Install packages (apk / apt)`. Runtime cài ở phía host qua `chroot`, đồng thời ghi lại `packages` và `Dockerfile` để tái tạo đúng gói khi chuyển sang CPU khác.

### 4.4. Image, build & dọn dẹp

```bash
sudo minicontainer pull alpine:3.19                    # Tải từ registry (có kiểm tra SHA-256, resume)
sudo minicontainer pull base --url=/srv/rootfs --dest=/opt/rootfs --sha256=<sum>
sudo minicontainer images
sudo minicontainer build -t app:1 ./dir
sudo minicontainer rmi <name>
sudo minicontainer gc [--dry-run] [--all]              # --all xoá thêm build-cache
```

### 4.5. Lớp dịch `docker run`

```bash
sudo minicontainer docker run --rm --cpus=0.5 -m 64M alpine:3.19 echo ok
minicontainer docker run --dry-run -p 8080:8080 --net=bridge alpine:3.19 /bin/sh
```

Hỗ trợ tập con cờ phổ biến và báo lỗi rõ với cờ chưa hỗ trợ. Không chạy Docker daemon.

---

## 5. Mạng (`--net`)

| Chế độ | Hành vi |
|---|---|
| `host` | Dùng chung mạng của máy chủ (độ trễ thấp nhất) |
| `isolated` | Namespace mạng riêng, tự bật `lo`, không ra ngoài |
| `bridge` | Tạo `mcbr0` (`10.88.0.1/16`), nối `veth`, bật NAT ra ngoài và ghi `/etc/hosts` giữa các container |

- `-p HOST:CONTAINER` chỉ dùng được với `--net=bridge`.
- Cổng `< 1024` không bind được bên trong container (dùng `8080+`).
- Bridge không có DNS server riêng; tên container phân giải qua `/etc/hosts`.

---

## 6. Đóng gói chuyển máy (`ship`)

```bash
# Đóng gói cho nhiều kiến trúc CPU (không giả lập)
sudo minicontainer ship --container app --arch=x86_64,aarch64 -o ~/ship/app.tar.gz

# Xem nội dung gói
sudo minicontainer ship --inspect ~/ship/app.tar.gz

# Giải nén trên máy đích (tự chọn đúng CPU, tự cài lại gói apk/apt nếu có recipe)
sudo minicontainer ship --unpack ~/ship/app.tar.gz
sudo minicontainer start app
```

- Trong menu `6 Ship` có sẵn lựa chọn 4 CPU (`x86_64`, `aarch64`, `armv7l`, `riscv64`), `x86_64 + aarch64` và danh sách tuỳ chỉnh.
- Khi mở menu bằng `sudo`, gói được lưu vào `~/ship/` của chính người gọi `sudo` (đọc từ `SUDO_UID`), không bị ẩn trong `/root/ship/`. Tên tệp chỉ nhận chữ, số, `-`, `_`, `.` (nhập sai sẽ báo và hỏi lại).
- Tiến độ đóng gói hiển thị trực tiếp theo từng bước; nhấn `Ctrl-C` chỉ huỷ lần đóng gói (dọn sạch `.part` và thư mục tạm), không thoát menu. Base image đã tải cho CPU khác được tái sử dụng tại `/var/tmp/mc-base-<cpu>` khi chạy offline.
- Tệp trong `/tmp` là vùng tạm và không được đóng gói (runtime in cảnh báo nếu `/tmp` có tệp — hãy lưu tệp dự án trong `/app`).
- Gói Python có mã máy (`numpy`, `torch`, `onnxruntime`...) được `shipwheel.c` tự tải wheel đúng libc/CPU đích; gói hệ thống (`apk`/`apt`) được lọc đệ quy, giữ sạch DB gói đích và tự cài lại native lúc `unpack`.

---

## 7. Kiểm thử & benchmark

```bash
# Không cần root (chạy trên máy build)
cd build && make check

# Đầy đủ (cần root + cgroup v2)
bash build/local-test.sh
bash build/test.sh                                      # Trên TV Box
MC=/usr/local/bin/minicontainer ROOTFS=/opt/rootfs IMAGE=alpine-3.19 bash build/test-compat.sh
bash build/soak.sh                                      # Kiểm tra rò rỉ theo chu kỳ (không chạy song song test.sh)
bash build/bench.sh                                     # Đo độ trễ P50/P95/P99
```

---

## 8. Xử lý sự cố nhanh

| Triệu chứng | Nguyên nhân & cách sửa |
|---|---|
| `needs root` / không tạo được container | Chạy lại với `sudo minicontainer ...` |
| `Permission denied` khi truy cập rootfs | Thư mục cha thiếu bit `o+x` (`chmod o+x <dir>`) để UID `65534` đi qua |
| `cgroup.subtree_control` lỗi | Máy dùng cgroup v1 hoặc thiếu controller; kiểm tra `minicontainer check` |
| `mkdir: Permission denied` trong `/home` hoặc `/` | Thư mục hệ thống chỉ đọc với UID `65534`; hãy làm việc trong `/app`, `/tmp` hoặc mount `-v` |
| `bind: Permission denied` cổng 80 | Cổng `< 1024` không bind được trong container; nghe ở `8080` rồi map `-p 80:8080` |
| `initgroups: EPERM` (`nginx`, `mosquitto`) | Image tự hạ quyền; đặt `user root` trong cấu hình bên trong container |
| `-p` báo cần `--net=bridge` | Thêm `--net=bridge` |
| `this rootfs is aarch64, this machine is x86_64` | Không có giả lập CPU; dùng `ship --container <id> --arch=<cpu>` |
| Binary tải từ release không chạy | Thiếu bit thực thi: `chmod +x minicontainer-*` |
| Gặp lỗi `Text file busy` khi `scp` | Upload vào `/tmp/minicontainer.new` rồi `mv -f` đè lên `/usr/local/bin/minicontainer` |
| Ổ đĩa đầy trên TV Box | Chạy `sudo minicontainer gc --all` và `sudo minicontainer rmi <image>` |

---

## 9. Gỡ cài đặt

```bash
sudo minicontainer stop <id> && sudo minicontainer rm -f <id>
sudo rm -f /usr/local/bin/minicontainer
sudo rm -rf /run/minicontainer
```
