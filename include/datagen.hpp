// datagen.hpp - HỢP ĐỒNG giao diện sinh dữ liệu (đã chốt ở mục 7.2 file phân công).
// Người 1 đặt sẵn file này; Người 3 cài đặt trong src/datagen/datagen.cpp.
// Không tự đổi chữ ký hàm; muốn đổi phải báo cả nhóm.
//
// Người 3 (28/11): giữ nguyên mọi chữ ký của bản Người 1, chỉ THÊM chú thích, hằng số
// trong namespace datagen và một hàm parse_dist dạng trả về bool (cho bench).
//
// Tính tái lập: cùng (Dist, n, m, seed) luôn cho đúng cùng dữ liệu trên mọi
// máy dùng g++ (không dùng std::uniform_int_distribution vì kết quả của nó
// phụ thuộc thư viện chuẩn, xem datagen.cpp).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

enum class Dist { Random, NearlySorted, DupHeavy };

// Sinh hai mảng ĐÃ SẮP XẾP TĂNG DẦN A (n phần tử) và B (m phần tử) cho bài merge.
//   Random       : A, B đều trong [0, kValueMax), rồi sort.
//   NearlySorted : A trong [0, half + ov/2), B trong [half - ov/2, kValueMax),
//                  với half = kValueMax/2, ov = 1% của kValueMax. A gần như toàn bộ
//                  nhỏ hơn B nên A|B gần như đã sắp xếp (trường hợp xấu của v1).
//   DupHeavy     : A, B đều trong [0, 16), rồi sort -> rất nhiều giá trị trùng.
// A và B lấy từ hai dòng số ngẫu nhiên riêng, nên A không phụ thuộc m và B không
// phụ thuộc n.
void gen_sorted_pair(Dist d, size_t n, size_t m, uint64_t seed,
                     std::vector<int32_t>& A, std::vector<int32_t>& B);

// Sinh một mảng CHƯA SẮP XẾP cho merge sort.
//   Random       : đều trong [0, kValueMax).
//   NearlySorted : sinh như Random, sort tăng dần, rồi hoán đổi n/100 cặp vị trí
//                  chọn ngẫu nhiên (1% số phần tử).
//   DupHeavy     : đều trong [0, 16).
void gen_array(Dist d, size_t n, uint64_t seed, std::vector<int32_t>& a);   // cho merge sort

// Sinh hai vector double x, y (n phần tử) đều trong [0, 1) cho bài tích vô hướng.
void gen_vectors(size_t n, uint64_t seed, std::vector<double>& x, std::vector<double>& y);

// ---- Tiện ích cho bench (thêm, không thuộc chữ ký đã chốt) ----
// Tên chuỗi đúng với CLI mục 7.3 và cột dist trong CSV: "random", "nearly_sorted", "dup_heavy".
const char* dist_name(Dist d);
// Đổi chuỗi -> Dist (chữ ký của bản Người 1). Chuỗi không hợp lệ: ném std::invalid_argument.
Dist parse_dist(const std::string& s);
// Như trên nhưng không ném ngoại lệ: trả về false nếu chuỗi không hợp lệ (d giữ nguyên).
bool parse_dist(const std::string& s, Dist& d);

namespace datagen {
constexpr int32_t kValueMax    = 1000000000;  // miền giá trị chung [0, 1e9)
constexpr int32_t kDupRange    = 16;          // miền của dup_heavy: [0, 16)
constexpr double  kOverlapFrac = 0.01;        // nearly_sorted (merge): chồng lấn 1% miền giá trị
constexpr size_t  kSwapDivisor = 100;         // nearly_sorted (sort): số lần hoán đổi = n / 100
}  // namespace datagen
