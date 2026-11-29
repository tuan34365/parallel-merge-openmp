// merge_seq.cpp - Trộn tuần tự hai mảng đã sắp xếp bằng hai con trỏ, O(n + m). Chủ sở hữu: Người 2.
#include "merge.hpp"

void merge_seq(const int32_t* A, std::size_t n, const int32_t* B, std::size_t m, int32_t* C) {
    std::size_t i = 0, j = 0, k = 0;  // i chạy trên A, j chạy trên B, k là vị trí ghi trên C
    while (i < n && j < m) {
        // Bằng nhau thì lấy A trước (<=), giống std::merge: trộn ổn định.
        if (A[i] <= B[j]) C[k++] = A[i++];
        else C[k++] = B[j++];
    }
    while (i < n) C[k++] = A[i++];  // một trong hai mảng đã hết: chép nốt phần còn lại
    while (j < m) C[k++] = B[j++];
}
