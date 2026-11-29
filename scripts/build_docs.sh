#!/usr/bin/env bash
# Biên dịch báo cáo và slide LaTeX ra docs/BaoCao.pdf và docs/Slide.pdf. Chủ sở hữu: Người 1.
# Cần TeX Live có XeLaTeX (WSL Ubuntu: xem README mục 2). Chạy:  bash scripts/build_docs.sh [report|slides]
# Không cài được TeX Live thì xem PDF do GitHub Actions biên dịch (tab Actions của repo).
set -e
cd "$(dirname "$0")/.."

if ! command -v latexmk > /dev/null || ! command -v xelatex > /dev/null; then
    echo "Chua co latexmk/xelatex. Cai tren WSL Ubuntu:"
    echo "  sudo apt install texlive-xetex texlive-latex-extra texlive-lang-other texlive-science latexmk fonts-texgyre"
    exit 1
fi

what=${1:-all}

compile() {  # compile <thư mục> <file .tex> <tên PDF đích trong docs/>
    local dir=$1 tex=$2 out=$3
    echo "[latex] $dir/$tex"
    (cd "$dir" && latexmk -xelatex -interaction=nonstopmode -halt-on-error -outdir=build "$tex" > build.log 2>&1) || {
        echo "Loi bien dich $dir/$tex. 30 dong cuoi cua log:"
        tail -n 30 "$dir/build.log"
        exit 1
    }
    cp "$dir/build/${tex%.tex}.pdf" "docs/$out"
    echo "        -> docs/$out"
}

if [ "$what" = all ] || [ "$what" = report ]; then compile docs/report main.tex BaoCao.pdf; fi
if [ "$what" = all ] || [ "$what" = slides ]; then compile docs/slides slides.tex Slide.pdf; fi

# Nhắc các chỗ chưa viết (\TODO hiện chữ đỏ trong PDF). Trước khi nộp phải còn 0.
n=$(grep -o '\\TODO{' docs/report/*.tex docs/slides/*.tex | wc -l)
echo "Con $n cho \\TODO trong docs/report, docs/slides"
