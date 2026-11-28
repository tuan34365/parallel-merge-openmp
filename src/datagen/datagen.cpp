// datagen.cpp (Người 3) – cài đặt các hàm trong datagen.hpp.
//
// Bộ sinh số: std::mt19937_64. Chuỗi bit nó sinh ra được chuẩn C++ quy định
// chính xác, nên cùng seed cho cùng dãy số trên mọi trình biên dịch.
// Ngược lại, std::uniform_int_distribution / uniform_real_distribution thì
// chuẩn KHÔNG quy định thuật toán, nên libstdc++ (g++) và MSVC có thể cho kết
// quả khác nhau. Vì vậy ở đây tự đổi số 64 bit sang miền cần dùng.
//
// Sinh dữ liệu chạy tuần tự (1 luồng). Thời gian này được bench tính vào t_init.

#include "datagen.hpp"

#include <algorithm>
#include <random>
#include <stdexcept>
#include <utility>

namespace {

// SplitMix64: trộn bit một số 64 bit. Dùng để tách một seed thành nhiều seed
// con độc lập (cho A, cho B, cho x, cho y, ...).
uint64_t splitmix64(uint64_t x) {
    x += 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

// Seed con cho "dòng" số thứ stream, sinh từ seed gốc.
uint64_t derive_seed(uint64_t seed, uint64_t stream) {
    return splitmix64(seed ^ splitmix64(stream));
}

// Mã số dòng cho từng loại dữ liệu (cố định, đừng đổi để giữ tái lập).
enum : uint64_t { kStreamA = 1, kStreamB = 2, kStreamArray = 3, kStreamX = 4, kStreamY = 5 };

class Rng {
public:
    explicit Rng(uint64_t seed) : eng_(seed) {}

    // Số nguyên trong [0, bound), bound > 0.
    // Lấy dư có độ lệch tối đa bound / 2^64 (với bound <= 1e9 là < 1e-10), bỏ qua được.
    uint64_t below(uint64_t bound) { return eng_() % bound; }

    // Số nguyên int32 trong [lo, hi), lo < hi.
    int32_t uniform_int(int32_t lo, int32_t hi) {
        const uint64_t range = static_cast<uint64_t>(static_cast<int64_t>(hi) - lo);
        return static_cast<int32_t>(static_cast<int64_t>(lo) + static_cast<int64_t>(below(range)));
    }

    // Số thực trong [0, 1): lấy 53 bit cao (đúng số bit phần định trị của double) rồi chia 2^53.
    double uniform01() { return static_cast<double>(eng_() >> 11) * (1.0 / 9007199254740992.0); }

private:
    std::mt19937_64 eng_;
};

// Ghi n số nguyên đều trong [lo, hi) vào v.
void fill_uniform(std::vector<int32_t>& v, size_t n, int32_t lo, int32_t hi, Rng& rng) {
    v.resize(n);
    for (size_t i = 0; i < n; ++i) v[i] = rng.uniform_int(lo, hi);
}

}  // namespace

void gen_sorted_pair(Dist d, size_t n, size_t m, uint64_t seed,
                     std::vector<int32_t>& A, std::vector<int32_t>& B) {
    using namespace datagen;
    Rng ra(derive_seed(seed, kStreamA));
    Rng rb(derive_seed(seed, kStreamB));

    switch (d) {
    case Dist::Random:
        fill_uniform(A, n, 0, kValueMax, ra);
        fill_uniform(B, m, 0, kValueMax, rb);
        break;
    case Dist::NearlySorted: {
        // half = 5e8, ov = 1e7: A trong [0, 505e6), B trong [495e6, 1e9).
        // Hai miền chỉ chung nhau đoạn [495e6, 505e6) dài 1% miền giá trị.
        const int32_t half = kValueMax / 2;
        const int32_t ov   = static_cast<int32_t>(kValueMax * kOverlapFrac);
        fill_uniform(A, n, 0, half + ov / 2, ra);
        fill_uniform(B, m, half - ov / 2, kValueMax, rb);
        break;
    }
    case Dist::DupHeavy:
        fill_uniform(A, n, 0, kDupRange, ra);
        fill_uniform(B, m, 0, kDupRange, rb);
        break;
    }
    std::sort(A.begin(), A.end());
    std::sort(B.begin(), B.end());
}

void gen_array(Dist d, size_t n, uint64_t seed, std::vector<int32_t>& a) {
    using namespace datagen;
    Rng rng(derive_seed(seed, kStreamArray));

    switch (d) {
    case Dist::Random:
        fill_uniform(a, n, 0, kValueMax, rng);
        break;
    case Dist::NearlySorted: {
        fill_uniform(a, n, 0, kValueMax, rng);
        std::sort(a.begin(), a.end());
        // Hoán đổi n/100 cặp (i, j) chọn ngẫu nhiên trên toàn mảng.
        // Nhiều nhất 2 * (n/100) = 2% vị trí bị đổi chỗ.
        const size_t swaps = n / kSwapDivisor;
        for (size_t k = 0; k < swaps; ++k) {
            const size_t i = static_cast<size_t>(rng.below(n));
            const size_t j = static_cast<size_t>(rng.below(n));
            std::swap(a[i], a[j]);
        }
        break;
    }
    case Dist::DupHeavy:
        fill_uniform(a, n, 0, kDupRange, rng);
        break;
    }
}

void gen_vectors(size_t n, uint64_t seed, std::vector<double>& x, std::vector<double>& y) {
    Rng rx(derive_seed(seed, kStreamX));
    Rng ry(derive_seed(seed, kStreamY));
    x.resize(n);
    y.resize(n);
    for (size_t i = 0; i < n; ++i) x[i] = rx.uniform01();
    for (size_t i = 0; i < n; ++i) y[i] = ry.uniform01();
}

const char* dist_name(Dist d) {
    switch (d) {
    case Dist::Random:       return "random";
    case Dist::NearlySorted: return "nearly_sorted";
    case Dist::DupHeavy:     return "dup_heavy";
    }
    return "unknown";
}

bool parse_dist(const std::string& s, Dist& d) {
    if (s == "random")        { d = Dist::Random;       return true; }
    if (s == "nearly_sorted") { d = Dist::NearlySorted; return true; }
    if (s == "dup_heavy")     { d = Dist::DupHeavy;     return true; }
    return false;
}

Dist parse_dist(const std::string& s) {
    Dist d = Dist::Random;
    if (!parse_dist(s, d))
        throw std::invalid_argument("parse_dist: '" + s + "' khong phai random, nearly_sorted hoac dup_heavy");
    return d;
}
