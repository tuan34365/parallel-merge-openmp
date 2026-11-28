# data/sample – dữ liệu mẫu nhỏ để kiểm tra đường đọc file `--input` của `bench` (Người 3)

Các file này **chỉ dùng để kiểm tra I/O và tính đúng** trên ví dụ tính tay được. Không đo hiệu năng
bằng các file này và không đưa số đo của chúng vào báo cáo. Khi chạy với `--input`, cột `dist` của CSV
vẫn ghi giá trị của `--dist` (mặc định `random`), cột `t_io_ms` là thời gian đọc file, `t_init_ms` chỉ
còn thời gian cấp phát mảng kết quả.

Định dạng (các số cách nhau bởi khoảng trắng hoặc xuống dòng):

| Bài | Định dạng | File mẫu |
|---|---|---|
| merge | `n m`, rồi n số nguyên của A (tăng dần), rồi m số nguyên của B (tăng dần) | `merge_small.txt` (n = 5, m = 4, đúng ví dụ tính tay Merge Path của N2), `merge_dup.txt` (nhiều giá trị trùng giữa A và B), `merge_empty_a.txt` (n = 0) |
| sort | `n`, rồi n số nguyên (có số âm, số trùng) | `sort_small.txt` |
| dot | `n`, rồi n số thực của x, rồi n số thực của y | `dot_small.txt` (kết quả đúng: 1·0,5 + 2·0,25 + 3·2 + 4·1 = 11) |

Lệnh thử (Git Bash, thư mục gốc repo):

```bash
mkdir -p results_quick/io
./bin/bench --tag M1 --problem merge --algo path --input data/sample/merge_small.txt --threads 1,3 --out results_quick/io/merge.csv
./bin/bench --tag S1 --problem sort  --algo ms_par --input data/sample/sort_small.txt  --threads 2   --out results_quick/io/sort.csv
./bin/bench --tag D1 --problem dot   --algo reduction --input data/sample/dot_small.txt --threads 2 --out results_quick/io/dot.csv
```

Mọi dòng phải có `correct = 1` và lệnh trả mã 0. `bench` báo lỗi (mã 2) nếu file thiếu số hoặc A, B chưa sắp xếp.
