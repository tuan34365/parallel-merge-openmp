// bench/placeholder_algos.hpp  (Nguoi 3)
//
// THUAT TOAN TAM (placeholder) de dung va kiem thu khung benchmark trong luc
// chua co merge.hpp (Nguoi 2) va dot.hpp (Nguoi 1).
//
//  - Chi duoc include khi bien dich voi -DBENCH_PLACEHOLDER.
//  - Chu ky ham GIONG HET muc 7.2 cua file phan cong, nen khi co code that chi
//    can bo co -DBENCH_PLACEHOLDER va them src/merge/*.cpp, src/dot/*.cpp vao lenh g++.
//  - Moi ham "song song" o day thuc chat chay TUAN TU (std::merge, std::sort,
//    vong lap don). So lieu do bang ban nay KHONG duoc dua vao bao cao.
#pragma once
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <vector>
#include <omp.h>

// ---------------------------------------------------------------- merge.hpp
struct MergeStats {
    std::vector<size_t> elems;
    std::vector<double> time_ms;
    double t_partition_ms = 0, t_merge_ms = 0;
};

inline void merge_seq(const int32_t* A, size_t n, const int32_t* B, size_t m, int32_t* C) {
    std::merge(A, A + n, B, B + m, C);
}

// Placeholder: khong chia viec, ca mang do 1 luong (luong 0) tron.
// MergeStats ghi trung thuc dieu do: 1 phan tu duy nhat = n + m.
inline void placeholder_merge_with_stats(const int32_t* A, size_t n, const int32_t* B, size_t m,
                                         int32_t* C, MergeStats* st) {
    double t0 = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    std::merge(A, A + n, B, B + m, C);
    double t1 = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    if (st) {
        st->elems.assign(1, n + m);
        st->time_ms.assign(1, (t1 - t0) * 1e3);
        st->t_partition_ms = 0.0;
        st->t_merge_ms = (t1 - t0) * 1e3;
    }
}
inline void merge_par_naive(const int32_t* A, size_t n, const int32_t* B, size_t m, int32_t* C,
                            int /*p*/, MergeStats* st = nullptr) {
    placeholder_merge_with_stats(A, n, B, m, C, st);
}
inline void merge_par_path(const int32_t* A, size_t n, const int32_t* B, size_t m, int32_t* C,
                           int /*p*/, MergeStats* st = nullptr) {
    placeholder_merge_with_stats(A, n, B, m, C, st);
}
inline void mergesort_seq(int32_t* a, size_t n) { std::stable_sort(a, a + n); }
inline void mergesort_par(int32_t* a, size_t n, int /*p*/, size_t /*cutoff*/ = 1 << 14) {
    std::stable_sort(a, a + n);
}

// ------------------------------------------------------------------ dot.hpp
inline double dot_seq(const double* x, const double* y, size_t n) {
    double s = 0.0;
    for (size_t i = 0; i < n; ++i) s += x[i] * y[i];
    return s;
}
inline double dot_par_reduction(const double* x, const double* y, size_t n, int /*p*/) {
    return dot_seq(x, y, n);
}
inline double dot_par_partial(const double* x, const double* y, size_t n, int /*p*/, bool /*padded*/) {
    return dot_seq(x, y, n);
}
