// TAM THOI (N2): se thay bang code that
// Tạm dùng std::stable_sort cho cả hai hàm, để test_merge và bench build được.
#include <algorithm>

#include "merge.hpp"

void mergesort_seq(int32_t* a, std::size_t n) { std::stable_sort(a, a + n); }

void mergesort_par(int32_t* a, std::size_t n, int, std::size_t) { std::stable_sort(a, a + n); }
