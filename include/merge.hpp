// merge.hpp - HỢP ĐỒNG giao diện cho Chủ đề 12 (đã chốt ở mục 7.2 file phân công).
// Người 1 đặt sẵn file này để Người 2 và Người 3 làm song song ngay.
// Người 2 cài đặt trong src/merge/: merge_seq.cpp, merge_par_naive.cpp, merge_path.cpp, mergesort.cpp.
// Không tự đổi chữ ký hàm; muốn đổi phải báo cả nhóm.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

struct MergeStats {                  // tùy chọn, truyền nullptr nếu không cần
    std::vector<std::size_t> elems;  // số phần tử mỗi luồng trộn
    std::vector<double> time_ms;     // thời gian trộn của mỗi luồng
    double t_partition_ms = 0;       // thời gian tìm điểm cắt
    double t_merge_ms = 0;           // thời gian trộn
};

void merge_seq(const int32_t* A, std::size_t n, const int32_t* B, std::size_t m, int32_t* C);
void merge_par_naive(const int32_t* A, std::size_t n, const int32_t* B, std::size_t m, int32_t* C,
                     int p, MergeStats* st = nullptr);
void merge_par_path(const int32_t* A, std::size_t n, const int32_t* B, std::size_t m, int32_t* C,
                    int p, MergeStats* st = nullptr);
void mergesort_seq(int32_t* a, std::size_t n);
void mergesort_par(int32_t* a, std::size_t n, int p, std::size_t cutoff = 1 << 14);
