# Danh mục image (`catalog/apps.json`)

`apps.json` là danh sách image khởi đầu hiển thị ở mục **Images → Browse the catalog** (và trong `setup`/`wizard`). Gồm 16 image chia theo 5 nhóm (`base`, `web`, `iot`, `data`, `dev`).

```json
{
  "version": 2,
  "updated": "2026-12-15",
  "apps": [
    {
      "name": "Alpine shell",
      "group": "base",
      "image": "alpine:3.19",
      "arch": "all",
      "size": "~3 MB",
      "ram": "32M",
      "desc": "a 3 MB Linux with a shell; the smallest thing that runs a command"
    }
  ]
}
```

| Khoá | Ý nghĩa |
|---|---|
| `name` | Tên ngắn hiển thị trong menu |
| `group` | Nhóm lọc bằng phím `left`/`right` (`base`, `web`, `iot`, `data`, `dev`) |
| `image` | Tham chiếu truyền thẳng cho lệnh `pull` |
| `arch` | Ghi chú kiến trúc (`all` hoặc tên CPU) |
| `size` | Dung lượng tham khảo trên đĩa |
| `ram` | Gợi ý mặc định cho cờ `--ram` (vd `32M`, `256M`) |
| `desc` | Mô tả ngắn một câu |

Quy tắc nạp:
- Tải một lần từ nhánh `main` của kho mã nguồn và lưu cache tại `/var/lib/minicontainer/catalog.json` (hoặc `~/.cache/minicontainer/catalog.json`) để dùng offline.
- Đổi nguồn bằng `MC_CATALOG_URL=<url>` hoặc dùng tệp cục bộ bằng `MC_CATALOG_FILE=<path>`.
- Mục thiếu `image` sẽ bị bỏ qua; dữ liệu danh mục chỉ dùng làm tham số cho `pull`, không thực thi lệnh.
