## Thay đổi chính

<!-- Mô tả ngắn vấn đề và hướng sửa. -->

## Kiểm chứng

- [ ] `cd build && make clean && make && make tools && make check` — 0 warning, `smoke-docker` + `smoke-ui` đạt
- [ ] `bash build/local-test.sh` hoặc `bash build/test.sh` (khi có thay đổi runtime)
- [ ] Số liệu mới đã cập nhật vào `progress/VERIFICATION_LOG.md`

Kết quả test:

```text
PASS=... FAIL=... SKIP=...
```

## Checklist

- [ ] Không hard-code IP, mật khẩu hay khoá riêng
- [ ] Không commit binary, thư mục `build/buildroot/`, log hay rootfs
- [ ] Đã cập nhật tài liệu liên quan (`README.md`, `GUIDE.md`, `COMPAT.md`)
- [ ] Giữ đúng thiết kế một tệp thực thi tĩnh, zero-daemon
