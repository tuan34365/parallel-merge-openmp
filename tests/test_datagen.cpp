// test_datagen.cpp (Người 3) – kiểm tra nhỏ cho datagen.
// Build (từ thư mục gốc repo):
//   g++ -std=c++17 -O2 -Wall -Wextra -Iinclude tests/test_datagen.cpp src/datagen/datagen.cpp -o test_datagen
// Chạy: ./test_datagen   -> in "ALL PASSED" và trả về 0 nếu đúng.

#include "datagen.hpp"

#include <algorithm>
#include <cstdio>
#include <iterator>
#include <set>
#include <stdexcept>
#include <vector>

static int g_fail = 0;
#define CHECK(cond)                                                           \
    do {                                                                      \
        if (!(cond)) {                                                        \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);       \
            ++g_fail;                                                         \
        }                                                                     \
    } while (0)

using std::vector;
const Dist kAll[] = {Dist::Random, Dist::NearlySorted, Dist::DupHeavy};

static bool in_range(const vector<int32_t>& v, int32_t lo, int32_t hi) {
    for (int32_t x : v) if (x < lo || x >= hi) return false;
    return true;
}

// 1. Kích thước, sắp xếp, miền giá trị của gen_sorted_pair
static void test_pair_basic() {
    for (Dist d : kAll) {
        vector<int32_t> A, B;
        gen_sorted_pair(d, 10000, 7000, 42, A, B);
        CHECK(A.size() == 10000 && B.size() == 7000);
        CHECK(std::is_sorted(A.begin(), A.end()));
        CHECK(std::is_sorted(B.begin(), B.end()));
        CHECK(in_range(A, 0, datagen::kValueMax));
        CHECK(in_range(B, 0, datagen::kValueMax));
        // trường hợp biên: mảng rỗng
        gen_sorted_pair(d, 0, 5, 42, A, B);
        CHECK(A.empty() && B.size() == 5);
        gen_sorted_pair(d, 5, 0, 42, A, B);
        CHECK(A.size() == 5 && B.empty());
    }
}

// 2. dup_heavy: chỉ có giá trị 0..15 và đủ cả 16 giá trị khi n lớn
static void test_dup_heavy() {
    vector<int32_t> A, B, a;
    gen_sorted_pair(Dist::DupHeavy, 100000, 100000, 42, A, B);
    CHECK(in_range(A, 0, datagen::kDupRange) && in_range(B, 0, datagen::kDupRange));
    CHECK(std::set<int32_t>(A.begin(), A.end()).size() == 16);
    gen_array(Dist::DupHeavy, 100000, 42, a);
    CHECK(in_range(a, 0, datagen::kDupRange));
    CHECK(std::set<int32_t>(a.begin(), a.end()).size() == 16);
}

// 3. nearly_sorted (merge): A gần như toàn bộ nhỏ hơn B
static void test_nearly_sorted_pair() {
    const size_t n = 200000;
    vector<int32_t> A, B;
    gen_sorted_pair(Dist::NearlySorted, n, n, 42, A, B);
    const int32_t half = datagen::kValueMax / 2;
    const int32_t ov = static_cast<int32_t>(datagen::kValueMax * datagen::kOverlapFrac);
    CHECK(A.back() < half + ov / 2);
    CHECK(B.front() >= half - ov / 2);
    // Số phần tử A lớn hơn B[0] (rơi vào đoạn chồng lấn): A trải trên 505e6 giá trị,
    // đoạn chồng lấn dài 1e7, nên kỳ vọng ~ 1e7 / 505e6 ~ 2% của n.
    size_t a_over = static_cast<size_t>(A.end() - std::upper_bound(A.begin(), A.end(), B.front()));
    CHECK(a_over > 0 && a_over < n / 20);  // > 0 và < 5%
    std::printf("  nearly_sorted pair: %zu / %zu phan tu A lon hon B[0]\n", a_over, n);
}

// 4. Tái lập: cùng seed -> giống hệt; khác seed -> khác; A không phụ thuộc m
static void test_determinism() {
    for (Dist d : kAll) {
        vector<int32_t> A1, B1, A2, B2;
        gen_sorted_pair(d, 5000, 3000, 42, A1, B1);
        gen_sorted_pair(d, 5000, 3000, 42, A2, B2);
        CHECK(A1 == A2 && B1 == B2);
        vector<int32_t> a1, a2;
        gen_array(d, 5000, 42, a1);
        gen_array(d, 5000, 42, a2);
        CHECK(a1 == a2);
    }
    vector<int32_t> A1, B1, A2, B2;
    gen_sorted_pair(Dist::Random, 5000, 3000, 42, A1, B1);
    gen_sorted_pair(Dist::Random, 5000, 3000, 43, A2, B2);
    CHECK(A1 != A2 && B1 != B2);
    gen_sorted_pair(Dist::Random, 5000, 10, 42, A2, B2);
    CHECK(A1 == A2);  // đổi m không làm đổi A
}

// 5. gen_array: random chưa sắp xếp; nearly_sorted lệch đúng mức
static void test_array() {
    const size_t n = 100000;
    vector<int32_t> a;
    gen_array(Dist::Random, n, 42, a);
    CHECK(a.size() == n && in_range(a, 0, datagen::kValueMax));
    CHECK(!std::is_sorted(a.begin(), a.end()));

    gen_array(Dist::NearlySorted, n, 42, a);
    CHECK(a.size() == n && in_range(a, 0, datagen::kValueMax));
    CHECK(!std::is_sorted(a.begin(), a.end()));
    vector<int32_t> s = a;
    std::sort(s.begin(), s.end());
    size_t moved = 0;
    for (size_t i = 0; i < n; ++i) moved += (a[i] != s[i]);
    CHECK(moved > 0 && moved <= 2 * (n / datagen::kSwapDivisor));
    std::printf("  nearly_sorted array: %zu / %zu vi tri lech so voi ban da sort\n", moved, n);

    gen_array(Dist::Random, 0, 42, a);
    CHECK(a.empty());
    gen_array(Dist::NearlySorted, 1, 42, a);
    CHECK(a.size() == 1);
}

// 6. gen_vectors
static void test_vectors() {
    vector<double> x, y, x2, y2;
    gen_vectors(10000, 42, x, y);
    CHECK(x.size() == 10000 && y.size() == 10000);
    bool ok = true;
    for (size_t i = 0; i < x.size(); ++i)
        if (x[i] < 0.0 || x[i] >= 1.0 || y[i] < 0.0 || y[i] >= 1.0) ok = false;
    CHECK(ok);
    CHECK(x != y);
    gen_vectors(10000, 42, x2, y2);
    CHECK(x == x2 && y == y2);
}

// 7. Trộn thử bằng std::merge (thuật toán tạm trước khi có merge.hpp của Người 2)
static void test_std_merge_smoke() {
    for (Dist d : kAll) {
        vector<int32_t> A, B, C;
        gen_sorted_pair(d, 30000, 20000, 42, A, B);
        std::merge(A.begin(), A.end(), B.begin(), B.end(), std::back_inserter(C));
        CHECK(C.size() == 50000 && std::is_sorted(C.begin(), C.end()));
    }
}

// 8. dist_name / parse_dist
static void test_names() {
    for (Dist d : kAll) {
        Dist e = Dist::Random;
        CHECK(parse_dist(dist_name(d), e) && e == d);
    }
    Dist e = Dist::DupHeavy;
    CHECK(!parse_dist("Random", e) && e == Dist::DupHeavy);
    // Dạng trả về Dist (chữ ký bản Người 1): hợp lệ thì trả đúng, không hợp lệ thì ném ngoại lệ.
    for (Dist d : kAll) CHECK(parse_dist(dist_name(d)) == d);
    bool threw = false;
    try { (void)parse_dist("abc"); } catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);
}

// 9. "Dấu vân tay" dữ liệu: băm FNV-1a 64 bit của dữ liệu sinh với seed 42 (n = 1000, m = 700).
// Các giá trị dưới đây được tính trên Linux (g++ 13 -O2 và clang++ 18 -O0) ngày 24/11/2026.
// Nếu chạy trên Windows (MSYS2 UCRT64) cũng ra đúng các giá trị này thì dữ liệu sinh ra
// giống hệt nhau giữa các máy, tức tính tái lập (mục 2.6) đã được kiểm chứng.
// Băm theo byte của int32/double nên giả định máy little-endian (x86-64, đúng với máy của nhóm).
static uint64_t fnv1a(uint64_t h, const void* p, size_t len) {
    const unsigned char* c = static_cast<const unsigned char*>(p);
    for (size_t i = 0; i < len; ++i) { h ^= c[i]; h *= 1099511628211ULL; }
    return h;
}
static void test_fingerprint() {
    const uint64_t kOffset = 1469598103934665603ULL;
    struct Expect { Dist d; uint64_t pair, arr; };
    const Expect ex[] = {
        {Dist::Random,       0xa958e03ead0ac481ULL, 0xebe6986ce7629a66ULL},
        {Dist::NearlySorted, 0x817c48db8361b82eULL, 0xb5c21ad7b431f012ULL},
        {Dist::DupHeavy,     0x5dad418af98f33a4ULL, 0xf06de2ec5a4f10e7ULL},
    };
    for (const Expect& e : ex) {
        vector<int32_t> A, B, a;
        gen_sorted_pair(e.d, 1000, 700, 42, A, B);
        gen_array(e.d, 1000, 42, a);
        uint64_t hp = fnv1a(fnv1a(kOffset, A.data(), A.size() * sizeof(int32_t)),
                            B.data(), B.size() * sizeof(int32_t));
        uint64_t ha = fnv1a(kOffset, a.data(), a.size() * sizeof(int32_t));
        CHECK(hp == e.pair);
        CHECK(ha == e.arr);
        if (hp != e.pair || ha != e.arr)
            std::printf("  %s: pair=0x%016llx arr=0x%016llx (khac gia tri mong doi)\n", dist_name(e.d),
                        static_cast<unsigned long long>(hp), static_cast<unsigned long long>(ha));
    }
    vector<double> x, y;
    gen_vectors(1000, 42, x, y);
    uint64_t hv = fnv1a(fnv1a(kOffset, x.data(), x.size() * sizeof(double)), y.data(),
                        y.size() * sizeof(double));
    CHECK(hv == 0xf25ee4800d0d50b4ULL);
    std::printf("  fingerprint seed 42: %s\n", g_fail == 0 ? "khop voi Linux" : "XEM LOI O TREN");
}

int main() {
    test_pair_basic();
    test_dup_heavy();
    test_nearly_sorted_pair();
    test_determinism();
    test_array();
    test_vectors();
    test_std_merge_smoke();
    test_names();
    test_fingerprint();
    if (g_fail == 0) std::printf("ALL PASSED\n");
    else std::printf("%d CHECK FAILED\n", g_fail);
    return g_fail == 0 ? 0 : 1;
}
