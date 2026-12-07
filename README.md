# Song song hóa bài toán Trộn hai danh sách đã sắp xếp (Parallel Merge)

Đồ án cuối kỳ học phần **Lập trình Tính toán song song (MI4364)**, Khoa Toán – Tin, ĐH Bách khoa Hà Nội.
Nhóm ___ · Chủ đề 12 · C++17 + OpenMP.

- **Bài chung:** tích vô hướng 2 vector (tuần tự, `reduction`, mảng tổng riêng có và không padding).
- **Chủ đề 12:** trộn tuần tự, trộn song song chia theo A (v1), Merge Path (v2), merge sort tuần tự và song song.

> README đang ở bản đầu. Mục "Chạy thí nghiệm" sẽ bổ sung khi có `bench` và `run_all.sh`.

## 1. Cấu trúc thư mục

```
include/   common.hpp (đo giờ, ghi CSV), dot.hpp, merge.hpp, datagen.hpp
src/       dot/, merge/, datagen/
bench/     chương trình đo hiệu năng
tests/     test_dot.cpp, test_merge.cpp
scripts/   build.sh, run_tests.sh, run_all.sh, collect_env.py, summarize.py, plot.py
data/      sample/ (dữ liệu mẫu nhỏ)
results/   raw/, summary/, figures/, env.json
docs/      report/ (báo cáo LaTeX), slides/ (Beamer), common/ (kiểu chữ dùng chung)
```

## 2. Cài đặt môi trường (Windows 10/11)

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

- **Chưa có biên dịch tự động trên GitHub Actions.** Không cài được TeX Live thì nhờ N1 gửi `docs/BaoCao.pdf`.
- **Trên Windows:** TeX Live cho Windows (có `xelatex`, `latexmk`) chạy được `bash scripts/build_docs.sh` trong Git Bash.
- **Trên máy (WSL Ubuntu):** cài một lần
  `sudo apt install texlive-xetex texlive-latex-extra texlive-lang-other texlive-science latexmk fonts-texgyre`,
  rồi chạy `bash scripts/build_docs.sh` → `docs/BaoCao.pdf`, `docs/Slide.pdf`.
- Hình lấy tự động từ `results/figures/` bằng lệnh `\hinh{tên.png}`; chưa có hình thì hiện khung đỏ. Code trích từ file thật bằng `\trichcode`.
- Chỗ chưa viết đánh dấu `\TODO{...}` (chữ đỏ); script in ra số chỗ còn lại.
- Trang bìa: chép `docs/common/thongtin_mau.tex` thành `docs/common/thongtin.tex` (không commit) để điền họ tên, MSSV. Không tải file này lên Overleaf/Prism.

## 4. Chạy thí nghiệm

*(Người 3 bổ sung: cách chạy `scripts/run_all.sh`, `summarize.py`, `plot.py`.)*

## 5. Môi trường đo chính thức

*(Lấy từ `results/env.json`: CPU, số lõi, RAM, hệ điều hành, compiler, cờ tối ưu, phiên bản OpenMP.)*

## 6. Nguồn tham khảo và giấy phép

- Bài giảng Tính toán song song, TS. Vũ Thành Nam, Khoa Toán – Tin, ĐH Bách khoa Hà Nội.
- *(Ghi mọi thư viện hoặc đoạn mã tham khảo bên ngoài kèm giấy phép của nó, nếu có.)*

## 7. Thành viên

Xem [CONTRIBUTIONS.md](CONTRIBUTIONS.md). Nhật ký sử dụng AI: [AI_USAGE.md](AI_USAGE.md).
