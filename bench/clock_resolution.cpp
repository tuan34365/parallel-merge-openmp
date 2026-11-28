// bench/clock_resolution.cpp  (Người 3)
// Đo độ phân giải thực tế của hai đồng hồ: omp_get_wtime() và std::chrono::steady_clock.
// Dùng để chọn đồng hồ cho bench và ghi vào mục 2.6 (phương pháp đo) của báo cáo.
//
// Build và chạy (Git Bash, thư mục gốc repo):
//   g++ -std=c++17 -O2 -fopenmp bench/clock_resolution.cpp -o bin/clock_resolution && ./bin/clock_resolution
//
// Cách đo: gọi đồng hồ liên tục cho tới khi giá trị đổi, ghi bước nhảy nhỏ nhất và trung vị
// qua 200 lần. Bước nhảy đó là độ phân giải thực tế (khác với con số danh nghĩa omp_get_wtick).
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <vector>
#include <omp.h>

template <class F>
static void measure(const char* name, F now) {
    std::vector<double> steps;
    for (int k = 0; k < 200; ++k) {
        double a = now(), b = a;
        long spins = 0;
        while (b == a && spins < 200000000L) { b = now(); ++spins; }
        steps.push_back(b - a);
    }
    std::sort(steps.begin(), steps.end());
    std::printf("%-22s buoc nhay nho nhat = %12.6f us, trung vi = %12.6f us, lon nhat = %12.6f us\n",
                name, steps.front() * 1e6, steps[steps.size() / 2] * 1e6, steps.back() * 1e6);
}

int main() {
    std::printf("omp_get_wtick() (danh nghia) = %.9f s\n", omp_get_wtick());
    measure("omp_get_wtime", [] { return omp_get_wtime(); });
    measure("chrono::steady_clock", [] {
        return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    });
    std::printf("Ket luan: dong ho dung de do phai co trung vi buoc nhay << 100 us "
                "(phep do nho nhat cua ma tran ~0,1 ms).\n");
    return 0;
}
