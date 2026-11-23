// dot.hpp - Bài chung: tích vô hướng 2 vector. Chủ sở hữu: Người 1.
#pragma once

#include <cstddef>

// Tuần tự: một vòng lặp cộng dồn.
double dot_seq(const double* x, const double* y, std::size_t n);

// Song song: #pragma omp parallel for reduction(+:sum) schedule(static).
double dot_par_reduction(const double* x, const double* y, std::size_t n, int p);

// Song song "thủ công": mỗi luồng cộng vào ô riêng của một mảng tổng chung, cuối cùng cộng các ô.
//   padded = false: các ô nằm sát nhau, nhiều ô chung một cache line 64 byte -> false sharing.
//   padded = true : mỗi ô chiếm trọn một cache line -> không false sharing.
double dot_par_partial(const double* x, const double* y, std::size_t n, int p, bool padded);
