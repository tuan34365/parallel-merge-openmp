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
- Phần đã sử dụng: toàn bộ kế hoạch làm khung làm việc của nhóm: phân công, hợp đồng giao diện (mục 7), ma trận thí nghiệm (mục 7.5), lịch và checklist nộp bài.
- Chỉnh sửa của nhóm: thêm lịch bù ngày 23/11 vì nhóm bắt đầu trễ một tuần; v1 đổi sang tìm điểm cắt bằng `lower_bound` (mục 7); 29/11 đổi báo cáo từ Word sang LaTeX trong repo; 04/12 chốt máy đo là máy Người 1.
- Kiểm chứng: đối chiếu với từng yêu cầu ở mục B, B.1, B.2 của đề.
- Commit/issue liên quan: không có commit (file kế hoạch để ngoài repo).

### 2
- Thời gian: 23/11/2026
- Người sử dụng: Người 1 – Phạm Minh Tuấn
- Công cụ/mô hình: Claude Code (Claude Opus 5.5)
- Mục đích: tạo khung repo (`common.hpp`, `build.sh`, các header giao diện) và code tích vô hướng cùng bộ test.
- Prompt hoặc tóm tắt prompt: "Tôi là Người 1, nhóm chưa làm gì; giúp tôi làm phần việc của mình."
- Kết quả: `include/*.hpp`, `src/dot/dot.cpp`, `tests/test_dot.cpp`, `scripts/build.sh`, `scripts/run_tests.sh`, README, CONTRIBUTIONS, AI_USAGE.
- Phần đã sử dụng: toàn bộ các file trên, làm nền cho code của cả nhóm (Người 2, Người 3 cài đặt theo chữ ký hàm trong `include/*.hpp`).
- Chỉnh sửa của nhóm: về sau `now_ms()` đổi sang `std::chrono::steady_clock` theo góp ý của Người 3 và bản `partial` thêm `volatile` để đo được false sharing (mục 10, PR #4).
- Kiểm chứng: build trên WSL Ubuntu 22.04 (g++ 11.4.0) bằng `bash scripts/build.sh`, rồi chạy `./bin/test_dot`: 336 pass, 0 fail. Build trên Windows (MSYS2 g++ 16.2.0) không có cảnh báo. Chạy lại trên máy Người 1 (WSL) ngày 13/12/2026: `test_dot` 336 pass, 0 fail.
- Commit/issue liên quan: db0e1ec, 24f44bb

### 3
- Thời gian: 23/11/2026
- Người sử dụng: Người 3 – Khoa Đăng Trọng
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
- Người sử dụng: Người 3 – Khoa Đăng Trọng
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
- Người sử dụng: Người 3 – Khoa Đăng Trọng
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
- Người sử dụng: Người 3 – Khoa Đăng Trọng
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
- Người sử dụng: Người 3 – Khoa Đăng Trọng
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
- Người sử dụng: Người 3 – Khoa Đăng Trọng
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
- Phần đã sử dụng: file giải thích dùng để tự học, không đưa vào repo; bản nháp `T3_NHAP_CHUONG1.md` dùng làm dàn ý cho mục 1.1–1.4.
- Chỉnh sửa của nhóm: không dùng nguyên văn bản nháp; Chương 1 bản cuối viết bằng LaTeX trong PR #17 (mục 23).
- Kiểm chứng: tự làm bài kiểm tra 8 câu trong file giải thích; tự tính tay ví dụ chia khối n = 10, p = 3 và đối chiếu với code; đối chiếu mã giả với `dot.cpp`.
- Commit/issue liên quan: không có commit riêng (hai file để ngoài repo); Chương 1 ở PR #17.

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
- Chỉnh sửa của nhóm: Người 3 (người đề xuất dùng `steady_clock`) review PR #4.
- Kiểm chứng: `test_dot` 336 pass sau khi sửa; mã máy có lệnh ghi `movsd %xmm0, (%rdx)` trong vòng lặp; chạy thử D2 (chỉ để kiểm tra, không dùng cho báo cáo) thấy bản không padding chậm hơn bản có padding từ 2 luồng; merge thử 3 PR theo thứ tự không xung đột; `run_all.sh --quick` 7 lượt không lỗi trên WSL.
- Commit/issue liên quan: review và merge PR #1, #2, #3 (28/11); PR #4 (nhánh `fix/timer-va-false-sharing`)

### 11
- Thời gian: 29/11/2026
- Người sử dụng: Người 2 – Phạm Toàn Thắng
- Công cụ/mô hình: Claude Code (Claude Opus 5.5)
- Mục đích: học Merge Path trước khi code: v1 chia theo A, co-rank, quy tắc bằng nhau ưu tiên A, tỉ lệ lệch tải của v1, vì sao không có race condition.
- Prompt hoặc tóm tắt prompt: "Giải thích bằng ví dụ số n = 5, m = 4, p = 3: v1 với upper_bound; Merge Path có lưới ký tự, đường chéo k = 3 và k = 6, tìm nhị phân từng bước; ví dụ có phần tử trùng; tỉ lệ max/mean của v1 khi mọi B lớn hơn A; vì sao không có race. Không viết code."
- Kết quả: ghi chú `notes/merge_path_vidu.md` (để ngoài repo, dùng cho mục 2.4 báo cáo). AI chỉ ra điểm cắt của v1 phải là `lower_bound(B, A[a_t])` (số phần tử B nhỏ hơn hẳn), không phải `upper_bound` như file phân công ghi; tỉ lệ lệch tải lý thuyết của v1 là (p + 1)/2.
- Phần đã sử dụng: toàn bộ ghi chú; quyết định dùng `lower_bound` cho v1.
- Chỉnh sửa của nhóm: không sửa ghi chú.
- Kiểm chứng: AI kiểm tra các con số bằng script nhỏ (so co-rank và v1 với trộn ổn định trên 3000 cặp A, B ngẫu nhiên). Tự làm lại phần Merge Path bằng giấy bút với một cặp A, B khác. Tỉ lệ (p + 1)/2 = 4,5 khi p = 8 khớp số Người 1 đo được với nearly_sorted.
- Commit/issue liên quan: không có (ghi chú ngoài repo).

### 12
- Thời gian: 29/11/2026
- Người sử dụng: Người 2 – Phạm Toàn Thắng
- Công cụ/mô hình: Claude Code (Claude Opus 5.5)
- Mục đích: viết `merge_seq`, 3 file tạm để build được bench, và khung `test_merge`.
- Prompt hoặc tóm tắt prompt: "Viết merge_seq hai con trỏ, size_t, bằng nhau lấy A; tạo merge_par_naive, merge_par_path, mergesort ở dạng TẠM; viết test_merge giống phong cách test_dot, so với std::merge trên gen_sorted_pair, 3 phân phối × n, m ∈ {0, 1, 7, 1000, 1e6}, thêm thuật toán sau này chỉ cần 1 dòng."
- Kết quả: `src/merge/merge_seq.cpp`, bản tạm `merge_par_naive.cpp`, `merge_path.cpp`, `mergesort.cpp`, `tests/test_merge.cpp`.
- Phần đã sử dụng: toàn bộ.
- Chỉnh sửa của nhóm: không sửa code; tự đọc hiểu.
- Kiểm chứng: AI build bằng `bash scripts/build.sh` (không cảnh báo), `test_merge` 75 pass, 0 fail; cố ý làm hỏng merge_seq (bỏ vòng chép nốt B) thì test báo 47 fail. Tự chạy lại `bash scripts/build.sh && ./bin/test_merge` trong Git Bash, 0 fail. Tự giải thích lại từng dòng `merge_seq`.
- Commit/issue liên quan: 48ea8c1, 24cb182, PR #5

### 13
- Thời gian: 29/11/2026
- Người sử dụng: Người 2 – Phạm Toàn Thắng
- Công cụ/mô hình: Claude Code (Claude Opus 5.5)
- Mục đích: viết `merge_par_naive` (v1, chia theo A) có ghi MergeStats, và thêm v1 vào `test_merge`.
- Prompt hoặc tóm tắt prompt: "Chia A thành p đoạn (xử lý n % p, p > n), điểm cắt trên B ưu tiên A khi bằng nhau, omp parallel num_threads(p), MergeStats đủ p phần tử, đo bằng Timer; test ma trận 3 phân phối × n, m × p ∈ {1, 2, 3, 8, 16, p > n + m}; in max/mean với nearly_sorted n = m = 1e6, p = 8; chỉ chỗ có thể gây race."
- Kết quả: `src/merge/merge_par_naive.cpp` (dùng `std::lower_bound`, có giải thích trong comment), test MergeStats (`elems.size() == p`, tổng elems = n + m) và test quy tắc ưu tiên A ở điểm cắt.
- Phần đã sử dụng: toàn bộ.
- Chỉnh sửa của nhóm: không sửa code; đồng ý dùng `lower_bound` thay cho `upper_bound`.
- Kiểm chứng: AI chạy `test_merge` 976 pass, 0 fail; max/mean in ra 4,500, khớp lý thuyết (p + 1)/2; đổi thử sang `upper_bound` thì chỉ test quy tắc ưu tiên A báo sai (so với std::merge vẫn pass). Tự chạy lại `test_merge`, 0 fail.
- Commit/issue liên quan: 9de0dc6, PR #5

### 14
- Thời gian: 29/11/2026
- Người sử dụng: Người 2 – Phạm Toàn Thắng
- Công cụ/mô hình: Claude Code (Claude Opus 5.5)
- Mục đích: viết `merge_par_path` (v2, Merge Path) và hàm `co_rank`, thêm test.
- Prompt hoặc tóm tắt prompt: "co_rank tìm nhị phân trên [max(0, k − m), min(k, n)], ưu tiên A, cẩn thận tràn số size_t; chia đều C; MergeStats đo giống v1; test co_rank với ví dụ tính tay, cân bằng tải v2 với nearly_sorted, chạy lặp 100 lần p = 16 thay cho ThreadSanitizer; giải thích từng dòng co_rank và 3 trường hợp biên."
- Kết quả: `src/merge/merge_path.cpp`, `src/merge/co_rank.hpp` (để ở header riêng cho test gọi được, không đổi `merge.hpp`), các test mới trong `tests/test_merge.cpp`.
- Phần đã sử dụng: toàn bộ.
- Chỉnh sửa của nhóm: không sửa code; tự đọc hiểu.
- Kiểm chứng: AI build không cảnh báo, chạy `test_merge` 3 lần liền đều 1895 pass, 0 fail; co_rank khớp số tính tay (k = 3 → (2, 1), k = 6 → (3, 3)); v2 với nearly_sorted chia 250000 × 8 phần tử; lặp 100 lần 0 lần sai; đổi `<=` thành `<` trong co_rank thì test phần tử trùng báo sai. Tự chạy lại `test_merge`, 0 fail. Tự giải thích lại co_rank bằng lưới đường trộn.
- Commit/issue liên quan: e6986a0, 89338b1, PR #5

### 15
- Thời gian: 29/11/2026
- Người sử dụng: Người 2 – Phạm Toàn Thắng
- Công cụ/mô hình: Claude Code (Claude Opus 5.5)
- Mục đích: chạy thử bench của Người 3 với code merge thật (chỉ kiểm tra chạy được, số đo không đưa vào báo cáo).
- Prompt hoặc tóm tắt prompt: "Build bench với code thật, chạy run_all.sh --quick --only M1 và --only M2; kiểm tra correct toàn 1, loadbalance.csv có cả naive và path; không commit results_quick/ và bin/."
- Kết quả: M1, M2 bản rút gọn chạy không lỗi (mỗi lượt khoảng 13 giây); phát hiện `results_quick/` chưa có trong `.gitignore`.
- Phần đã sử dụng: thêm `results_quick/` vào `.gitignore`.
- Chỉnh sửa của nhóm: tự quyết định thêm `results_quick/` vào `.gitignore` trên nhánh của mình.
- Kiểm chứng: AI kiểm tra 375/375 dòng `merge.csv` có correct = 1; `loadbalance.csv` có dòng naive và path cho M1, M2; nearly_sorted: naive max/mean đúng (p + 1)/2, path bằng 1. Tự mở `results_quick/raw/loadbalance.csv` xem số.
- Commit/issue liên quan: 4c97664, PR #5

### 16
- Thời gian: 29/11/2026
- Người sử dụng: Người 1 – Phạm Minh Tuấn
- Công cụ/mô hình: Claude Code (Claude Opus 5.5)
- Mục đích: (a) review, chạy thử và merge PR #5, #6 của Người 2; (b) so sánh Word / Google Docs / LaTeX / Prism theo yêu cầu đề; (c) dựng khung báo cáo và slide LaTeX, script biên dịch, GitHub Actions.
- Prompt hoặc tóm tắt prompt: "Review đi để merge"; "Phương án nào sát với yêu cầu của thầy nhất?"; "Dựng khung báo cáo, slide (LaTeX)".
- Kết quả:
  - Merge thử #5 → #6 trên bản clone riêng: không xung đột, `test_merge` 2136 pass (cả khi `OMP_THREAD_LIMIT=3`), quick M1, M2, S1, S3 mọi dòng correct = 1.
  - `docs/common/kieu.tex`, `docs/report/*.tex` (mỗi người một file chương, nội dung để `\TODO`), `docs/slides/*.tex`, `scripts/build_docs.sh`, README mục 3b. Workflow GitHub Actions (`.github/workflows/docs.yml`) chỉ để ở nhánh trên máy, không đẩy lên vì token thiếu quyền `workflow`; nhóm build PDF trên máy.
- Phần đã sử dụng: nhận xét review PR #5, #6; khung LaTeX (PR #7) là khung của báo cáo và slide cuối cùng. Không dùng GitHub Actions.
- Chỉnh sửa của nhóm: nhóm chọn LaTeX trong repo sau khi so sánh; khung được sửa dần ở PR #15 (TikZ, tài liệu tham khảo) và khi mỗi người viết chương của mình.
- Kiểm chứng: biên dịch trong WSL (TeX Live 2022, XeLaTeX) ra `BaoCao.pdf` 16 trang, `Slide.pdf` 13 trang; xem ảnh từng trang: tiếng Việt đúng ở bìa, tiêu đề, chú thích và code trích từ `src/`. Phát hiện `listings` + XeLaTeX đảo vị trí chữ có dấu trong comment → đổi sang `fvextra`. Thử chèn 1 hình chạy thử để kiểm tra `\hinh` (đã xóa, không dùng cho báo cáo). Chạy lại `bash scripts/build_docs.sh` trên máy Người 1 ngày 13/12/2026 với bản cuối: không lỗi, không tràn lề.
- Commit/issue liên quan: review PR #5, #6; PR #7 (nhánh `docs/khung-latex`)

### 17
- Thời gian: 04/12/2026
- Người sử dụng: Người 2 – Phạm Toàn Thắng
- Công cụ/mô hình: Claude Code (Claude Opus 5.5)
- Mục đích: viết bản nháp Chương 2 mục 2.1–2.5 (`docs/report/chuong2_thuattoan.tex`).
- Prompt hoặc tóm tắt prompt: Dựa vào công việc được bàn giao: viết bản nháp chương 2 mục 2.1–2.5 trong `chuong2_thuattoan.tex`. Nội dung: bài toán và quy tắc ưu tiên A, thuật toán tuần tự, PCAM, v1 (lower_bound, vì sao không upper_bound), v2 Merge Path + co_rank có hình đường trộn, cân bằng tải (p + 1)/2, merge sort task + cutoff, bộ nhớ phụ, kiểm thử; dựa trên code trong `src/merge/` và ghi chú tính tay `notes/merge_path_vidu.md`.
- Kết quả: chương 2.1–2.5 đầy đủ (4 thuật toán mã giả, 3 bảng, 1 hình vẽ bằng môi trường `picture` vì khung chung chưa nạp TikZ, 3 đoạn code trích từ file thật bằng `\trichcode`). Chưa có số đo thời gian; con số elems lấy từ output tất định của `test_merge`.
- Phần đã sử dụng: toàn bộ bản nháp mục 2.1–2.5 (4 mã giả, 3 bảng, hình đường trộn, 3 đoạn trích code), đưa vào báo cáo qua PR #9.
- Chỉnh sửa của nhóm: Người 1 review PR #9, dùng Claude Code tính lại các ví dụ (v1 n = 5, m = 4, p = 3; lower_bound/upper_bound; co_rank k = 3, 6), công thức λ = (p + 1)/2, cận 2p/(p + 1), bảng độ phức tạp và hình đường trộn: đúng, không phải sửa. Trích dẫn Merge Path để N1 tự kiểm tra nguồn rồi thêm `\bibitem{odeh2012}` (Odeh và cs., IPDPS Workshops 2012); hình giữ môi trường `picture`.
- Kiểm chứng: AI build lại, `test_merge` 2136 pass, 0 fail (con số ghi trong mục 2.5.4); `bash scripts/build_docs.sh report` biên dịch được, 0 dòng tràn lề, 0 tham chiếu thiếu; xem ảnh từng trang chương 2. Trích dẫn bài báo Merge Path để `\TODO` cho N1 vì chưa ai mở kiểm tra nguồn. *(Người 2 tự đọc lại chương, đối chiếu ví dụ với ghi chú tính tay và ghi xác nhận.)*
- Commit/issue liên quan: commit b0e5646, PR #9 (nhánh `docs/chuong2-thuattoan`)

### 18
- Thời gian: 06/12/2026
- Người sử dụng: Người 2 – Phạm Toàn Thắng
- Công cụ/mô hình: Claude Code (Claude Opus 5.5)
- Mục đích: sửa phần giải thích thuật toán trong nháp mục 2.8 của Người 3 (`docs/report/chuong2_thaoluan.tex`), RQ1 và RQ4.
- Prompt hoặc tóm tắt prompt: Dựa vào công việc được bàn giao: sửa phần giải thích thuật toán trong nháp 2.8 (RQ1, RQ4). Đọc nháp 2.8, đối chiếu từng con số với `results/tables` và `results/summary`, giải thích vì sao v2 chỉ nhanh hơn 1,39 lần dù λ_e của v1 là 8,5, kiểm tra phần cutoff với code `mergesort.cpp`; không gõ số ngoài bảng.
- Kết quả:
  - RQ1: giải thích lợi của v2 là tỉ số hai speedup (2,47 / 1,77): v1 bị chặn dưới 2p/(p + 1) vì luồng nặng nhất chỉ nhận ≈ 53% phần tử, v2 bị chặn bởi băng thông (25,9 so với 10,5 GB/s); dẫn λ_τ = 3,34 làm bằng chứng. Dùng độ chênh v1/v2 ở p = 1 (0,93–1,14) làm mốc dao động khi nói random, dup_heavy "ngang nhau"; nêu trường hợp v2 chậm hơn 13% (dup_heavy, p = 2).
  - RQ4: sửa số đoạn lá theo code (đệ quy chia đôi: 2^16, 2^12, 2^8, không phải n/cutoff ≈ 190 … 4,9·10^4); ghi rõ thời gian 3 cutoff và IQR; ước lượng việc của mỗi task; giải thích merge sort ít bị chặn băng thông hơn merge bằng cache (nearly_sorted: 5,80 so với 2,4).
- Phần đã sử dụng: Toàn bộ phần sửa RQ1 và RQ4 trong chuong2_thaoluan.tex: RQ1 giải thích lợi của v2 là tỉ số hai speedup (2,47 / 1,77), lấy độ chênh ở p = 1 làm mốc dao động, nêu trường hợp dup_heavy chậm hơn 13%; RQ4 sửa số đoạn lá theo code (2^16, 2^12, 2^8), ghi thời gian và IQR của 3 cutoff, giải thích merge sort ít bị chặn băng thông nhờ cache.
- Chỉnh sửa của nhóm: Đã đọc, có tinh chỉnh nhẹ về mặt bố cục và nội dung. Người 3 review PR #13, đối chiếu số với `results/tables`: sửa "v2 chậm hơn v1 nhiều nhất là 12%" thành 13% (55,6 so với 49,1 ms; 12% là tính theo T_v1/T_v2 = 0,88) và "độ chênh 7% ở p = 1" thành 8% (84,4 và 90,9 ms).
- Kiểm chứng: Tính lại mọi con số từ `results/tables/*.csv` và `results/summary/merge_summary.csv` (IQR M2); đếm đoạn lá theo `psort_in_place`; biên dịch `bash scripts/build_docs.sh report` (TeX Live 2026 trên Windows) không lỗi, không tham chiếu thiếu, không tràn lề; xem ảnh trang 34–36. *(Người 2 tự đọc lại và ghi xác nhận; Người 3 duyệt vì là người viết nháp.)*
- Commit/issue liên quan: PR #13 (nhánh `docs/n2-muc-2.8`)

### 19
- Thời gian: 29/11–30/11/2026
- Người sử dụng: Người 3 – Khoa Đăng Trọng
- Công cụ/mô hình: Claude (Anthropic), giao diện Claude.ai
- Mục đích: (a) review PR #4 của Người 1 và PR #5, #6 của Người 2; (b) soạn tiêu chí chọn máy đo và script kiểm tra máy.
- Prompt hoặc tóm tắt prompt: "Check lại dự án trên git xem việc tiếp theo là gì"; "soạn tiêu chí chọn máy đo cho cả nhóm".
- Kết quả: nhận xét review (build, `test_merge` 2136/2136, ASan, chạy thử bench quick M1, M2, S1–S3); tài liệu chốt máy đo với tiêu chí B1–B6, `kiem_tra_may.ps1`, `thu_may_nhanh.sh` (không đưa vào repo).
- Phần đã sử dụng: nội dung review (tự sửa lời trước khi gửi); tiêu chí B1–B6 khi nhóm chọn máy.
- Chỉnh sửa của nhóm: nhóm chốt máy Người 1; thực tế đo trong WSL2 thay vì MSYS2 UCRT64 như kế hoạch (ghi ở mục 2.6).
- Kiểm chứng: tự chạy lại test và bench quick trên bản đã merge.
- Commit/issue liên quan: PR #4, #5, #6

### 20
- Thời gian: 04/12/2026
- Người sử dụng: Người 3 – Khoa Đăng Trọng
- Công cụ/mô hình: Claude (Anthropic), giao diện Claude.ai
- Mục đích: viết `scripts/tables.py` (xuất bảng .tex/.csv từ `results/summary`), thêm kiểm tra số khả nghi và cột `wait_ms_median` vào `summarize.py`; soạn hướng dẫn chạy đo chính thức cho Người 1.
- Prompt hoặc tóm tắt prompt: "Máy chốt là máy của N1. Hướng dẫn tôi chi tiết từng việc phải làm".
- Kết quả: `scripts/tables.py`, hàm kiểm tra số khả nghi trong `summarize.py`; hướng dẫn đo gửi Người 1 (không đưa vào repo).
- Phần đã sử dụng: toàn bộ `tables.py` và phần sửa `summarize.py`.
- Chỉnh sửa của nhóm: sửa `tables.py` bỏ qua bảng thiếu dữ liệu thay vì dừng (72ccefc); sửa cột n trong CSV khi chạy trên số đo chính thức (PR #10).
- Kiểm chứng: chạy `run_all.sh --quick` rồi `tables.py`; chạy lại trên kết quả chính thức, so vài ô bảng với `results/summary` bằng tay.
- Commit/issue liên quan: 2e82a72, 72ccefc, PR #8, PR #10

### 21
- Thời gian: 04/12–08/12/2026
- Người sử dụng: Người 3 – Khoa Đăng Trọng
- Công cụ/mô hình: Claude (Anthropic), giao diện Claude.ai
- Mục đích: viết mục 2.6, 2.7, nháp 2.8, đoạn 1.6 và slide phần Người 3 bằng số đo chính thức; rà PR #12, #13, #15; điền B_peak theo `results/may_do.txt`.
- Prompt hoặc tóm tắt prompt: "Check xem tiến độ các thành viên khác và việc tiếp theo của tôi"; "Kiểm tra tiến độ xem tôi có thể làm việc tiếp chưa".
- Kết quả: `chuong2_thucnghiem.tex`, nháp `chuong2_thaoluan.tex`, `chuong1_thucnghiem.tex`, `slide_n3.tex`; nhận xét review PR #13 (hai chỗ lệch 12%→13%, 7%→8%).
- Phần đã sử dụng: toàn bộ các mục trên; mọi số lấy từ `results/tables` và `results/summary`.
- Chỉnh sửa của nhóm: Người 1 review PR #10 (7 góp ý, cung cấp `may_do.txt`) và PR #14 (lỗi dấu câu, nguồn xung nhịp); Người 2 viết lại giải thích RQ1, RQ4 trong 2.8 (PR #13); Người 3 chọn giả định 2 kênh cho B_peak và ghi rõ là giả định.
- Kiểm chứng: đối chiếu từng số với `results/tables/*.csv`; `bash scripts/build_docs.sh report` không lỗi, không tràn lề, không tham chiếu thiếu; đọc lại bản PDF.
- Commit/issue liên quan: 43f6ddf, 9a5cbf5, 999f886, 3d8d363, PR #10, #12, #13, #14

### 22
- Thời gian: 10/12/2026
- Người sử dụng: Người 2 – Phạm Toàn Thắng
- Công cụ/mô hình: Claude Code (Claude Opus 5.5)
- Mục đích: viết 3 slide phần Người 2 (trộn tuần tự và v1, Merge Path, merge sort song song); thêm trích dẫn Merge Path vào mục 2.4 (v2).
- Prompt hoặc tóm tắt prompt: "Dựa vào công việc được bàn giao: thay TODO dòng 180 `chuong2_thuattoan.tex` bằng `\cite{odeh2012}` (sau khi PR #15 thêm nguồn vào `tailieu.tex`), viết xong 3 TODO trong `slide_n2.tex`."
- Kết quả: câu dẫn nguồn `\cite{odeh2012}` ở dòng 180; `slide_n2.tex` gồm 3 khung: v1 với ví dụ 4, 4, 1 phần tử; Merge Path có hình lưới vẽ bằng TikZ (đường trộn, hai đường chéo k = 3, k = 6, điểm cắt) và tìm nhị phân co_rank; merge sort với task, cutoff, trộn song song ở các mức trên, bộ nhớ phụ 4n byte.
- Phần đã sử dụng: toàn bộ các phần trên; nội dung slide tóm tắt từ mục 2.2–2.5 đã viết, không có số đo (số đo nằm ở slide Người 3). Slide ghi nguồn bằng chữ "(Odeh và cộng sự, 2012)" vì slide không có danh mục tài liệu.
- Chỉnh sửa của nhóm: Người 2 tự đọc lại slide trước khi mở PR; chờ Người 1, Người 3 đọc chéo.
- Kiểm chứng: đối chiếu ví dụ và công thức trên slide với `chuong2_thuattoan.tex` (điểm cắt (2,1), (3,3); 3, 3, 3 phần tử); `bash scripts/build_docs.sh` (TeX Live 2026 trên Windows) không lỗi, không tràn lề, không tham chiếu thiếu; xem ảnh slide 6–8; số `\TODO` trong `docs/` giảm còn 14 (đều của Người 1).
- Commit/issue liên quan: nhánh `docs/n2-slide-odeh`

### 23
- Thời gian: 06/12–10/12/2026
- Người sử dụng: Người 1 – Phạm Minh Tuấn
- Công cụ/mô hình: Claude Code (Claude Opus 5.5)
- Mục đích: viết chương 1 (1.1–1.5, 1.7, 1.8); viết chương trình đo sai số tích vô hướng theo số luồng; rà số liệu khi review PR #10, #13, #14; kiểm tra thông tin nguồn Merge Path (Odeh và cộng sự).
- Prompt hoặc tóm tắt prompt: "Viết chương 1"; "Check xem chương 1 có đáp ứng yêu cầu của thầy trong file đề và tham khảo mẫu TTSS_CK không"; "Tôi thấy báo cáo của tôi không có phần này" (phần trích code theo từng phương án như mẫu).
- Kết quả: `docs/report/chuong1.tex`; `bench/dot_error.cpp` (so seq, reduction, partial, partial_pad với bản `long double`; 2 phân phối × 3 kích thước × 6 mức luồng × 3 lần chạy) → `results/raw/dot_error.csv`; `scripts/dot_error_table.py` → `results/tables/tab_dot_error.tex`.
- Phần đã sử dụng: toàn bộ các file trên. Mọi số trong 1.5 và 1.7 lấy từ `results/tables`, `results/summary` và `dot_error.csv`; đoạn 1.6 là của Người 3.
- Chỉnh sửa của nhóm: Người 1 yêu cầu đối chiếu với đề và báo cáo mẫu, từ đó bổ sung trích code theo từng phương án (1.4), hiệu suất, độ phân tán, tách thời gian theo phạm vi (1.7) và hướng phát triển (1.8). Chờ Người 3 rà số trong PR.
- Kiểm chứng: `test_dot` 336 trường hợp pass; `dot_error` chạy trong WSL ra 342 dòng, sai số lớn nhất 5,6e-13; đối chiếu số với `results/tables/*.csv`; build báo cáo không lỗi, không tràn lề. Thông tin bài Odeh (tác giả, hội nghị IPDPSW 2012, trang 1611–1618, DOI 10.1109/IPDPSW.2012.202) do Claude tra trên Crossref và OpenAlex; Người 1 chưa tự mở bài báo gốc.
- Commit/issue liên quan: nhánh `docs/chuong1`

### 24
- Thời gian: 10/12/2026
- Người sử dụng: Người 1 – Phạm Minh Tuấn
- Công cụ/mô hình: Claude Code (Claude Opus 5.5)
- Mục đích: soạn nháp Lời nói đầu và Kết luận, hướng phát triển.
- Prompt hoặc tóm tắt prompt: "Soạn nháp lời nói đầu và kết luận" (theo dàn ý trong file và văn phong báo cáo mẫu TTSS_CK).
- Kết quả: `docs/report/loinoidau.tex` (lời cảm ơn, hai bài toán, RQ1–RQ5, bố cục); `docs/report/ketluan.tex` (trả lời RQ1–RQ5, nhận xét chung, hướng phát triển).
- Phần đã sử dụng: toàn bộ hai file. Kết luận không có số mới: mọi số lấy lại từ mục 1.5, 1.7 (Người 1), 2.7 (Người 3) và 2.8 (Người 2, Người 3).
- Chỉnh sửa của nhóm: Người 2 review PR #18 và chỉ ra 4 chỗ; câu trả lời RQ1 thay bằng đoạn Người 2 viết (thêm ý cận $2p/(p+1)$ của v1 và giới hạn băng thông của v2); RQ4 ghi rõ khoảng đã thử; tách ý "cache" chỉ cho merge sort; sửa "khoảng 2,5" thành "khoảng 2,4" cho khớp mục 2.7.
- Kiểm chứng: đối chiếu từng số trong Kết luận với các mục nguồn; build báo cáo không lỗi, không tràn lề, không tham chiếu thiếu.
- Commit/issue liên quan: nhánh `docs/n1-loinoidau-ketluan`

### 25
- Thời gian: 10/12/2026
- Người sử dụng: Người 1 – Phạm Minh Tuấn
- Công cụ/mô hình: Claude Code (Claude Opus 5.5)
- Mục đích: viết slide phần Người 1 (giới thiệu, tích vô hướng, kết luận, hướng phát triển); soạn mục Người 1 trong `CONTRIBUTIONS.md` từ lịch sử PR và commit trên GitHub.
- Prompt hoặc tóm tắt prompt: "Làm slide N1" (thay 3 TODO trong `slide_n1.tex`, `slide_n1_ketluan.tex`).
- Kết quả: `slide_n1.tex` gồm 4 khung (mục tiêu và RQ1–RQ5; thiết kế và 4 phiên bản; speedup $n = 10^8$; false sharing và sai số); `slide_n1_ketluan.tex` gồm kết luận RQ1–RQ5, hạn chế và hướng phát triển.
- Phần đã sử dụng: toàn bộ hai file. Không có số mới: số lấy từ `results/tables/tab_dot_D2.csv`, `tab_dot_error.csv` (nhánh `docs/chuong1`), slide Người 3 và phần Kết luận báo cáo.
- Chỉnh sửa của nhóm: chưa sửa; chờ đọc chéo trong PR và góp ý khi tổng duyệt 12/12.
- Kiểm chứng: đối chiếu từng số với các bảng nguồn và với `src/dot/dot.cpp` (`alignas(64)`, `volatile`); `bash scripts/build_docs.sh slides` không lỗi, không tràn lề; xem ảnh từng trang.
- Commit/issue liên quan: nhánh `docs/n1-slide`

### 26
- Thời gian: 10/12–13/12/2026
- Người sử dụng: Người 3 – Khoa Đăng Trọng
- Công cụ/mô hình: Claude (Anthropic), giao diện Claude.ai
- Mục đích: (a) README mục 4, 5 và CONTRIBUTIONS phần Người 3; (b) kiểm tra tái lập trên máy Người 3; (c) dò số khi review PR #16, #17, #19, #20; (d) đổi slide "Tóm tắt kết quả" của Người 3 thành slide băng thông (RQ3); (e) viết phụ lục A, B, C; sửa các lỗi tìm được khi review.
- Prompt hoặc tóm tắt prompt: "Check tiến độ các thành viên và hướng dẫn việc tiếp theo".
- Kết quả: README mục 4, 5; slide băng thông; `phuluc.tex` (A: hướng dẫn tái lập, B: tóm tắt nhật ký AI, C: đóng góp); nhận xét review; sửa 1.5 "17" thành 18 cấu hình `reduction` không tất định và `dot_error_table.py` đọc CSV với `float_precision="round_trip"`; sửa IQR ở 2.7 "40–45 ms" thành 19–45 ms.
- Phần đã sử dụng: toàn bộ các phần trên.
- Chỉnh sửa của nhóm: Người 1 viết Chương 1 và slide kết luận nên Người 3 bỏ slide tóm tắt trùng; Người 1 review và merge PR #22, cập nhật số mục ở phụ lục B (PR #23)
- Kiểm chứng: đếm lại cấu hình không tất định trên `results/raw/dot_error.csv` bằng so sánh chuỗi `%.17g` (18, cấu hình bị sót: signed, n = 1e7, p = 8); chạy lại `dot_error_table.py`, bảng n = 1e8 không đổi; IQR lấy từ `tab_cutoff_S3.csv` (39,7; 45,4; 19,0 ms); chạy `run_all.sh --quick` trên máy Người 3 (MinGW-w64 g++ 12.1): lượt một số luồng chạy được, mọi lần đổi số luồng trong cùng tiến trình dừng với mã 127, kể cả khi bỏ `-static`; ghép thử mọi PR mở rồi `bash scripts/build_docs.sh` không lỗi, không tràn lề, 0 `\TODO`.
- Commit/issue liên quan: PR #21, nhánh `docs/n3-chot`

### 27
- Thời gian: 13/12/2026
- Người sử dụng: Người 1 – Phạm Minh Tuấn
- Công cụ/mô hình: Claude Code (Claude Opus 5.5)
- Mục đích: chốt bản nộp: review PR #22 của Người 3; điền các ô còn trống ở mục 1, 2, 9, 10, 16; thống nhất tên "Khoa Đăng Trọng"; ghi số nhóm vào README; build bản nộp.
- Prompt hoặc tóm tắt prompt: "Ok làm đi" (sau khi Claude liệt kê các việc còn lại trước khi nộp).
- Kết quả: các ô trống của Người 1 được điền từ lịch sử commit, PR; sửa mục 16 (GitHub Actions chưa từng được đẩy lên repo, bản cũ ghi như đã có); 10 chỗ "Đặng" thành "Đăng" theo xác nhận của Người 3; README "Nhóm 206".
- Phần đã sử dụng: toàn bộ.
- Chỉnh sửa của nhóm: Người 1 cung cấp số nhóm, mã lớp và duyệt trước khi commit.
- Kiểm chứng: đếm lại số cấu hình `reduction` không tất định (18) trước khi duyệt PR #22; đối chiếu hash commit bằng `git log`; build báo cáo, slide không lỗi, 0 `\TODO`.
- Commit/issue liên quan: nhánh `docs/n1-chot`

### 28
- Thời gian: 22/12/2026
- Người sử dụng: Người 3 – Khoa Đăng Trọng
- Công cụ/mô hình: Claude (Anthropic), giao diện Claude.ai
- Mục đích: rà soát toàn bộ bản v1.2 theo góc nhìn giảng viên; sửa các câu sai hoặc mâu thuẫn trong báo cáo và slide.
- Prompt hoặc tóm tắt prompt: "Đóng vai chuyên gia tính toán song song và giảng viên hướng dẫn, rà soát kỹ toàn bộ dự án xem đã đúng, đủ, chuẩn lý thuyết chưa"; "Hướng dẫn tôi sửa các lỗi".
- Kết quả: bản nhận xét; hai bản vá sửa câu chữ ở Chương 1, Chương 2, Kết luận, phụ lục B, slide, README; script tính lại số. Không sửa mã nguồn và số đo.
- Phần đã sử dụng: toàn bộ hai bản vá.
- Chỉnh sửa của nhóm: Người 3 đọc lại từng câu đã đổi, giữ nguyên nội dung bản vá.
- Kiểm chứng: AI build và chạy lại toàn bộ test, chạy ThreadSanitizer trên v1, v2, merge sort, dot (không có cảnh báo), tính lại các con số từ `results/raw`, build thử báo cáo và slide. Người 3 chạy lại script tính số trên máy mình.
- Commit/issue liên quan: nhánh `docs/sua-v1.3`, commit `3848338`, `039913c`

### 29
- Thời gian: 23/12/2026
- Người sử dụng: Người 3 – Khoa Đăng Trọng
- Công cụ/mô hình: Claude (Anthropic), giao diện Claude.ai
- Mục đích: rà soát lần hai trên nhánh docs/sua-v1.3; soạn phần lý thuyết và chi phí đồng bộ còn thiếu.
- Prompt hoặc tóm tắt prompt: gửi lại yêu cầu ở mục 28 (đóng vai chuyên gia và giảng viên, rà soát toàn bộ dự án).
- Kết quả: bản nhận xét lần hai; bản vá 1 sửa câu chữ ở 2.4–2.8, phụ lục B; bản vá 2 thêm mục 2.6.7, 2.7.7, 2.7.11, 2.8.5, danh mục ký hiệu, 6 tài liệu tham khảo, 5 bảng trong tables.py, vẽ lại hình speedup trong plot.py. Không đo thêm, không sửa số liệu thô.
- Phần đã sử dụng: cả hai bản vá.
- Chỉnh sửa của nhóm: 
- Kiểm chứng: AI tính lại các con số từ `results/raw` và build thử báo cáo, slide. Người 3 chạy `kiem_tra_lan_2.py` trên máy mình và mở đọc các nguồn được dẫn.
- Commit/issue liên quan: PR #27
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
