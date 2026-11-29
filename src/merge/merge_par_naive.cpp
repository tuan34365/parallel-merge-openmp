// TAM THOI (N2): se thay bang code that
// Chưa chia việc: cả mảng do 1 luồng trộn bằng merge_seq. MergeStats ghi trung thực điều đó
// (1 phần tử = n + m), giống bench/placeholder_algos.hpp.
#include "common.hpp"
#include "merge.hpp"

void merge_par_naive(const int32_t* A, std::size_t n, const int32_t* B, std::size_t m, int32_t* C,
                     int, MergeStats* st) {
    Timer t;
    merge_seq(A, n, B, m, C);
    if (st) {
        const double ms = t.elapsed_ms();
        st->elems.assign(1, n + m);
        st->time_ms.assign(1, ms);
        st->t_partition_ms = 0;
        st->t_merge_ms = ms;
    }
}
