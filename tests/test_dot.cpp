// test_dot.cpp - Kiểm thử tính đúng cho tích vô hướng. Chủ sở hữu: Người 1.
// Chạy: bash scripts/build.sh && ./bin/test_dot
#include <cmath>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

#include "dot.hpp"

static int g_fail = 0, g_pass = 0;

static void check(bool ok, const std::string& what) {
    if (ok) {
        ++g_pass;
    } else {
        ++g_fail;
        std::printf("  [FAIL] %s\n", what.c_str());
    }
}

// Kết quả tham chiếu tính bằng long double (chính xác hơn double).
static long double dot_ref(const std::vector<double>& x, const std::vector<double>& y) {
    long double s = 0.0L;
    for (std::size_t i = 0; i < x.size(); ++i) s += static_cast<long double>(x[i]) * y[i];
    return s;
}

static void check_all(const std::vector<double>& x, const std::vector<double>& y, int p,
                      double rel_tol, const std::string& label) {
    const std::size_t n = x.size();
    const long double ref = dot_ref(x, y);
    const double results[4] = {
        dot_seq(x.data(), y.data(), n),
        dot_par_reduction(x.data(), y.data(), n, p),
        dot_par_partial(x.data(), y.data(), n, p, false),
        dot_par_partial(x.data(), y.data(), n, p, true),
    };
    const char* names[4] = {"seq", "reduction", "partial", "partial_pad"};
    for (int k = 0; k < 4; ++k) {
        const double err = std::fabs(static_cast<double>(results[k] - ref));
        const double scale = std::fabs(static_cast<double>(ref)) > 1.0 ? std::fabs(static_cast<double>(ref)) : 1.0;
        check(err <= rel_tol * scale, label + " algo=" + names[k] + " p=" + std::to_string(p) +
                                          " n=" + std::to_string(n) +
                                          " err=" + std::to_string(err / scale));
    }
}

int main() {
    const int thread_counts[] = {1, 2, 3, 4, 8, 16, 64};  // 64 > n ở các test nhỏ
    const std::size_t sizes[] = {0, 1, 2, 7, 1000, 1000003};  // 1000003 không chia hết cho p

    // 1) Dữ liệu nguyên: x = y = 1 nên kết quả đúng phải là n, tuyệt đối không sai số.
    std::printf("Test 1: x = y = 1 (ket qua phai dung bang n)\n");
    for (std::size_t n : sizes) {
        std::vector<double> x(n, 1.0), y(n, 1.0);
        for (int p : thread_counts) check_all(x, y, p, 0.0, "ones");
    }

    // 2) Dữ liệu ngẫu nhiên trong [0, 1): so với long double, sai số tương đối <= 1e-9.
    std::printf("Test 2: du lieu ngau nhien, sai so tuong doi <= 1e-9\n");
    std::mt19937_64 rng(42);
    std::uniform_real_distribution<double> U(0.0, 1.0);
    for (std::size_t n : sizes) {
        std::vector<double> x(n), y(n);
        for (std::size_t i = 0; i < n; ++i) {
            x[i] = U(rng);
            y[i] = U(rng);
        }
        for (int p : thread_counts) check_all(x, y, p, 1e-9, "random");
    }

    std::printf("\nKet qua: %d pass, %d fail\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
