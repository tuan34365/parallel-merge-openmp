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

### 3
- Thời gian: 23/11/2026
- Người sử dụng: Người 3 – Khoa Đặng Trọng
- Công cụ/mô hình: Claude (Anthropic), giao diện Claude.ai
- Mục đích: gợi ý code bộ sinh dữ liệu theo chữ ký mục 7.2.
- Prompt hoặc tóm tắt prompt: bối cảnh đề + vai trò Người 3; viết datagen.hpp/.cpp với 3 phân phối random, nearly_sorted, dup_heavy, seed cố định, tái lập trên mọi máy, kèm test.
- Kết quả: `src/datagen/datagen.cpp`, `tests/test_datagen.cpp`, phần bổ sung trong `include/datagen.hpp`.
- Phần đã sử dụng: toàn bộ 3 file.
- Chỉnh sửa của nhóm: không sửa logic; tự đọc hiểu từng hàm. Các tham số (miền [0, 1e9), chồng lấn 1%, n/100 lần hoán đổi, dot trong [0, 1)) đưa nhóm chốt trong PR #1.
- Kiểm chứng: Windows 10, g++ 12.1 MinGW-W64, ngày 25/11 và 28/11: build -Wall -Wextra không cảnh báo, `test_datagen` ALL PASSED, dấu vân tay seed 42 khớp giá trị tính trên Linux.
- Commit/issue liên quan: 00bf27e, 45a0d1d, PR #1

### 4
- Thời gian: 23/11/2026
- Người sử dụng: Người 3 – Khoa Đặng Trọng
- Công cụ/mô hình: Claude (Anthropic), giao diện Claude.ai
- Mục đích: gợi ý code chương trình benchmark và 4 script thống kê, vẽ hình.
- Prompt hoặc tóm tắt prompt: viết bench_main.cpp theo CLI 7.3, CSV 7.4 (warm-up, ≥ 5 lần đo, kiểm tra đúng ngoài vùng đo giờ); run_all.sh cho 7 lượt 7.5c; collect_env.py, summarize.py, plot.py.
- Kết quả: `bench/*`, `data/sample/*`, `scripts/run_all.sh`, `collect_env.py`, `summarize.py`, `plot.py`.
- Phần đã sử dụng: toàn bộ.
- Chỉnh sửa của nhóm: không sửa logic; tự chạy và kiểm tra.
- Kiểm chứng (28/11, Windows): bench build không cảnh báo; merge/dot/sort ghi đúng 15 cột, mọi dòng correct = 1; tham số sai bị từ chối mã 2; `run_all.sh --quick` 7 lượt, 22 giây, 0 lỗi, 36 hình, check_report không cảnh báo; tự tính median 2 cấu hình khớp summary (M2 path nearly_sorted p=1: 1,0325 ms; D2 reduction p=4: 2,2407 ms).
- Commit/issue liên quan: PR #2, PR #3

### 5
- Thời gian: 23/11/2026
- Người sử dụng: Người 3 – Khoa Đặng Trọng
- Công cụ/mô hình: Claude (Anthropic), giao diện Claude.ai
- Mục đích: soạn khung mục 2.6 và dàn ý 2.7 (không có số liệu).
- Prompt hoặc tóm tắt prompt: đề bài, file phân công mục 7–8, bố cục báo cáo tham khảo.
- Kết quả: khung 2.6–2.7 (file riêng, chưa đưa vào báo cáo).
- Phần đã sử dụng: dàn ý, định nghĩa S, E, GB/s; số liệu để trống.
- Chỉnh sửa của nhóm: chưa.
- Kiểm chứng: sẽ đối chiếu công thức với bài giảng khi viết 2.6.
- Commit/issue liên quan: chưa có.

### 6
- Thời gian: 23/11/2026
- Người sử dụng: Người 3 – Khoa Đặng Trọng
- Công cụ/mô hình: Claude (Anthropic), giao diện Claude.ai
- Mục đích: lập kế hoạch theo ngày 23/11–14/12 cho phần Người 3.
- Prompt hoặc tóm tắt prompt: file phân công, đề bài, mốc commit 25/11.
- Kết quả: kế hoạch cá nhân (không đưa vào báo cáo).
- Phần đã sử dụng: lịch và các bước làm.
- Chỉnh sửa của nhóm: không.
- Kiểm chứng: không áp dụng.
- Commit/issue liên quan: không có.

### 7
- Thời gian: 24/11/2026
- Người sử dụng: Người 3 – Khoa Đặng Trọng
- Công cụ/mô hình: Claude (Anthropic), giao diện Claude.ai
- Mục đích: rà soát, sửa lỗi datagen/bench/script trước commit; đo độ phân giải đồng hồ.
- Prompt hoặc tóm tắt prompt: kiểm tra và sửa các phần việc trước commit đầu.
- Kết quả: bench kiểm tra --tag khớp bài, dot chỉ random, --seed đọc 64 bit; đổi đồng hồ đo sang std::chrono::steady_clock; thêm `bench/clock_resolution.cpp`, test dấu vân tay seed 42, `data/sample/`.
- Phần đã sử dụng: toàn bộ các sửa đổi trên.
- Chỉnh sửa của nhóm: không sửa thêm.
- Kiểm chứng: trên máy mình, omp_get_wtime bước nhảy ~1 ms (có lúc 50 ms), steady_clock 0,1 µs → giữ steady_clock.
- Commit/issue liên quan: 8e58685, PR #2

### 8
- Thời gian: 28/11/2026
- Người sử dụng: Người 3 – Khoa Đặng Trọng
- Công cụ/mô hình: Claude (Anthropic), giao diện Claude.ai
- Mục đích: hướng dẫn từng bước commit và mở PR; sửa datagen cho khớp file khung datagen.hpp của Người 1.
- Prompt hoặc tóm tắt prompt: "Hướng dẫn chi tiết từng bước" làm bù V3–V6.
- Kết quả: các lệnh git, mẫu mô tả PR; thêm `Dist parse_dist(const std::string&)` theo khung của N1 và test cho hàm này.
- Phần đã sử dụng: lệnh git, mô tả PR (đã tự sửa lời), sửa đổi datagen.
- Chỉnh sửa của nhóm: tự viết lại mô tả PR.
- Kiểm chứng: tự chạy lại mọi lệnh kiểm tra trên bản đã commit (kết quả ghi ở mục 3, 4).
- Commit/issue liên quan: 81add0e, PR #1, #2, #3

### 9
- Thời gian: 23/11/2026
- Người sử dụng: Người 1 – Phạm Minh Tuấn
- Công cụ/mô hình: Claude Code (Claude Opus 5.5)
- Mục đích: (a) giải thích từng dòng `src/dot/dot.cpp` bằng ví dụ số để tự học; (b) soạn nháp Chương 1, mục 1.1–1.4 (bài toán, PCAM, mã giả, cài đặt).
- Prompt hoặc tóm tắt prompt: "Giải thích dot.cpp từng dòng bằng ví dụ số cụ thể; soạn nháp PCAM và mã giả cho Chương 1 để tôi sửa lại."
- Kết quả: file giải thích `T1_GIAI_THICH_CODE_DOT.md` và bản nháp `T3_NHAP_CHUONG1.md` (để ngoài repo).
- Phần đã sử dụng: ___
- Chỉnh sửa của nhóm: ___ *(viết lại bằng lời của mình khi đưa vào BaoCao.docx)*
- Kiểm chứng: tự làm bài kiểm tra 8 câu trong file giải thích; tự tính tay ví dụ chia khối n = 10, p = 3 và đối chiếu với code; đối chiếu mã giả với `dot.cpp`.
- Commit/issue liên quan: ___ *(nhánh docs/chuong1)*

### 10
- Thời gian: 25/11/2026 và 28/11/2026
- Người sử dụng: Người 1 – Phạm Minh Tuấn
- Công cụ/mô hình: Claude Code (Claude Opus 5.5)
- Mục đích: (a) kiểm chứng ý kiến của N3 về `omp_get_wtime` và sửa `now_ms()`; (b) hỗ trợ review PR #1, #2, #3 của N3; (c) phát hiện và sửa lỗi bản `partial` không đo được false sharing; (d) thêm `test_datagen` vào `build.sh`.
- Prompt hoặc tóm tắt prompt: "Người 3 bảo dùng steady_clock, bạn thấy sao"; "Bạn đọc PR đi".
- Kết quả:
  - Xem mã máy của `libgomp.a` (MSYS2): `omp_get_wtime` gọi `_ftime64`, `omp_get_wtick` = 0.001 → đổi `now_ms()` sang `std::chrono::steady_clock`.
  - Xem mã máy của `dot_par_partial`: g++ -O2 giữ tổng trong thanh ghi nên không có false sharing → thêm `volatile`.
- Phần đã sử dụng: sửa `include/common.hpp`, `src/dot/dot.cpp`, `scripts/build.sh`; nhận xét review.
- Chỉnh sửa của nhóm: ___
- Kiểm chứng: `test_dot` 336 pass sau khi sửa; mã máy có lệnh ghi `movsd %xmm0, (%rdx)` trong vòng lặp; chạy thử D2 (chỉ để kiểm tra, không dùng cho báo cáo) thấy bản không padding chậm hơn bản có padding từ 2 luồng; merge thử 3 PR theo thứ tự không xung đột; `run_all.sh --quick` 7 lượt không lỗi trên WSL.
- Commit/issue liên quan: review và merge PR #1, #2, #3 (28/11); nhánh `fix/timer-va-false-sharing`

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
