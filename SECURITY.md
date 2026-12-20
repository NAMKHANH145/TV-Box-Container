# Chính sách bảo mật (`SECURITY.md`)

## Phiên bản được hỗ trợ

| Phiên bản | Bản vá bảo mật |
|---|---|
| `2.4.x` (hiện tại) | Có |
| `2.3.x` | Chỉ lỗi nghiêm trọng |
| Cũ hơn | Không |

## Báo cáo lỗ hổng

Vui lòng báo cáo riêng qua GitHub Security Advisories, **không** mở issue công khai:
<https://github.com/NAMKHANH145/TV-Box-Container/security/advisories/new>

Kèm theo: phiên bản (`minicontainer --version`), kernel (`uname -a`), các bước tái hiện tối giản (đã xoá mật khẩu/IP) và mức độ ảnh hưởng.

## Mô hình bảo mật

- Chương trình chạy bằng quyền `root` (không có chế độ rootless).
- Cô lập dựa trên namespaces + `chroot` + cgroup v2 + seccomp (không phải máy ảo VM).
- Không có tiến trình nền, không mở cổng nghe hay socket quản lý.
- Tệp tải từ registry và gói tar bị xem là không tin cậy: từ chối đường dẫn tuyệt đối, `..`, device node/fifo; kiểm tra SHA-256 khi tải blob.
- Không lưu IP, mật khẩu hay khoá riêng trong kho mã nguồn; dùng biến môi trường (`BOX`, `SSHPASS_FILE`, `MC_PULL_URL`).

## Giới hạn đã biết

- Cổng `< 1024` không bind được bên trong container.
- Bridge không có DNS server riêng (dùng `/etc/hosts`).
- Không giả lập CPU; container chỉ chạy trên CPU tương ứng với binary của nó.
- Hồ sơ Seccomp JSON hỗ trợ tập con tên syscall có sẵn trong mã nguồn.
