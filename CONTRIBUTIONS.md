# Đóng góp của từng thành viên

| Người | Họ tên | MSSV | Tài khoản Git | Phần việc chính |
|---|---|---|---|---|
| 1 | Phạm Minh Tuấn | 20237400 | tuan34365 | Trưởng nhóm; hạ tầng repo (`common.hpp`, `build.sh`); bài chung tích vô hướng; README; ghép báo cáo, slide |
| 2 | Phạm Toàn Thắng | 20237388 | thangthichdua | Thuật toán merge (tuần tự, v1, Merge Path) và merge sort; kiểm thử tính đúng |
| 3 | Khoa Đăng Trọng | 20237394 | KhoDanTro | Sinh dữ liệu; benchmark; thống kê và biểu đồ; chương thực nghiệm |

## Chi tiết

*(Mỗi người tự cập nhật phần của mình khi hoàn thành một việc, kèm link commit hoặc PR.)*

### Người 1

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