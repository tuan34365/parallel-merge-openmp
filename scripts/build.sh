#!/usr/bin/env bash
# Build toàn bộ chương trình vào thư mục bin/. Chạy trong Git Bash:  bash scripts/build.sh
# Chương trình nào chưa đủ file nguồn (ví dụ phần của thành viên khác chưa push) sẽ được bỏ qua.
set -e
cd "$(dirname "$0")/.."

CXX=${CXX:-g++}
CXXFLAGS="-std=c++17 -O2 -fopenmp -Wall -Wextra -Iinclude"
# -static: nhúng libstdc++, libgomp vào file .exe. Git Bash có sẵn libstdc++-6.dll bản khác,
# nếu liên kết động thì chương trình có thể nạp nhầm DLL và lỗi khi chạy. Không ảnh hưởng hiệu năng.
# Trên Linux/WSL không cần nên để trống.
case "$(uname -s)" in
    MINGW* | MSYS* | CYGWIN*) LDFLAGS="-static" ;;
    *) LDFLAGS="" ;;
esac
mkdir -p bin

echo "Compiler: $($CXX --version | head -n 1)"
echo "Flags   : $CXXFLAGS $LDFLAGS"

# build <tên chương trình> <file nguồn...>
build() {
    local name=$1
    shift
    for f in "$@"; do
        if [ ! -f "$f" ]; then
            echo "[bo qua] $name: chua co $f"
            return 0
        fi
    done
    echo "[build]  $name"
    $CXX $CXXFLAGS "$@" -o "bin/$name" $LDFLAGS
}

build test_dot     tests/test_dot.cpp src/dot/dot.cpp
build test_datagen tests/test_datagen.cpp src/datagen/datagen.cpp
build test_merge tests/test_merge.cpp src/merge/merge_seq.cpp src/merge/merge_par_naive.cpp \
                 src/merge/merge_path.cpp src/merge/mergesort.cpp src/datagen/datagen.cpp
build bench      bench/bench_main.cpp src/dot/dot.cpp src/merge/merge_seq.cpp \
                 src/merge/merge_par_naive.cpp src/merge/merge_path.cpp src/merge/mergesort.cpp \
                 src/datagen/datagen.cpp
build dot_error  bench/dot_error.cpp src/dot/dot.cpp src/datagen/datagen.cpp

echo "Xong. Cac chuong trinh nam trong bin/"
