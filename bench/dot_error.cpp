// dot_error.cpp - Sai số làm tròn của 4 cách tính tích vô hướng theo số luồng (mục 1.5, RQ5).
// Chủ sở hữu: Người 1. Không đo thời gian, chỉ đo sai số, nên không cần chạy trên máy đo.
//
// Chạy:  bash scripts/build.sh && ./bin/dot_error [results/raw/dot_error.csv]
//
// Với mỗi phân phối, n và số luồng p, tính kết quả của seq, reduction, partial, partial_pad
// rồi so với tham chiếu tính bằng long double:
//   rel_err = |kết quả - ref| / |ref|
//   cond    = sum|x_i y_i| / |sum x_i y_i|   (số điều kiện của phép tổng; = 1 khi mọi tích >= 0)
// Hai phân phối:
//   random01 : x, y đều trong [0, 1) (giống bench), mọi tích >= 0, cond = 1.
//   signed   : x' = 2x - 1, y' = 2y - 1 trong [-1, 1), có triệt tiêu, cond lớn.
// Mỗi cấu hình chạy 3 lần (cột rep) để xem kết quả có đổi giữa các lần chạy không:
// thứ tự cộng các tổng riêng của reduction do runtime OpenMP quyết định.
#include <omp.h>

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "datagen.hpp"
#include "dot.hpp"

int main(int argc, char** argv) {
    const std::string out = argc > 1 ? argv[1] : "results/raw/dot_error.csv";
    std::FILE* f = std::fopen(out.c_str(), "w");
    if (!f) {
        std::fprintf(stderr, "dot_error: khong mo duoc %s\n", out.c_str());
        return 1;
    }
    std::fprintf(f, "dist,n,algo,threads,rep,result,ref,rel_err,cond\n");

    const int L = omp_get_num_procs();
    std::vector<int> threads = {1, 2, 4, 8};
    for (int t : {L, 2 * L})
        if (t > threads.back()) threads.push_back(t);
    const size_t sizes[] = {1000000, 10000000, 100000000};
    const char* dists[] = {"random01", "signed"};
    const char* names[] = {"seq", "reduction", "partial", "partial_pad"};
    const uint64_t seed = 42;

    for (const char* dist : dists) {
        for (size_t n : sizes) {
            std::vector<double> x, y;
            gen_vectors(n, seed, x, y);
            if (std::string(dist) == "signed")
                for (size_t i = 0; i < n; ++i) x[i] = 2.0 * x[i] - 1.0, y[i] = 2.0 * y[i] - 1.0;

            long double ref = 0, abs_sum = 0;
            for (size_t i = 0; i < n; ++i) {
                const long double v = static_cast<long double>(x[i]) * y[i];
                ref += v;
                abs_sum += std::fabs(v);
            }
            const double cond = static_cast<double>(abs_sum / std::fabs(ref));

            for (int p : threads) {
                for (int rep = 1; rep <= 3; ++rep) {
                    const double r[4] = {
                        dot_seq(x.data(), y.data(), n),
                        dot_par_reduction(x.data(), y.data(), n, p),
                        dot_par_partial(x.data(), y.data(), n, p, false),
                        dot_par_partial(x.data(), y.data(), n, p, true),
                    };
                    for (int k = 0; k < 4; ++k) {
                        if (k == 0 && p != 1) continue;  // seq không phụ thuộc p
                        const double rel = static_cast<double>(std::fabs(r[k] - ref) / std::fabs(ref));
                        std::fprintf(f, "%s,%zu,%s,%d,%d,%.17g,%.21Lg,%.6e,%.6e\n", dist, n, names[k],
                                     k == 0 ? 1 : p, rep, r[k], ref, rel, cond);
                    }
                }
            }
            std::printf("xong %s n=%zu\n", dist, n);
        }
    }
    std::fclose(f);
    std::printf("Ghi %s\n", out.c_str());
    return 0;
}
