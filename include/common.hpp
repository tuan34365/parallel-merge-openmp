// common.hpp - Tiện ích dùng chung cho cả nhóm: đo giờ, ghi CSV, đọc danh sách số luồng.
// Chủ sở hữu: Người 1. Muốn đổi cột CSV phải báo cả nhóm (xem mục 7.4 file phân công).
#pragma once

#include <chrono>
#include <cstddef>
#include <ctime>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

// ---------------------------------------------------------------- Đo giờ
// Dùng std::chrono::steady_clock: đồng hồ đơn điệu (không nhảy khi chỉnh giờ hệ thống),
// độ phân giải dưới 1 micro-giây trên cả Windows (MinGW) lẫn Linux/WSL.
// KHÔNG dùng omp_get_wtime(): trên MinGW nó gọi _ftime64, độ phân giải chỉ 1 ms
// (omp_get_wtick() = 0.001), nên các đoạn ngắn như t_partition sẽ đo ra 0.
inline double now_ms() {
    using namespace std::chrono;
    return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
}

class Timer {
public:
    Timer() : t0_(now_ms()) {}
    void reset() { t0_ = now_ms(); }
    double elapsed_ms() const { return now_ms() - t0_; }

private:
    double t0_;
};

// ---------------------------------------------------------------- Ghi CSV
// Một lần chạy = một dòng trong results/raw/<problem>.csv
struct TimingRecord {
    std::string tag;      // D1, D2, M1, M2, S1, S2, S3
    std::string problem;  // dot | merge | sort
    std::string algo;     // seq | reduction | partial | partial_pad | naive | path | ms_seq | ms_par | std_sort
    std::string dist;     // random | nearly_sorted | dup_heavy
    std::size_t n = 0;
    std::size_t m = 0;
    int threads = 1;
    int run = 0;
    double t_init_ms = 0;       // cấp phát + sinh dữ liệu
    double t_io_ms = 0;         // đọc/ghi file (0 nếu sinh dữ liệu trong bộ nhớ)
    double t_partition_ms = 0;  // tìm điểm cắt (merge); 0 với dot
    double t_compute_ms = 0;    // phần tính toán chính
    double t_total_ms = 0;
    bool correct = false;
};

inline constexpr const char* TIMING_CSV_HEADER =
    "tag,problem,algo,dist,n,m,threads,run,t_init_ms,t_io_ms,t_partition_ms,"
    "t_compute_ms,t_total_ms,correct,timestamp";

// Mỗi luồng một dòng trong results/raw/loadbalance.csv
struct LoadBalanceRecord {
    std::string tag, algo, dist;
    std::size_t n = 0, m = 0;
    int threads = 1, run = 0, thread_id = 0;
    std::size_t elems = 0;
    double time_ms = 0;
};

inline constexpr const char* LOADBALANCE_CSV_HEADER =
    "tag,algo,dist,n,m,threads,run,thread_id,elems,time_ms";

// File chưa tồn tại hoặc rỗng thì cần ghi dòng tiêu đề.
inline bool csv_needs_header(const std::string& path) {
    std::ifstream in(path);
    return !in.good() || in.peek() == std::ifstream::traits_type::eof();
}

inline void append_csv(const std::string& path, const TimingRecord& r) {
    const bool header = csv_needs_header(path);
    std::ofstream out(path, std::ios::app);
    if (header) out << TIMING_CSV_HEADER << '\n';
    out << r.tag << ',' << r.problem << ',' << r.algo << ',' << r.dist << ',' << r.n << ',' << r.m
        << ',' << r.threads << ',' << r.run << ',' << r.t_init_ms << ',' << r.t_io_ms << ','
        << r.t_partition_ms << ',' << r.t_compute_ms << ',' << r.t_total_ms << ','
        << (r.correct ? 1 : 0) << ',' << static_cast<long long>(std::time(nullptr)) << '\n';
}

inline void append_csv(const std::string& path, const LoadBalanceRecord& r) {
    const bool header = csv_needs_header(path);
    std::ofstream out(path, std::ios::app);
    if (header) out << LOADBALANCE_CSV_HEADER << '\n';
    out << r.tag << ',' << r.algo << ',' << r.dist << ',' << r.n << ',' << r.m << ',' << r.threads
        << ',' << r.run << ',' << r.thread_id << ',' << r.elems << ',' << r.time_ms << '\n';
}

// ---------------------------------------------------------------- Tham số dòng lệnh
// "1,2,4,8" -> {1, 2, 4, 8}
inline std::vector<int> parse_int_list(const std::string& s) {
    std::vector<int> out;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, ',')) {
        if (!item.empty()) out.push_back(std::stoi(item));
    }
    return out;
}
