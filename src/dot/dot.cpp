// dot.cpp - Cài đặt tích vô hướng tuần tự và song song. Chủ sở hữu: Người 1.
#include "dot.hpp"

#include <omp.h>

#include <vector>

double dot_seq(const double* x, const double* y, std::size_t n) {
    double sum = 0.0;
    for (std::size_t i = 0; i < n; ++i) sum += x[i] * y[i];
    return sum;
}

double dot_par_reduction(const double* x, const double* y, std::size_t n, int p) {
    if (p < 1) p = 1;
    double sum = 0.0;
    // reduction: mỗi luồng có bản sao riêng của sum (khởi tạo 0), cuối vòng lặp OpenMP cộng gộp lại.
    // schedule(static): chia vòng lặp thành p khối liền nhau, xử lý được cả khi n không chia hết cho p.
#pragma omp parallel for num_threads(p) reduction(+ : sum) schedule(static)
    for (std::size_t i = 0; i < n; ++i) sum += x[i] * y[i];
    return sum;
}

namespace {
// alignas(64) làm sizeof(PaddedDouble) = 64 byte = 1 cache line,
// nên ô của luồng t và ô của luồng t+1 không bao giờ chung cache line.
struct alignas(64) PaddedDouble {
    double v;
};
}  // namespace

double dot_par_partial(const double* x, const double* y, std::size_t n, int p, bool padded) {
    if (p < 1) p = 1;
    std::vector<double> plain(padded ? 0 : p, 0.0);
    std::vector<PaddedDouble> pad(padded ? p : 0, PaddedDouble{0.0});

#pragma omp parallel num_threads(p)
    {
        const int t = omp_get_thread_num();
        const int nt = omp_get_num_threads();  // có thể nhỏ hơn p nếu hệ thống cấp ít luồng hơn
        // Chia khối có xử lý phần dư: luồng t nhận đoạn [n*t/nt, n*(t+1)/nt).
        const std::size_t begin = n * static_cast<std::size_t>(t) / nt;
        const std::size_t end = n * static_cast<std::size_t>(t + 1) / nt;

        // Cố ý cộng thẳng vào bộ nhớ dùng chung (không dùng biến cục bộ) để thấy rõ false sharing.
        // BẮT BUỘC có volatile: không có nó, g++ -O2 biết acc trỏ vào vùng nhớ vừa cấp phát bằng
        // new (không thể trùng x, y), nên giữ tổng trong thanh ghi và chỉ ghi ra bộ nhớ MỘT lần ở
        // cuối -> không còn false sharing để đo (đã kiểm tra mã máy ngày 28/11).
        // volatile buộc mỗi vòng lặp đọc và ghi *acc ra bộ nhớ. Cả hai bản (padded / không padded)
        // đều dùng volatile nên so sánh vẫn công bằng: chênh lệch còn lại chỉ do false sharing.
        volatile double* acc = padded ? &pad[t].v : &plain[t];
        for (std::size_t i = begin; i < end; ++i) *acc = *acc + x[i] * y[i];
    }

    double sum = 0.0;
    for (int t = 0; t < p; ++t) sum += padded ? pad[t].v : plain[t];
    return sum;
}
