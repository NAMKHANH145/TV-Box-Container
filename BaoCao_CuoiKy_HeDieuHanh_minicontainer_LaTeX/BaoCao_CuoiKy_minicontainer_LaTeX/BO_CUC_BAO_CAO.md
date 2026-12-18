# Bố cục báo cáo cuối kỳ — minicontainer (v2.4.0)

49 trang (bản sau phản biện: thêm mục Cơ sở lý thuyết ở Chương 1 và mục Độ tin cậy của đánh giá ở Chương 4). Biên dịch bằng XeLaTeX (`xelatex main.tex`, chạy 2–3 lần), hoặc bằng pdfLaTeX trên Overleaf.

## Mạch chính

Mỗi chương trả lời một câu hỏi, và kết quả của chương trước là đầu vào của chương sau:

| Chương | Câu hỏi | Đầu ra chuyển sang chương sau |
|---|---|---|
| 1. Tổng quan | Vì sao cần làm? | Vấn đề, mục tiêu, 2 câu hỏi nghiên cứu |
| 2. Khảo sát | Vấn đề lớn đến đâu? | 7 yêu cầu thiết kế (Bảng 2.5) |
| 3. Kiến trúc và thiết kế hệ thống | Làm như thế nào? | Mỗi mục ghi rõ đáp ứng yêu cầu nào (Bảng 3.1) |
| 4. Kết quả và đánh giá | Làm được đến đâu? | Bảng 4.3 đối chiếu số đo với từng yêu cầu |
| 5. Kết luận | Rút ra được gì? | Trả lời 2 câu hỏi nghiên cứu, hạn chế, hướng phát triển |

Mỗi chương mở đầu bằng một đoạn nêu câu hỏi của chương, và kết thúc bằng khung "Tóm tắt chương" dẫn sang chương sau.

## Chi tiết

**Phần đầu:** bìa · Lời nói đầu (có hướng dẫn đọc) · Tóm tắt 1 trang · mục lục · danh mục hình, bảng, từ viết tắt.

**Chương 1 — Tổng quan:** bối cảnh → cơ sở lý thuyết (container dưới góc độ hệ điều hành, namespace, user namespace và capabilities, cgroup v2, seccomp-BPF, image OCI) → vấn đề → ý tưởng giải pháp và 4 nguyên tắc → phạm vi → mục tiêu và câu hỏi nghiên cứu → phương pháp → bố cục báo cáo (Hình 1.4).

**Chương 2 — Khảo sát:** thiết bị S905W → chi phí của Docker (213 MB, 2,076 s) → các giải pháp sẵn có → "có cần image không?" (so sánh thư mục rootfs với image) → 7 yêu cầu thiết kế.

**Chương 3 — Kiến trúc và thiết kế hệ thống:** kiến trúc 4 tầng → luồng một lần `run` (tiến trình cha / tiến trình con, 10 bước, thứ tự quan trọng) → cô lập → bảo vệ 4 lớp → tài nguyên → mạng → vòng đời không dịch vụ nền → image → `ship` sang CPU khác → giao diện người dùng.

**Chương 4 — Kết quả và đánh giá:** (không trình bày quá trình thực hiện) sản phẩm khi chạy thực tế (demo) → máy thử nghiệm và cách đo → **bảng đối chiếu với 7 yêu cầu (đặt trước)** → hiệu năng so với Docker → giới hạn tài nguyên → kiểm thử trên 6 máy → độ bền → ứng dụng nặng chạy trên CPU khác → độ tin cậy và giới hạn của đánh giá → khó khăn và bài học.

**Chương 5 — Kết luận:** trả lời 2 câu hỏi nghiên cứu → liên hệ kiến thức Hệ điều hành (Bảng 5.1) → hạn chế và hướng phát triển → tổng kết.

## Nguồn số liệu

Mọi con số đều lấy từ `progress/VERIFICATION_LOG.md`, `README.md` và `CHANGELOG.md` trên nhánh `main` (v2.4.0), cùng các log chạy trên Mac/WSL. Báo cáo không dùng số ước lượng.
