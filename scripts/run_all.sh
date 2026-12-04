#!/usr/bin/env bash
# scripts/run_all.sh  (Người 3)
#
# Chạy toàn bộ ma trận thí nghiệm (mục 7.5c): D1, D2, M1, M2, S1, S2, S3,
# rồi gọi collect_env.py, summarize.py, plot.py, tables.py. Chạy từ thư mục gốc repo, trong Git Bash:
#
#   bash scripts/build.sh                    # build bin/bench trước (N1)
#   bash scripts/run_all.sh                  # đo chính thức -> results/
#   bash scripts/run_all.sh --quick          # chạy thử kích thước nhỏ -> results_quick/
#   bash scripts/run_all.sh --only M2,S3     # chỉ chạy lại các lượt này
#
# Tùy chọn:
#   --quick        kích thước nhỏ (chia 100), 1 warm-up + 5 lần đo, ghi vào results_quick/
#   --only LIST    danh sách lượt, cách nhau bởi dấu phẩy (mặc định cả 7 lượt)
#   --runs R       số lần đo mỗi cấu hình (mặc định 5, KHÔNG được < 5 cho số liệu chính thức)
#   --no-plot      bỏ qua summarize.py và plot.py
# Biến môi trường:
#   L=12           số luồng logic của máy đo (mặc định tự dò bằng nproc)
#   BENCH=path     đường dẫn chương trình bench (mặc định bin/bench hoặc bin/bench.exe)
#   PYTHON=python  trình thông dịch Python (mặc định tự dò python3/python/py)
#
# Quy tắc "không ghép số liệu của hai lần chạy": trước khi chạy một lượt, mọi dòng
# cũ của lượt đó trong results/raw/*.csv được chuyển sang results/raw/backup/<thời điểm>/
# rồi xóa khỏi file chính. Vì vậy chạy lại lượt nào là thay CẢ lượt đó (tuần tự lẫn song song).

set -u
cd "$(dirname "$0")/.." || exit 1

QUICK=0; ONLY="D1,D2,M1,M2,S1,S2,S3"; RUNS=5; WARMUP=1; SEED=42; DO_PLOT=1
while [ $# -gt 0 ]; do
    case "$1" in
        --quick) QUICK=1 ;;
        --only) ONLY="$2"; shift ;;
        --runs) RUNS="$2"; shift ;;
        --no-plot) DO_PLOT=0 ;;
        -h|--help) sed -n '2,25p' "$0"; exit 0 ;;
        *) echo "run_all: tuy chon khong biet: $1" >&2; exit 2 ;;
    esac
    shift
done

# ------------------------------------------------------------------ công cụ
if [ -z "${BENCH:-}" ]; then
    if [ -x bin/bench.exe ]; then BENCH=bin/bench.exe; else BENCH=bin/bench; fi
fi
if [ ! -x "$BENCH" ]; then
    echo "run_all: khong thay $BENCH. Hay chay 'bash scripts/build.sh' truoc." >&2; exit 2
fi
if [ -z "${PYTHON:-}" ]; then
    for c in python3 python py; do
        # Trên Windows "python3" có thể là lối tắt Microsoft Store không chạy được: thử thật.
        if command -v "$c" >/dev/null 2>&1 && "$c" -c "import pandas, matplotlib" >/dev/null 2>&1; then
            PYTHON="$c"; break
        fi
    done
fi
if [ -z "${PYTHON:-}" ]; then
    echo "run_all: khong tim thay Python co pandas + matplotlib (pip install pandas matplotlib)." >&2
    exit 2
fi

if [ -z "${L:-}" ]; then
    L=$(nproc 2>/dev/null || echo "${NUMBER_OF_PROCESSORS:-}")
fi
case "$L" in ''|*[!0-9]*) echo "run_all: khong do duoc so luong logic, dat L=<so> roi chay lai." >&2; exit 2 ;; esac

# T = {1, 2, 4, 8, L, 2L}, bỏ trùng, sắp tăng dần.
T=$(printf '%s\n' 1 2 4 8 "$L" $((2 * L)) | sort -n | uniq | paste -sd, -)

if [ "$QUICK" = 1 ]; then
    ROOT=results_quick
    D_SIZES="1e4 1e5 1e6";        D_BIG=1e6
    M_SIZES="1e3 1e4 1e5 5e5";    M_BIG=5e5
    S_SIZES="1e4 1e5 5e5";        S_BIG=5e5
else
    ROOT=results
    D_SIZES="1e6 1e7 1e8";        D_BIG=1e8
    M_SIZES="1e5 1e6 1e7 5e7";    M_BIG=5e7
    S_SIZES="1e6 1e7 5e7";        S_BIG=5e7
fi
if [ "$QUICK" = 0 ] && [ "$RUNS" -lt 5 ]; then
    echo "run_all: de bai yeu cau >= 5 lan do cho so lieu chinh thuc." >&2; exit 2
fi
CUTOFFS="1024 16384 262144"
DISTS="random nearly_sorted dup_heavy"

RAW="$ROOT/raw"
mkdir -p "$RAW" "$ROOT/summary" "$ROOT/figures"
LOG="$ROOT/run_all.log"
STAMP=$(date +%Y%m%d_%H%M%S)
FAILS=0

log() { echo "[$(date '+%Y-%m-%d %H:%M:%S')] $*" | tee -a "$LOG"; }

# Xóa các dòng cũ của một lượt (sau khi sao lưu) để không trộn hai lần chạy.
purge_tag() {
    local tag="$1" f bk
    for f in "$RAW"/dot.csv "$RAW"/merge.csv "$RAW"/sort.csv "$RAW"/loadbalance.csv; do
        [ -f "$f" ] || continue
        if awk -F, -v t="$tag" 'NR > 1 && $1 == t { found = 1; exit } END { exit !found }' "$f"; then
            bk="$RAW/backup/$STAMP"; mkdir -p "$bk"
            cp "$f" "$bk/$(basename "$f")"
            awk -F, -v t="$tag" 'NR == 1 || $1 != t' "$f" > "$f.tmp" && mv "$f.tmp" "$f"
            log "  da xoa dong cu cua luot $tag trong $f (ban sao: $bk/)"
        fi
    done
}

# run <tag> <problem> <algo> <dist> <n> <threads> [tham số thêm...]
run() {
    local tag="$1" problem="$2" algo="$3" dist="$4" n="$5" thr="$6"; shift 6
    local t0=$SECONDS rc
    "$BENCH" --tag "$tag" --problem "$problem" --algo "$algo" --dist "$dist" --n "$n" \
        --threads "$thr" --runs "$RUNS" --warmup "$WARMUP" --seed "$SEED" \
        --out "$RAW/$problem.csv" "$@" 2>&1 | tee -a "$LOG"
    rc=${PIPESTATUS[0]}
    if [ "$rc" -ne 0 ]; then
        FAILS=$((FAILS + 1))
        log "  !! LOI (ma $rc): $tag $problem $algo $dist n=$n $*"
    fi
    log "  xong $tag $problem $algo $dist n=$n trong $((SECONDS - t0)) s"
}

wants() { case ",$ONLY," in *",$1,"*) return 0 ;; *) return 1 ;; esac; }

# ------------------------------------------------------------------ bắt đầu
log "===== run_all bat dau: ROOT=$ROOT L=$L T=$T runs=$RUNS warmup=$WARMUP seed=$SEED luot=$ONLY"
"$PYTHON" scripts/collect_env.py --out "$ROOT/env.json" --threads "$T" 2>&1 | tee -a "$LOG"
START=$SECONDS

if wants D1; then
    log "--- D1: dot, doi kich thuoc, p = L"; purge_tag D1
    for n in $D_SIZES; do for a in seq reduction partial partial_pad; do
        run D1 dot "$a" random "$n" "$L"; done; done
fi
if wants D2; then
    log "--- D2: dot, n = $D_BIG, doi so luong"; purge_tag D2
    for a in seq reduction partial partial_pad; do run D2 dot "$a" random "$D_BIG" "$T"; done
fi
if wants M1; then
    log "--- M1: merge, doi kich thuoc, p = L"; purge_tag M1
    for d in $DISTS; do for n in $M_SIZES; do for a in seq naive path; do
        run M1 merge "$a" "$d" "$n" "$L"; done; done; done
fi
if wants M2; then
    log "--- M2: merge, n = m = $M_BIG, doi so luong (+ loadbalance.csv)"; purge_tag M2
    for d in $DISTS; do for a in seq naive path; do run M2 merge "$a" "$d" "$M_BIG" "$T"; done; done
fi
if wants S1; then
    log "--- S1: sort, doi kich thuoc, p = L"; purge_tag S1
    for d in $DISTS; do for n in $S_SIZES; do for a in ms_seq ms_par std_sort; do
        run S1 sort "$a" "$d" "$n" "$L"; done; done; done
fi
if wants S2; then
    log "--- S2: sort, n = $S_BIG, doi so luong"; purge_tag S2
    for d in $DISTS; do for a in ms_seq ms_par; do run S2 sort "$a" "$d" "$S_BIG" "$T"; done; done
fi
if wants S3; then
    log "--- S3: ms_par, random, n = $S_BIG, p = L, doi cutoff"; purge_tag S3
    for c in $CUTOFFS; do run S3 sort ms_par random "$S_BIG" "$L" --cutoff "$c"; done
fi

log "===== do xong sau $(( (SECONDS - START) / 60 )) phut $(( (SECONDS - START) % 60 )) giay; so lenh loi: $FAILS"

if [ "$DO_PLOT" = 1 ]; then
    # Lỗi của script Python cũng tính là lỗi (trước 24/11 bị bỏ qua vì đi qua tee).
    "$PYTHON" scripts/summarize.py --root "$ROOT" 2>&1 | tee -a "$LOG"
    [ "${PIPESTATUS[0]}" -eq 0 ] || { FAILS=$((FAILS + 1)); log "  !! LOI: summarize.py"; }
    "$PYTHON" scripts/plot.py --root "$ROOT" 2>&1 | tee -a "$LOG"
    [ "${PIPESTATUS[0]}" -eq 0 ] || { FAILS=$((FAILS + 1)); log "  !! LOI: plot.py"; }
    "$PYTHON" scripts/tables.py --root "$ROOT" 2>&1 | tee -a "$LOG"
    [ "${PIPESTATUS[0]}" -eq 0 ] || { FAILS=$((FAILS + 1)); log "  !! LOI: tables.py"; }
fi
[ "$FAILS" -eq 0 ] || { log "CO $FAILS LENH LOI: xem $LOG"; exit 1; }
