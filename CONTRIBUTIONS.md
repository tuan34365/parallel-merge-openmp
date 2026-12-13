# Đóng góp của từng thành viên

| Người | Họ tên | MSSV | Tài khoản Git | Phần việc chính |
|---|---|---|---|---|
| 1 | Phạm Minh Tuấn | 20237400 | tuan34365 | Trưởng nhóm; hạ tầng repo (`common.hpp`, `build.sh`); bài chung tích vô hướng; README; ghép báo cáo, slide |
| 2 | Phạm Toàn Thắng | 20237388 | thangthichdua | Thuật toán merge (tuần tự, v1, Merge Path) và merge sort; kiểm thử tính đúng |
| 3 | Khoa Đăng Trọng | 20237394 | KhoDanTro | Sinh dữ liệu; benchmark; thống kê và biểu đồ; chương thực nghiệm |

## Chi tiết

*(Mỗi người tự cập nhật phần của mình khi hoàn thành một việc, kèm link commit hoặc PR.)*

### Người 1
- Tạo repo; khung code chung (`common.hpp`, `build.sh`, `run_tests.sh`); tích vô hướng `dot` (4 phương án) và bộ kiểm thử `test_dot`: các commit đầu tiên trên `main` (23/11)
- Sửa đồng hồ đo (`steady_clock`), thêm `volatile` để đo được false sharing ở `partial`, build `test_datagen`: PR #4
- Khung báo cáo và slide LaTeX, mỗi người một file chương: PR #7
- Chạy đo chính thức trên máy Người 1 (785 lần đo, 06/12), ghi cấu hình máy `results/may_do.txt`: PR #12
- Tài liệu tham khảo (Odeh và cộng sự 2012), nạp TikZ, sửa README, tên học phần, bìa: PR #15
- Chương 1 (1.1–1.5, 1.7, 1.8) và chương trình đo sai số `bench/dot_error.cpp`: PR #17
- Lời nói đầu, Kết luận: PR #18; slide phần Người 1: PR #19
- Review và duyệt PR #1, #2, #3, #5, #6, #8, #9, #10, #14; kiểm tra nội dung và merge #16

### Người 2
- Trộn tuần tự `merge_seq`: PR #5
- v1 `merge_par_naive` (chia theo A) và v2 `merge_par_path` (Merge Path, `co_rank`), có ghi MergeStats cho `loadbalance.csv`: PR #5
- Bộ kiểm thử `test_merge` (3 phân phối × n, m × p, co_rank tính tay, cân bằng tải v2, chạy lặp 100 lần): PR #5
- Chạy thử bench lượt M1, M2 với code merge thật: PR #5
- Merge sort (`mergesort_seq`, `mergesort_par`): xong, PR #6 (nhánh `feat/mergesort`)

### Người 3
- Sinh dữ liệu (datagen): PR #1
- Chương trình benchmark: PR #2
- Script chạy đo, thống kê, vẽ hình: PR #3
- `scripts/tables.py` xuất bảng LaTeX/CSV; `summarize.py` kiểm tra số khả nghi, cột thời gian chờ: PR #8
- Tiêu chí chọn máy đo, hướng dẫn chạy đo chính thức cho máy Người 1; rà kết quả đo: PR #12
- Báo cáo mục 1.6, 2.6, 2.7, nháp 2.8 (cùng Người 2), slide phần thực nghiệm: PR #10, PR #14
- README mục 4 (chạy thí nghiệm), mục 5 (môi trường đo); kiểm tra tái lập trên máy Windows thứ hai: nhánh `docs/n3-readme-tailap`
- Review: PR #4, #7, #12, #15, #17, #19 (Người 1); PR #5, #6, #13, #16, #20 (Người 2)