# Song song hóa bài toán Trộn hai danh sách đã sắp xếp (Parallel Merge)

Báo cáo nhóm học phần **Tính toán song song (MI4364)**, Khoa Toán – Tin, ĐH Bách khoa Hà Nội.
Nhóm 206 · Chủ đề 12 · C++17 + OpenMP.

- **Bài chung:** tích vô hướng 2 vector (tuần tự, `reduction`, mảng tổng riêng có và không padding).
- **Chủ đề 12:** trộn tuần tự, trộn song song chia theo A (v1), Merge Path (v2), merge sort tuần tự và song song.

## 1. Cấu trúc thư mục

```
include/   common.hpp (đo giờ, ghi CSV), dot.hpp, merge.hpp, datagen.hpp
src/       dot/, merge/, datagen/
bench/     chương trình đo hiệu năng
tests/     test_dot.cpp, test_merge.cpp
scripts/   build.sh, run_tests.sh, run_all.sh, collect_env.py, summarize.py, plot.py, tables.py, build_docs.sh
data/      sample/ (dữ liệu mẫu nhỏ)
results/   raw/, summary/, figures/, tables/, env.json, may_do.txt, run_all.log
docs/      report/ (báo cáo LaTeX), slides/ (Beamer), common/ (kiểu chữ dùng chung)
```

## 2. Cài đặt môi trường

### 2a. WSL2 hoặc Ubuntu (nên dùng, số liệu chính thức đo ở đây)

```bash
sudo apt update && sudo apt install git g++ python3-pandas python3-matplotlib
```

### 2b. Windows 10/11 với MSYS2

Build và test được. Với bản MinGW-w64 g++ 12.1 (msvcrt), các lượt đổi số luồng trong cùng một tiến trình dừng với mã 127 (phụ lục A của báo cáo), nên muốn chạy đủ các lượt đo thì dùng WSL2.

1. Cài [Git for Windows](https://git-scm.com/download/win).
2. Cài [MSYS2](https://www.msys2.org/). Mở **MSYS2 UCRT64**, chạy:
   `pacman -S --needed mingw-w64-ucrt-x86_64-gcc`
3. Thêm `C:\msys64\ucrt64\bin` vào biến môi trường PATH, rồi mở lại VS Code.
4. Cài Python 3.12, sau đó chạy `pip install pandas matplotlib`.
5. Kiểm tra trong Git Bash: `g++ --version`.

**Lưu ý:** clone repo vào đường dẫn **không có dấu tiếng Việt**, ví dụ `D:\ttss-ck-chude12`. g++ của MinGW có thể không đọc được đường dẫn có dấu.

## 3. Build và chạy test

Chạy trong Git Bash, tại thư mục gốc của repo:

```bash
bash scripts/build.sh        # build vào bin/ với cờ -std=c++17 -O2 -fopenmp
bash scripts/run_tests.sh    # chạy mọi bin/test_*
```

## 3b. Báo cáo và slide (LaTeX)

Báo cáo ở `docs/report/`, slide (Beamer) ở `docs/slides/`. Mỗi người chỉ sửa file của mình (bảng ở đầu `docs/report/main.tex` và `docs/slides/slides.tex`).

- **Chưa có biên dịch tự động trên GitHub Actions.** Không cài được TeX Live thì xem bản dựng sẵn `docs/BaoCao.pdf`, `docs/Slide.pdf`.
- **Trên Windows:** TeX Live cho Windows (có `xelatex`, `latexmk`) chạy được `bash scripts/build_docs.sh` trong Git Bash.
- **Trên máy (WSL Ubuntu):** cài một lần
  `sudo apt install texlive-xetex texlive-latex-extra texlive-lang-other texlive-science latexmk fonts-texgyre`,
  rồi chạy `bash scripts/build_docs.sh` → `docs/BaoCao.pdf`, `docs/Slide.pdf`.
- Hình lấy tự động từ `results/figures/` bằng lệnh `\hinh{tên.png}`; chưa có hình thì hiện khung đỏ. Code trích từ file thật bằng `\trichcode`.
- Chỗ chưa viết đánh dấu `\TODO{...}` (chữ đỏ); script in ra số chỗ còn lại.
- Trang bìa: chép `docs/common/thongtin_mau.tex` thành `docs/common/thongtin.tex` (không commit) để điền họ tên, MSSV. Không tải file này lên Overleaf/Prism.

## 4. Chạy thí nghiệm

Cần build trước (mục 3). Chạy từ thư mục gốc repo, trong Git Bash hoặc WSL:

```bash
bash scripts/run_all.sh --quick          # chạy thử, kích thước chia 100, ghi vào results_quick/ (vài chục giây)
bash scripts/run_all.sh                  # đo chính thức, ghi vào results/
bash scripts/run_all.sh --only M2,S3     # chỉ chạy lại các lượt này
```

`run_all.sh` chạy lần lượt 7 lượt đo D1, D2 (tích vô hướng), M1, M2 (merge), S1, S2, S3 (merge sort) theo ma trận ở mục 2.6.3 của báo cáo, mỗi cấu hình 1 lần khởi động + 5 lần đo, seed 42, rồi tự gọi:

| Script | Đầu vào | Đầu ra |
|---|---|---|
| `collect_env.py` | máy đang chạy | `env.json`: CPU, số lõi, RAM, hệ điều hành, compiler, cờ, phiên bản OpenMP, commit |
| `summarize.py` | `raw/*.csv` | `summary/*_summary.csv` (trung vị, Q1, Q3, IQR, speedup, efficiency, GB/s); `summary/check_report.txt` liệt kê cấu hình sai kết quả hoặc dao động mạnh (IQR/trung vị > 10%) |
| `plot.py` | `summary/` | `figures/*.png` |
| `tables.py` | `summary/` | `tables/*.tex`, `tables/*.csv` (bảng chèn thẳng vào báo cáo) |

Các tùy chọn khác: `--runs R` (không dưới 5 cho số chính thức), `--no-plot`; biến môi trường `L` (số luồng logic, mặc định lấy từ `nproc`), `BENCH`, `PYTHON`. Chạy lại một lượt thì dòng cũ của lượt đó được chuyển sang `results/raw/backup/` trước, để không ghép số của hai lần chạy.

Chạy lại riêng bước thống kê và vẽ (không đo lại):

```bash
python scripts/summarize.py --root results
python scripts/plot.py      --root results
python scripts/tables.py    --root results
```

Số trong báo cáo chỉ lấy từ `results/`. `results_quick/` chỉ để kiểm tra chạy được và đã nằm trong `.gitignore`.

## 5. Môi trường đo chính thức

Đo ngày 06/12/2026 trên máy của Người 1, tóm tắt từ `results/env.json` và `results/may_do.txt`:

| Mục | Giá trị |
|---|---|
| CPU | AMD Ryzen 7 8745H, 8 lõi vật lý (cùng loại), 16 luồng logic, L2 1 MB/lõi, L3 16 MB |
| RAM | 16 GB (2 × 8 GB DDR5-5600); WSL2 được cấp 7,4 GB |
| Hệ điều hành | Windows 11 Home, đo trong WSL2 Ubuntu 22.04.5 (kernel 6.18.58.1) |
| Compiler | g++ 11.4.0, `-std=c++17 -O2 -fopenmp`, OpenMP 4.5 |
| Python | 3.10.12, pandas 1.3.5, matplotlib 3.5.1 |
| Đồng hồ | `std::chrono::steady_clock`, bước nhảy 0,04 µs (`results/clock_resolution.txt`) |
| Code dùng để đo | commit `e98a30f` |
| Số luồng | p ∈ {1, 2, 4, 8, 16, 32}, L = 16 |
| Thời gian | 7 lượt trong 14 phút 39 giây, chạy lại M2 2 phút 27 giây; 0 lệnh lỗi (`results/run_all.log`) |

Máy cắm sạc, chế độ nguồn Best performance, tắt ngủ, tạm dừng Windows Update, đóng ứng dụng nền. Kế hoạch ban đầu là đo trên Windows với MSYS2 UCRT64 (mục 2b); nhóm chuyển sang WSL2 vì máy đo đã có sẵn môi trường này, lý do và ảnh hưởng ghi ở báo cáo mục 2.6.

## 6. Nguồn tham khảo và giấy phép

- Bài giảng Tính toán song song, TS. Vũ Thành Nam, Khoa Toán – Tin, ĐH Bách khoa Hà Nội.
- S. Odeh, O. Green, Z. Mwassi, O. Shmueli, Y. Birk, "Merge Path – Parallel Merging Made Simple", IPDPSW 2012: ý tưởng của bản v2 (`merge_par_path`, `co_rank`).
- Thư viện dùng khi chạy: libstdc++ và libgomp của GCC (GPLv3 kèm GCC Runtime Library Exception); pandas (BSD 3-Clause); matplotlib (giấy phép riêng của Matplotlib, dựa trên giấy phép PSF).

## 7. Thành viên

Xem [CONTRIBUTIONS.md](CONTRIBUTIONS.md). Nhật ký sử dụng AI: [AI_USAGE.md](AI_USAGE.md).
