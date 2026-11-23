// datagen.hpp - HỢP ĐỒNG giao diện sinh dữ liệu (đã chốt ở mục 7.2 file phân công).
// Người 1 đặt sẵn file này; Người 3 cài đặt trong src/datagen/datagen.cpp.
// Không tự đổi chữ ký hàm; muốn đổi phải báo cả nhóm.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

enum class Dist { Random, NearlySorted, DupHeavy };

// "random" | "nearly_sorted" | "dup_heavy" <-> Dist
Dist parse_dist(const std::string& s);
const char* dist_name(Dist d);

// Hai mảng đã sắp xếp tăng dần, dùng cho bài merge.
void gen_sorted_pair(Dist d, std::size_t n, std::size_t m, uint64_t seed, std::vector<int32_t>& A,
                     std::vector<int32_t>& B);
// Mảng chưa sắp xếp, dùng cho merge sort.
void gen_array(Dist d, std::size_t n, uint64_t seed, std::vector<int32_t>& a);
// Hai vector số thực, dùng cho tích vô hướng.
void gen_vectors(std::size_t n, uint64_t seed, std::vector<double>& x, std::vector<double>& y);
