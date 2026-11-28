# Benchmark và script thống kê (Người 3)

## Thành phần

| File | Việc |
|---|---|
| `bench/bench_main.cpp` | CLI mục 7.3: sinh dữ liệu một lần, với mỗi số luồng chạy 1 warm-up + R lần đo, kiểm tra kết quả, ghi `results/raw/<problem>.csv` và `results/raw/loadbalance.csv` |
| `bench/placeholder_algos.hpp` | Thuật toán tạm (`std::merge`, `std::stable_sort`, vòng lặp dot đơn) cùng chữ ký mục 7.2. Chỉ dùng khi biên dịch với `-DBENCH_PLACEHOLDER`. **Số đo bằng bản này không đưa vào báo cáo** |
| `scripts/run_all.sh` | Chạy 7 lượt D1, D2, M1, M2, S1, S2, S3, rồi `collect_env.py`, `summarize.py`, `plot.py` |
| `scripts/collect_env.py` | Sinh `results/env.json` (CPU, số lõi, RAM, OS, g++, cờ, phiên bản OpenMP, ngày đo) |
| `scripts/summarize.py` | median, Q1, Q3, IQR, min, max, std, speedup, efficiency, GB/s → `results/summary/` |
| `scripts/plot.py` | Mọi hình → `results/figures/<problem>_<loai>_<dist>.png` |

## Build `bin/bench` (Git Bash, thư mục gốc repo)

Trong lúc chưa có `merge.hpp` và `dot.hpp`:

```bash
mkdir -p bin
g++ -std=c++17 -O2 -fopenmp -DBENCH_PLACEHOLDER -Iinclude -Ibench \
    bench/bench_main.cpp src/datagen/datagen.cpp -o bin/bench
```

Khi đã có code thật của N1, N2 (đưa dòng này vào `scripts/build.sh`):

```bash
g++ -std=c++17 -O2 -fopenmp -Iinclude bench/bench_main.cpp src/datagen/datagen.cpp \
    src/merge/*.cpp src/dot/*.cpp -o bin/bench
```

## Chạy

```bash
bash scripts/run_all.sh --quick          # chạy thử, kích thước chia 100, ghi vào results_quick/
bash scripts/run_all.sh                  # đo chính thức, ghi vào results/
bash scripts/run_all.sh --only M2        # chạy lại CẢ lượt M2 (dòng cũ được sao lưu rồi xóa)
L=12 bash scripts/run_all.sh             # đặt tay số luồng logic nếu nproc báo sai
```

Một lệnh `bench` riêng lẻ, ví dụ:

```bash
./bin/bench --tag M2 --problem merge --algo path --dist nearly_sorted --n 5e7 \
    --threads 1,2,4,8,12,24 --runs 5 --warmup 1 --seed 42 --out results/raw/merge.csv
```

## Quy ước đo (dùng cho mục 2.6 của báo cáo)

- Dữ liệu sinh **một lần** với seed 42 rồi dùng lại cho mọi số luồng. Với mỗi số luồng: 1 lần warm-up (không ghi) rồi 5 lần đo.
- `t_init_ms`: cấp phát + sinh dữ liệu, đo một lần, ghi lặp lại trên mọi dòng. `t_io_ms`: đọc file `--input`, ngược lại bằng 0.
- `t_partition_ms`: lấy từ `MergeStats::t_partition_ms` (chỉ `naive`, `path`). `t_compute_ms` = thời gian lời gọi hàm trừ `t_partition_ms`. `t_total_ms` = tổng bốn cột.
- Thống kê và speedup dùng **thời gian thuật toán** `t_partition_ms + t_compute_ms` (đổi bằng `summarize.py --metric total`).
- Kiểm tra đúng nằm ngoài vùng đo giờ. merge: so từng phần tử với `std::merge` (mảng C được ghi đè giá trị lạ trước mỗi lần chạy). sort: so với `std::sort`. dot: |kết quả − tham chiếu long double| ≤ 1e-9 · Σ|xᵢyᵢ|. Có lần sai thì `bench` trả mã 1 và `run_all.sh` báo lỗi.
- Speedup S = median(tuần tự) / median(song song), cùng lượt, cùng phân phối, cùng n. Lượt S3 không có bản tuần tự nên mượn `ms_seq` của lượt S1 (n = 5e7, random) và ghi chú trong `check_report.txt`. Efficiency E = S / p.
- GB/s = byte tối thiểu phải đọc + ghi chia median: merge 8(n+m) byte, dot 16n byte; sort để trống. Đây là cận dưới của lưu lượng thật.
- Phân vị: nội suy tuyến tính (numpy mặc định). std: độ lệch chuẩn mẫu (chia R − 1).

## Đồng hồ đo (đổi ngày 24/11/2026)

`bench` đo bằng `std::chrono::steady_clock`, **không** dùng `omp_get_wtime()`. Lý do: lần chạy thử trên máy Windows của Người 3 (g++ 12.1 MinGW-W64, libgomp) cho mọi số đo đều là 0, 1, 2, … hoặc 15–16 ms. Tức `omp_get_wtime` ở đó chỉ chính xác cỡ 1 ms và nhảy theo nhịp ~15,6 ms của đồng hồ hệ thống. Kết quả: 115/125 dòng dot, 274/315 dòng merge, 79/225 dòng sort ghi 0 ms, và `summarize.py` dừng vì chia cho 0. Đây chính là lỗi "thời gian bị làm tròn tới hàng nghìn µs" của báo cáo Nhóm 6 mà file phân công (mục 1.2) đã cảnh báo, và mục đó cho phép dùng `steady_clock`. Kiểm tra độ phân giải trên máy đo:

```bash
g++ -std=c++17 -O2 -fopenmp bench/clock_resolution.cpp -o bin/clock_resolution && ./bin/clock_resolution
```

`bench` cũng tự in cảnh báo nếu đồng hồ thô hơn 10 µs. **N2 cần biết:** nếu `merge_par_path` đo `t_partition_ms` bằng `omp_get_wtime` thì trên Windows con số này sẽ ra 0; nên dùng chung `steady_clock` (ví dụ đặt hàm đo giờ trong `common.hpp` của N1).

## Kiểm tra đầu vào của `bench` (bổ sung 24/11/2026)

- `--tag` chỉ nhận D1, D2, M1, M2, S1, S2, S3 và phải khớp bài: D* với `dot`, M* với `merge`, S* với `sort`. Gõ nhầm (ví dụ `--tag M1 --problem sort`) thì `bench` dừng với mã 2, không ghi dòng sai nhãn vào CSV.
- Bài `dot` chỉ có `--dist random` (vì `gen_vectors` không có tham số phân phối), tránh ghi nhãn phân phối không đúng với dữ liệu.
- `--seed` đọc như số nguyên không dấu 64 bit (đủ 0 … 2⁶⁴ − 1), không qua kiểu `double`.
- Đọc file `--input`: file thiếu số hoặc A, B chưa sắp xếp thì báo lỗi, mã 2. File mẫu và lệnh thử nằm trong `data/sample/README.md`.

## Đã kiểm tra trên Linux ngày 24/11/2026 (chỉ kiểm tra chạy được, số đo không dùng)

| Kiểm tra | Kết quả |
|---|---|
| `test_datagen` với g++ 13 (`-Wall -Wextra -Wpedantic -Wshadow`), với `-fsanitize=address,undefined`, và với clang++ 18 | `ALL PASSED`, không cảnh báo; dấu vân tay seed 42 giống nhau giữa g++ và clang++ |
| `run_all.sh --quick` | 7 lượt, 4 file raw, 5 file summary, 36 hình, `check_report.txt` không cảnh báo; mọi dòng `correct = 1` |
| Đối chiếu `merge_summary.csv` với tính tay từ `merge.csv` (median, số lần đo, speedup, GB/s) | 63/63 cấu hình khớp |
| Kích thước lớn nhất, 1 lần đo | dot 1e8: bộ nhớ đỉnh ≈ 1,5 GB; merge 5e7 + 5e7: ≈ 1,15 GB; sort 5e7: ≈ 0,67 GB |
| Sai số tương đối của `dot_seq` so với tham chiếu `long double` (n = 1e6, 1e7, 1e8) | cỡ 10⁻¹⁴, nhỏ hơn ngưỡng 10⁻⁹ nhiều bậc, nên ngưỡng kiểm tra không báo sai oan |
| 9 trường hợp CLI sai (algo lạ, `--threads 0`, `--n -5`, `--cutoff 0`, tag sai bài…) | đều dừng với mã 2 và thông báo rõ |

Chưa kiểm tra: Windows + Git Bash + MSYS2 UCRT64 (dùng `nguoi3/kiemtra_windows.sh`, chạy một lệnh).

## Ba điểm cần nhóm xác nhận

1. **Cột `m` của bài sort chứa cutoff** (`ms_par`), còn `ms_seq` và `std_sort` ghi 0; bài dot ghi `m = 0`. Lý do: CSV mục 7.4 không có cột cutoff mà lượt S3 cần phân biệt 3 cutoff. Cách khác là thêm cột `cutoff`, nhưng như vậy là đổi hợp đồng mục 7.4.
2. **Cờ thêm, không đổi cột:** `--lb-out` (đường dẫn `loadbalance.csv`, mặc định cạnh `--out`) và `--inner K` (lặp K lần trong một phép đo cho kích thước rất nhỏ, mặc định 1). `loadbalance.csv` được ghi cho mọi lượt có `naive`/`path` (M1 và M2); `plot.py` chỉ vẽ M2.
3. **Bộ nhớ merge 5e7:** A + B + C + mảng tham chiếu = 1,2 GB (kế hoạch ghi 0,8 GB vì chưa tính mảng tham chiếu). Máy 8 GB vẫn đủ.

Trong lúc chờ nhóm trả lời, code dùng phương án đề xuất ở cả ba điểm (cutoff ghi vào cột `m`; hai cờ thêm; giữ mảng tham chiếu). Ngoài ra `--inner` mặc định 1 và `run_all.sh` không dùng nó: kích thước nhỏ nhất của ma trận chính thức (merge 1e5 + 1e5, dot 1e6) chạy cỡ trăm micro giây trở lên, lớn hơn nhiều so với độ phân giải của đồng hồ `std::chrono::steady_clock` (cỡ 0,1 µs, xem mục Đồng hồ đo). Nếu nhóm quyết khác thì chỉ cần sửa `run_all.sh`.

Gợi ý cho `.gitignore`: `bin/`, `results_quick/`, `results/raw/backup/`. Gợi ý cho `.gitattributes`: `*.sh text eol=lf`, để Git trên Windows không đổi `run_all.sh` sang CRLF (bash sẽ báo lỗi `$'\r'`).
