#!/usr/bin/env bash
# Kiểm tra số đo ở p = 16 đã ổn định chưa: merge random, n = m = 5e7, 5 lần khởi động + 15 lần đo,
# lần lượt không ghim luồng và có ghim luồng. CHỈ chạy trên máy đo chính thức (máy Tuấn, WSL2), cắm sạc, đóng ứng dụng nền.
# Ghi vào results_ondinh/, không đụng tới results/.
#   Chạy ở thư mục gốc repo, sau khi build:  bash scripts/do_on_dinh.sh  (đã chạy 24/12/2026, kết quả ở mục 2.7.12)
set -eu
N=${N:-5e7}; OUT=results_ondinh; mkdir -p "$OUT"
run() {  # run <nhãn> <thuật toán> <số luồng>
    ./bin/bench --tag M2 --problem merge --algo "$2" --dist random --n "$N" --threads "$3" \
        --runs 15 --warmup 5 --seed 42 --out "$OUT/$1.csv" --lb-out "$OUT/$1_lb.csv"
}
rm -f "$OUT"/khong_ghim*.csv "$OUT"/co_ghim*.csv
run khong_ghim seq 1
run khong_ghim path 8,16
run khong_ghim naive 16
export OMP_PLACES=threads OMP_PROC_BIND=close
run co_ghim path 16
export OMP_PLACES=cores OMP_PROC_BIND=close
run co_ghim path 8
echo; echo "t_alg (ms) theo thứ tự lần đo:"
for f in khong_ghim co_ghim; do
    awk -F, -v ten="$f" 'NR > 1 { k = $3 " p=" $7; v[k] = v[k] sprintf(" %.1f", $11 + $12) }
        END { for (k in v) print "  " ten, k ":" v[k] }' "$OUT/$f.csv"
done
