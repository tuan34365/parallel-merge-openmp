// co_rank.hpp - Hàm phụ của Merge Path, dùng trong merge_path.cpp. Chủ sở hữu: Người 2.
// Để ở header riêng (không static trong merge_path.cpp) để tests/test_merge.cpp gọi thẳng được,
// không phải đổi merge.hpp (hợp đồng chung của nhóm).
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>

// Trả về i = số phần tử của A nằm trong k phần tử đầu của C = merge(A, B); j = k - i là số phần tử của B.
// Bằng nhau thì A đứng trước (giống merge_seq và std::merge). Yêu cầu: 0 <= k <= n + m.
// Tìm nhị phân i trên đường chéo i + j = k, đoạn hợp lệ [max(0, k - m), min(k, n)]: O(log min(n, m)).
inline std::size_t co_rank(std::size_t k, const int32_t* A, std::size_t n, const int32_t* B, std::size_t m) {
    std::size_t lo = k > m ? k - m : 0;  // max(0, k - m), viết thế này để không tràn số khi k < m
    std::size_t hi = std::min(k, n);
    while (lo < hi) {
        const std::size_t mid = lo + (hi - lo) / 2;
        // Thử lấy mid phần tử A và k - mid phần tử B. Phần tử A kế tiếp là A[mid], phần tử B lấy sau cùng
        // là B[k - mid - 1]. Chỉ số luôn hợp lệ: mid < hi <= n và k - m <= lo <= mid < hi <= k.
        if (A[mid] <= B[k - mid - 1]) lo = mid + 1;  // A[mid] phải đứng trước B đó -> cần thêm A
        else hi = mid;                               // đủ A rồi (có thể còn thừa) -> thu hẹp về bên trái
    }
    return lo;
}
