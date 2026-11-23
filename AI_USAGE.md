# Nhật ký sử dụng AI

Mỗi người tự ghi ngay sau mỗi lần dùng AI, theo đúng mẫu của đề (mục B.2).

## Lịch sử

### 1
- Thời gian: 09/11/2026
- Người sử dụng: Người 1 – Phạm Minh Tuấn
- Công cụ/mô hình: Claude Code (Claude Opus 5.5)
- Mục đích: đọc đề và báo cáo tham khảo; lập kế hoạch phân công, quy ước giao nhận, toolchain, ma trận thí nghiệm và lịch làm việc.
- Prompt hoặc tóm tắt prompt: "Đọc các file trong folder; dựa vào yêu cầu đề và báo cáo tham khảo, chia việc cho 3 người, xuất file md; chốt máy đo, toolchain, ma trận thí nghiệm; thiết kế mốc kiểm tra theo tuần."
- Kết quả: file `PHAN_CONG_NHOM_CHU_DE_12.md`.
- Phần đã sử dụng: ___
- Chỉnh sửa của nhóm: ___
- Kiểm chứng: đối chiếu với từng yêu cầu ở mục B, B.1, B.2 của đề.
- Commit/issue liên quan: ___

### 2
- Thời gian: 23/11/2026
- Người sử dụng: Người 1 – Phạm Minh Tuấn
- Công cụ/mô hình: Claude Code (Claude Opus 5.5)
- Mục đích: tạo khung repo (`common.hpp`, `build.sh`, các header giao diện) và code tích vô hướng cùng bộ test.
- Prompt hoặc tóm tắt prompt: "Tôi là Người 1, nhóm chưa làm gì; giúp tôi làm phần việc của mình."
- Kết quả: `include/*.hpp`, `src/dot/dot.cpp`, `tests/test_dot.cpp`, `scripts/build.sh`, `scripts/run_tests.sh`, README, CONTRIBUTIONS, AI_USAGE.
- Phần đã sử dụng: ___
- Chỉnh sửa của nhóm: ___
- Kiểm chứng: build trên WSL Ubuntu 22.04 (g++ 11.4.0) bằng `bash scripts/build.sh`, rồi chạy `./bin/test_dot`: 336 pass, 0 fail. Build trên Windows (MSYS2 g++ 16.2.0) không có cảnh báo. *(Người 1 tự chạy lại và ghi xác nhận.)*
- Commit/issue liên quan: ___

<!-- Mẫu cho lần tiếp theo:
### <số thứ tự>
- Thời gian:
- Người sử dụng:
- Công cụ/mô hình:
- Mục đích:
- Prompt hoặc tóm tắt prompt:
- Kết quả:
- Phần đã sử dụng:
- Chỉnh sửa của nhóm:
- Kiểm chứng:
- Commit/issue liên quan:
-->

## Tuyên bố

Nhóm chịu trách nhiệm về tính đúng đắn, bản quyền, số liệu thực nghiệm và mọi nội dung đã nộp.
