# Hướng dẫn đóng góp (`CONTRIBUTING.md`)

## Nguyên tắc chung

- Đọc [AGENTS.md](AGENTS.md), [README.md](README.md), [COMPAT.md](COMPAT.md) và [FINAL.md](FINAL.md) trước khi sửa mã.
- Giữ thiết kế: **một tệp thực thi tĩnh, không dịch vụ nền, không thêm thư viện phụ thuộc lúc chạy.**
- Không commit IP thật, mật khẩu, khoá riêng, binary đã build, rootfs hoặc thư mục `build/buildroot/`.

## Build & kiểm thử

```bash
cd build
make clean && make && make tools && make check   # 0 warning, smoke-docker + smoke-ui
```

Kiểm thử đầy đủ (cần `root` + cgroup v2): `bash build/local-test.sh` hoặc `bash build/test.sh` trên TV Box. Không chạy `test.sh` song song với `soak.sh`.

- Kích thước bản phát hành `musl` 4 kiến trúc phải dưới ngưỡng CI **`368,640 B` (`360 KiB`)**.
- Mọi số liệu mới phải đo thật và ghi vào [progress/VERIFICATION_LOG.md](progress/VERIFICATION_LOG.md).

## Commit & Pull Request

- Commit nhỏ, rõ ràng; stage theo tên tệp (`git add <file>`), không dùng `git add -A`.
- Không force-push `main`.
- Báo cáo rõ lệnh đã chạy và kết quả test khi thay đổi hành vi người dùng.
- Báo lỗi bảo mật riêng theo [SECURITY.md](SECURITY.md).
