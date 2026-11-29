// merge_par_naive.cpp - v1: chia đều A thành p đoạn, tìm điểm cắt tương ứng trên B. Chủ sở hữu: Người 2.
//
// Đoạn t (t = 0..p-1) gồm A[a(t) .. a(t+1)) và B[b(t) .. b(t+1)), ghi vào C từ vị trí a(t) + b(t).
//   a(t) = t*q + min(t, r)  với q = n / p, r = n % p: r đoạn đầu nhận thêm 1 phần tử (p > n thì q = 0,
//          n đoạn đầu nhận 1 phần tử, các đoạn sau rỗng).
//   b(t) = số phần tử B NHỎ HƠN HẲN A[a(t)] = std::lower_bound(B, A[a(t)]).
//          Bằng nhau thì A đứng trước (giống std::merge), nên B[j] == A[a(t)] thuộc đoạn t, không thuộc đoạn t-1.
//          (Tài liệu nhóm ghi upper_bound. Với int thì C vẫn đúng, nhưng upper_bound đặt các B bằng A[a(t)]
//          vào đoạn t-1, nên khi có giá trị trùng vắt qua điểm cắt thì cách chia elems khác và không giữ
//          quy tắc ưu tiên A. Ví dụ: A = [1,2,2,5], B = [2,2,3], p = 2 → lower_bound {2, 5}, upper_bound {4, 3}.)
//   b(0) = 0 và b(p) = m luôn đúng; a(t) == n (hết A) thì b(t) = m.
//
// Đo giờ (Timer trong common.hpp, steady_clock; không dùng omp_get_wtime):
//   - Mỗi đoạn t tự tìm hai điểm cắt của mình rồi trộn ngay, KHÔNG có rào chắn giữa hai pha,
//     nên không có "thời điểm kết thúc pha tìm điểm cắt" chung để đo bằng một đồng hồ.
//   - time_ms[t]     = thời gian trộn của đoạn t (0 nếu đoạn rỗng).
//   - t_partition_ms = MAX theo các đoạn của thời gian tìm 2 điểm cắt (2 lần tìm nhị phân).
//   - t_merge_ms     = MAX theo các đoạn của time_ms[t] (đoạn chậm nhất quyết định thời gian trộn).
#include <algorithm>
#include <vector>

#include <omp.h>

#include "common.hpp"
#include "merge.hpp"

void merge_par_naive(const int32_t* A, std::size_t n, const int32_t* B, std::size_t m, int32_t* C,
                     int p, MergeStats* st) {
    if (p < 1) p = 1;
    const std::size_t P = static_cast<std::size_t>(p);
    const std::size_t q = n / P, r = n % P;

    auto a_cut = [&](std::size_t t) { return t * q + std::min(t, r); };
    auto b_cut = [&](std::size_t t, std::size_t at) -> std::size_t {
        if (t == 0) return 0;
        if (at >= n) return m;
        return static_cast<std::size_t>(std::lower_bound(B, B + m, A[at]) - B);
    };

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
            const std::size_t a0 = a_cut(t), a1 = a_cut(t + 1);
            const std::size_t b0 = b_cut(t, a0), b1 = b_cut(t + 1, a1);
            const double t_part = timer.elapsed_ms();

            const std::size_t len = (a1 - a0) + (b1 - b0);
            double t_merge = 0.0;
            if (len > 0) {
                timer.reset();
                merge_seq(A + a0, a1 - a0, B + b0, b1 - b0, C + a0 + b0);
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
