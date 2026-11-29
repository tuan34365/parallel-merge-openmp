// merge_path.cpp - v2 (Merge Path): chia đều mảng kết quả C thành p đoạn. Chủ sở hữu: Người 2.
//
// Đoạn t (t = 0..p-1) phụ trách C[k(t) .. k(t+1)):
//   k(t) = t*q + min(t, r)  với q = (n + m) / p, r = (n + m) % p: r đoạn đầu dài thêm 1, nên số phần tử
//          các đoạn chênh nhau tối đa 1, với MỌI phân phối dữ liệu (khác v1).
//   i(t) = co_rank(k(t)) = số phần tử A trong k(t) phần tử đầu của C; j(t) = k(t) - i(t).
//   Đoạn t trộn A[i(t) .. i(t+1)) với B[j(t) .. j(t+1)) bằng merge_seq, ghi vào C + k(t).
// Mỗi luồng tự tính co_rank ở hai đầu đoạn của mình: không trao đổi gì với luồng khác.
//
// Đo giờ: GIỐNG HỆT v1 (merge_par_naive.cpp) để so sánh công bằng:
//   - time_ms[t]     = thời gian trộn của đoạn t (0 nếu đoạn rỗng).
//   - t_partition_ms = MAX theo các đoạn của thời gian tìm 2 điểm cắt (2 lần co_rank).
//   - t_merge_ms     = MAX theo các đoạn của time_ms[t].
#include <algorithm>
#include <vector>

#include <omp.h>

#include "co_rank.hpp"
#include "common.hpp"
#include "merge.hpp"

void merge_par_path(const int32_t* A, std::size_t n, const int32_t* B, std::size_t m, int32_t* C,
                    int p, MergeStats* st) {
    if (p < 1) p = 1;
    const std::size_t P = static_cast<std::size_t>(p);
    const std::size_t N = n + m;
    const std::size_t q = N / P, r = N % P;

    auto k_cut = [&](std::size_t t) { return t * q + std::min(t, r); };

    // Cấp phát TRƯỚC vùng song song; trong vùng song song mỗi đoạn chỉ ghi vào ô [t] của riêng nó.
    std::vector<double> part_ms;
    if (st) {
        st->elems.assign(P, 0);
        st->time_ms.assign(P, 0.0);
        part_ms.assign(P, 0.0);
    }

#pragma omp parallel num_threads(p)
    {
        // Phòng khi OpenMP cấp ít luồng hơn p: mỗi luồng làm các đoạn tid, tid + nth, ...
        const std::size_t nth = static_cast<std::size_t>(omp_get_num_threads());
        for (std::size_t t = static_cast<std::size_t>(omp_get_thread_num()); t < P; t += nth) {
            Timer timer;  // biến cục bộ của luồng
            const std::size_t k0 = k_cut(t), k1 = k_cut(t + 1);
            const std::size_t i0 = co_rank(k0, A, n, B, m), i1 = co_rank(k1, A, n, B, m);
            const std::size_t j0 = k0 - i0, j1 = k1 - i1;
            const double t_part = timer.elapsed_ms();

            const std::size_t len = k1 - k0;
            double t_merge = 0.0;
            if (len > 0) {
                timer.reset();
                merge_seq(A + i0, i1 - i0, B + j0, j1 - j0, C + k0);
                t_merge = timer.elapsed_ms();
            }
            if (st) {
                st->elems[t] = len;
                st->time_ms[t] = t_merge;
                part_ms[t] = t_part;
            }
        }
    }  // rào chắn ngầm: mọi đoạn đã trộn xong

    if (st) {
        st->t_partition_ms = *std::max_element(part_ms.begin(), part_ms.end());
        st->t_merge_ms = *std::max_element(st->time_ms.begin(), st->time_ms.end());
    }
}
