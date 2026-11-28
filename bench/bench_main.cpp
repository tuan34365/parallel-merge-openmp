// bench/bench_main.cpp  (Người 3)
//
// Chương trình benchmark chung cho 3 bài: dot (tích vô hướng), merge (trộn hai
// mảng đã sắp xếp), sort (merge sort). CLI và cột CSV theo đúng mục 7.3–7.4 của
// file phân công:
//
//   bench --tag {D1|D2|M1|M2|S1|S2|S3} --problem {dot|merge|sort}
//         --algo {seq|reduction|partial|partial_pad|naive|path|ms_seq|ms_par|std_sort}
//         --dist {random|nearly_sorted|dup_heavy} --n <N> [--m <M>] --threads 1,2,4,8,12,24
//         --runs 5 --warmup 1 --seed 42 [--cutoff 16384] [--input data/sample/x.txt]
//         --out results/raw/<problem>.csv
//
// Tùy chọn bổ sung (không đổi cột CSV, chỉ thêm cờ):
//   --lb-out <file>  nơi ghi loadbalance.csv (mặc định: cùng thư mục với --out)
//   --inner <K>      lặp K lần lời gọi trong một phép đo rồi chia cho K (mặc định 1;
//                    chỉ áp dụng cho dot và merge, vì sort làm thay đổi dữ liệu vào)
//
// Kiểm tra đầu vào (thêm 24/11): --tag phải thuộc {D1,D2,M1,M2,S1,S2,S3} và khớp bài
// (D* -> dot, M* -> merge, S* -> sort); dot chỉ có --dist random; --seed đọc bằng strtoull.
//
// Quy ước đo (ghi lại trong báo cáo, mục 2.6):
//   * Dữ liệu sinh MỘT lần (seed cố định) rồi dùng lại cho mọi số luồng.
//   * Với mỗi số luồng: chạy --warmup lần khởi động (không ghi), rồi --runs lần đo.
//   * t_init_ms  : cấp phát + sinh dữ liệu (đo một lần, lặp lại trên mọi dòng).
//   * t_io_ms    : thời gian đọc file khi dùng --input (ngược lại = 0).
//   * t_partition_ms : lấy từ MergeStats::t_partition_ms (chỉ naive/path; còn lại = 0).
//   * t_compute_ms   : thời gian gọi hàm thuật toán trừ t_partition_ms.
//   * t_total_ms = t_init + t_io + t_partition + t_compute.
//   * Thời gian thuật toán dùng để tính speedup = t_partition + t_compute (xem summarize.py).
//   * Kiểm tra đúng (cột correct) KHÔNG nằm trong vùng đo giờ:
//       merge: so từng byte với std::merge;  sort: so với std::sort;
//       dot  : |kết quả − tham chiếu long double| ≤ 1e-9 · Σ|x_i·y_i|.
//   * Với problem = sort, cột m ghi giá trị cutoff của ms_par (ms_seq, std_sort ghi 0),
//     vì CSV không có cột cutoff mà lượt S3 cần phân biệt các cutoff.
//     Với problem = dot, cột m ghi 0.
//
// Biên dịch (trong Git Bash, từ thư mục gốc repo):
//   Bản tạm (chưa có code N1, N2):
//     g++ -std=c++17 -O2 -fopenmp -DBENCH_PLACEHOLDER -Iinclude -Ibench
//         bench/bench_main.cpp src/datagen/datagen.cpp -o bin/bench
//   Bản thật:
//     g++ -std=c++17 -O2 -fopenmp -Iinclude bench/bench_main.cpp src/datagen/datagen.cpp
//         src/merge/*.cpp src/dot/*.cpp -o bin/bench

#include <algorithm>
#include <chrono>
#include <cerrno>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <limits>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <omp.h>

#include "datagen.hpp"
#ifdef BENCH_PLACEHOLDER
#include "placeholder_algos.hpp"
#else
#include "merge.hpp"
#include "dot.hpp"
#endif

namespace {

// ============================================================ đồng hồ đo giờ
// Dùng std::chrono::steady_clock thay cho omp_get_wtime(): libgomp bản MinGW (Windows)
// cho omp_get_wtime độ phân giải chỉ cỡ 1 ms, thực tế nhảy theo nhịp ~15,6 ms của đồng hồ
// hệ thống: chạy thử 24/11 trên máy Windows của Người 3, mọi số đo đều là 0, 1, 2, … hoặc
// 15–16 ms, phép đo dưới 1 ms ra 0. steady_clock của libstdc++ trên MinGW dùng QueryPerformanceCounter
// (độ phân giải cỡ 0,1 µs); trên Linux dùng clock_gettime(CLOCK_MONOTONIC).
double wtime() {
    using clk = std::chrono::steady_clock;
    return std::chrono::duration<double>(clk::now().time_since_epoch()).count();
}

// ============================================================ tham số dòng lệnh
struct Options {
    std::string tag, problem, algo, dist = "random";
    size_t n = 0;
    size_t m = 0;
    bool m_given = false;
    std::vector<int> threads{1};
    int runs = 5;
    int warmup = 1;
    uint64_t seed = 42;
    size_t cutoff = size_t(1) << 14;
    std::string input;   // rỗng = sinh dữ liệu
    std::string out;
    std::string lb_out;  // rỗng = <thư mục của out>/loadbalance.csv
    int inner = 1;
};

[[noreturn]] void die(const std::string& msg) {
    std::fprintf(stderr, "bench: loi: %s\n", msg.c_str());
    std::exit(2);
}

void usage() {
    std::fprintf(stderr,
        "Cach dung:\n"
        "  bench --tag T --problem {dot|merge|sort} --algo A --dist D --n N [--m M]\n"
        "        --threads 1,2,4 --runs 5 --warmup 1 --seed 42 [--cutoff 16384]\n"
        "        [--input file.txt] --out results/raw/<problem>.csv\n"
        "        [--lb-out results/raw/loadbalance.csv] [--inner K]\n"
        "  N, M, cutoff chap nhan dang 1e6, 5e7, 50000000.\n");
}

// Nhận "5e7", "1e6", "50000000". Từ chối số âm, số lẻ (1.5) và số quá lớn.
size_t parse_size(const std::string& s, const char* name) {
    errno = 0;
    char* end = nullptr;
    double v = std::strtod(s.c_str(), &end);
    if (errno != 0 || end == s.c_str() || *end != '\0' || !(v >= 0) || v > 1e15 ||
        std::floor(v) != v)
        die(std::string("gia tri khong hop le cho ") + name + ": '" + s + "'");
    return static_cast<size_t>(v);
}

// Seed là số nguyên không dấu 64 bit, đọc chính xác bằng strtoull (không qua double).
uint64_t parse_seed(const std::string& s) {
    errno = 0;
    char* end = nullptr;
    unsigned long long v = std::strtoull(s.c_str(), &end, 10);
    if (errno != 0 || end == s.c_str() || *end != '\0' || s[0] == '-')
        die("gia tri khong hop le cho --seed: '" + s + "'");
    return static_cast<uint64_t>(v);
}

int parse_int(const std::string& s, const char* name, int lo) {
    char* end = nullptr;
    long v = std::strtol(s.c_str(), &end, 10);
    if (end == s.c_str() || *end != '\0' || v < lo || v > 1000000)
        die(std::string("gia tri khong hop le cho ") + name + ": '" + s + "'");
    return static_cast<int>(v);
}

std::vector<int> parse_threads(const std::string& s) {
    std::vector<int> v;
    std::stringstream ss(s);
    std::string tok;
    while (std::getline(ss, tok, ','))
        if (!tok.empty()) v.push_back(parse_int(tok, "--threads", 1));
    if (v.empty()) die("--threads rong");
    return v;
}

Options parse_args(int argc, char** argv) {
    Options o;
    for (int i = 1; i < argc; ++i) {
        std::string k = argv[i];
        if (k == "-h" || k == "--help") { usage(); std::exit(0); }
        if (i + 1 >= argc) { usage(); die("thieu gia tri sau " + k); }
        std::string v = argv[++i];
        if (k == "--tag") o.tag = v;
        else if (k == "--problem") o.problem = v;
        else if (k == "--algo") o.algo = v;
        else if (k == "--dist") o.dist = v;
        else if (k == "--n") o.n = parse_size(v, "--n");
        else if (k == "--m") { o.m = parse_size(v, "--m"); o.m_given = true; }
        else if (k == "--threads") o.threads = parse_threads(v);
        else if (k == "--runs") o.runs = parse_int(v, "--runs", 1);
        else if (k == "--warmup") o.warmup = parse_int(v, "--warmup", 0);
        else if (k == "--seed") o.seed = parse_seed(v);
        else if (k == "--cutoff") o.cutoff = parse_size(v, "--cutoff");
        else if (k == "--input") o.input = v;
        else if (k == "--out") o.out = v;
        else if (k == "--lb-out") o.lb_out = v;
        else if (k == "--inner") o.inner = parse_int(v, "--inner", 1);
        else { usage(); die("tuy chon khong biet: " + k); }
    }
    if (o.tag.empty()) die("thieu --tag");
    // Lượt hợp lệ và bài tương ứng (mục 7.3, 7.5c): D* -> dot, M* -> merge, S* -> sort.
    static const std::map<std::string, std::string> tag_problem = {
        {"D1", "dot"}, {"D2", "dot"}, {"M1", "merge"}, {"M2", "merge"},
        {"S1", "sort"}, {"S2", "sort"}, {"S3", "sort"},
    };
    if (o.out.empty()) die("thieu --out");
    static const std::map<std::string, std::set<std::string>> allowed = {
        {"dot", {"seq", "reduction", "partial", "partial_pad"}},
        {"merge", {"seq", "naive", "path"}},
        {"sort", {"ms_seq", "ms_par", "std_sort"}},
    };
    auto it = allowed.find(o.problem);
    if (it == allowed.end()) die("--problem phai la dot, merge hoac sort");
    if (!it->second.count(o.algo)) die("--algo '" + o.algo + "' khong hop le voi --problem " + o.problem);
    { Dist d; if (!parse_dist(o.dist, d)) die("--dist phai la random, nearly_sorted hoac dup_heavy"); }
    auto tp = tag_problem.find(o.tag);
    if (tp == tag_problem.end()) die("--tag phai la D1, D2, M1, M2, S1, S2 hoac S3");
    if (tp->second != o.problem) die("--tag " + o.tag + " chi dung cho --problem " + tp->second);
    // gen_vectors không có tham số phân phối: dot luôn là random, tránh ghi nhãn sai vào CSV.
    if (o.problem == "dot" && o.dist != "random") die("bai dot chi co --dist random");
    if (o.input.empty() && o.n == 0) die("thieu --n (hoac dung --input)");
    if (!o.m_given) o.m = o.n;     // mặc định n = m (ma trận thí nghiệm chỉ dùng n = m)
    if (o.problem == "sort" && o.algo == "ms_par" && o.cutoff == 0) die("--cutoff phai > 0");
    // Thuật toán tuần tự bỏ qua --threads và ghi threads = 1 (mục 7.3).
    if (o.algo == "seq" || o.algo == "ms_seq" || o.algo == "std_sort") o.threads = {1};
    if (o.problem == "sort") o.inner = 1;  // sort làm thay đổi dữ liệu vào, không lặp trong
    if (o.lb_out.empty()) {
        size_t pos = o.out.find_last_of("/\\");
        o.lb_out = (pos == std::string::npos ? std::string() : o.out.substr(0, pos + 1)) +
                   "loadbalance.csv";
    }
    return o;
}

Dist to_dist(const std::string& s) {
    Dist d = Dist::Random;
    if (!parse_dist(s, d)) die("--dist khong hop le: " + s);
    return d;
}

// ============================================================ ghi CSV
// Mở file ở chế độ nối thêm. File chưa có/rỗng thì ghi header; đã có thì kiểm
// tra header khớp, tránh trộn hai định dạng trong một file.
class CsvAppender {
public:
    CsvAppender(const std::string& path, const std::string& header) : path_(path) {
        bool need_header = true;
        {
            std::ifstream in(path);
            std::string first;
            if (in && std::getline(in, first)) {
                if (!first.empty() && first.back() == '\r') first.pop_back();
                if (!first.empty()) {
                    if (first != header)
                        die("header cua " + path + " khong khop quy uoc.\n  co : " + first +
                            "\n  can: " + header);
                    need_header = false;
                }
            }
        }
        f_ = std::fopen(path.c_str(), "ab");  // "b": giữ xuống dòng \n trên Windows
        if (!f_) die("khong mo duoc " + path + " (thu muc da ton tai chua?)");
        if (need_header) std::fprintf(f_, "%s\n", header.c_str());
        std::fflush(f_);
    }
    ~CsvAppender() { if (f_) std::fclose(f_); }
    CsvAppender(const CsvAppender&) = delete;
    CsvAppender& operator=(const CsvAppender&) = delete;
    std::FILE* get() { return f_; }
    void flush() { std::fflush(f_); }  // ghi ngay từng dòng: mất điện vẫn giữ dòng đã đo
private:
    std::string path_;
    std::FILE* f_ = nullptr;
};

const char* kRawHeader =
    "tag,problem,algo,dist,n,m,threads,run,t_init_ms,t_io_ms,t_partition_ms,"
    "t_compute_ms,t_total_ms,correct,timestamp";
const char* kLbHeader = "tag,algo,dist,n,m,threads,run,thread_id,elems,time_ms";

struct RowTimes {
    double init_ms = 0, io_ms = 0, partition_ms = 0, compute_ms = 0;
};

void write_raw(CsvAppender& csv, const Options& o, size_t n, size_t m_col, int threads, int run,
               const RowTimes& t, bool correct) {
    double total = t.init_ms + t.io_ms + t.partition_ms + t.compute_ms;
    std::fprintf(csv.get(), "%s,%s,%s,%s,%zu,%zu,%d,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%d,%lld\n",
                 o.tag.c_str(), o.problem.c_str(), o.algo.c_str(), o.dist.c_str(), n, m_col,
                 threads, run, t.init_ms, t.io_ms, t.partition_ms, t.compute_ms, total,
                 correct ? 1 : 0, static_cast<long long>(std::time(nullptr)));
    csv.flush();
}

// ============================================================ đọc file --input
// Định dạng (số cách nhau bởi khoảng trắng/xuống dòng):
//   merge: n m, rồi n số nguyên của A, rồi m số nguyên của B (A, B đã sắp xếp)
//   sort : n,   rồi n số nguyên
//   dot  : n,   rồi n số thực của x, rồi n số thực của y
template <class T>
void read_values(std::ifstream& in, size_t count, std::vector<T>& v, const std::string& path) {
    v.resize(count);
    for (size_t i = 0; i < count; ++i)
        if (!(in >> v[i])) die("file " + path + " thieu du lieu (can them so)");
}

std::ifstream open_input(const std::string& path) {
    std::ifstream in(path);
    if (!in) die("khong mo duoc file input " + path);
    return in;
}

// ============================================================ thống kê nhanh ra màn hình
double median_of(std::vector<double> v) {
    if (v.empty()) return NAN;
    std::sort(v.begin(), v.end());
    size_t k = v.size() / 2;
    return v.size() % 2 ? v[k] : 0.5 * (v[k - 1] + v[k]);
}

void report(const Options& o, size_t n, size_t m_col, int p, const std::vector<double>& alg_ms,
            int n_bad) {
    std::fprintf(stderr, "[%s] %s/%s dist=%s n=%zu m=%zu p=%d: median %.3f ms (%zu lan)%s\n",
                 o.tag.c_str(), o.problem.c_str(), o.algo.c_str(), o.dist.c_str(), n, m_col, p,
                 median_of(alg_ms), alg_ms.size(), n_bad ? "  ** CO KET QUA SAI **" : "");
}

volatile double g_sink = 0.0;  // chặn trình biên dịch bỏ lời gọi dot

// ============================================================ MERGE
int bench_merge(const Options& o) {
    std::vector<int32_t> A, B;
    RowTimes base;
    if (!o.input.empty()) {
        double t0 = wtime();
        std::ifstream in = open_input(o.input);
        size_t n = 0, m = 0;
        if (!(in >> n >> m)) die("dong dau cua " + o.input + " phai la 'n m'");
        read_values(in, n, A, o.input);
        read_values(in, m, B, o.input);
        base.io_ms = (wtime() - t0) * 1e3;
        if (!std::is_sorted(A.begin(), A.end()) || !std::is_sorted(B.begin(), B.end()))
            die("A hoac B trong " + o.input + " chua duoc sap xep");
    } else {
        double t0 = wtime();
        gen_sorted_pair(to_dist(o.dist), o.n, o.m, o.seed, A, B);
        base.init_ms = (wtime() - t0) * 1e3;
    }
    const size_t n = A.size(), m = B.size();
    double tc = wtime();
    std::vector<int32_t> C(n + m);  // cấp phát C cũng tính vào t_init
    base.init_ms += (wtime() - tc) * 1e3;
    std::vector<int32_t> ref(n + m);  // kết quả tham chiếu, ngoài vùng đo giờ
    std::merge(A.begin(), A.end(), B.begin(), B.end(), ref.begin());

    CsvAppender csv(o.out, kRawHeader);
    const bool par = (o.algo != "seq");
    std::unique_ptr<CsvAppender> lb;
    if (par) lb.reset(new CsvAppender(o.lb_out, kLbHeader));

    int total_bad = 0;
    for (int p : o.threads) {
        omp_set_num_threads(p);
        std::vector<double> alg_ms;
        int n_bad = 0;
        for (int r = -o.warmup; r < o.runs; ++r) {
            // Ghi đè C bằng giá trị lạ trước mỗi lần chạy, để lần chạy sai không
            // "ăn may" nhờ kết quả đúng của lần trước. Không nằm trong vùng đo.
            std::fill(C.begin(), C.end(), std::numeric_limits<int32_t>::min());
            MergeStats st;
            double t0 = wtime();
            for (int k = 0; k < o.inner; ++k) {
                if (o.algo == "seq") merge_seq(A.data(), n, B.data(), m, C.data());
                else if (o.algo == "naive")
                    merge_par_naive(A.data(), n, B.data(), m, C.data(), p, k + 1 == o.inner ? &st : nullptr);
                else merge_par_path(A.data(), n, B.data(), m, C.data(), p, k + 1 == o.inner ? &st : nullptr);
            }
            double wall_ms = (wtime() - t0) * 1e3 / o.inner;
            bool ok = (n + m == 0) || std::memcmp(C.data(), ref.data(), (n + m) * sizeof(int32_t)) == 0;
            if (r < 0) continue;  // warm-up: không ghi

            RowTimes t = base;
            t.partition_ms = par ? std::min(st.t_partition_ms, wall_ms) : 0.0;
            t.compute_ms = wall_ms - t.partition_ms;
            write_raw(csv, o, n, m, p, r + 1, t, ok);
            alg_ms.push_back(wall_ms);
            if (!ok) ++n_bad;
            if (lb) {
                for (size_t tid = 0; tid < st.elems.size(); ++tid) {
                    double tm = tid < st.time_ms.size() ? st.time_ms[tid] : NAN;
                    std::fprintf(lb->get(), "%s,%s,%s,%zu,%zu,%d,%d,%zu,%zu,%.6f\n", o.tag.c_str(),
                                 o.algo.c_str(), o.dist.c_str(), n, m, p, r + 1, tid,
                                 st.elems[tid], tm);
                }
                lb->flush();
            }
        }
        report(o, n, m, p, alg_ms, n_bad);
        total_bad += n_bad;
    }
    return total_bad;
}

// ============================================================ SORT
int bench_sort(const Options& o) {
    std::vector<int32_t> orig;
    RowTimes base;
    if (!o.input.empty()) {
        double t0 = wtime();
        std::ifstream in = open_input(o.input);
        size_t n = 0;
        if (!(in >> n)) die("dong dau cua " + o.input + " phai la 'n'");
        read_values(in, n, orig, o.input);
        base.io_ms = (wtime() - t0) * 1e3;
    } else {
        double t0 = wtime();
        gen_array(to_dist(o.dist), o.n, o.seed, orig);
        base.init_ms = (wtime() - t0) * 1e3;
    }
    const size_t n = orig.size();
    std::vector<int32_t> a(n);
    std::vector<int32_t> ref(orig);
    std::sort(ref.begin(), ref.end());
    const size_t m_col = (o.algo == "ms_par") ? o.cutoff : 0;  // xem quy ước ở đầu file

    CsvAppender csv(o.out, kRawHeader);
    int total_bad = 0;
    for (int p : o.threads) {
        omp_set_num_threads(p);
        std::vector<double> alg_ms;
        int n_bad = 0;
        for (int r = -o.warmup; r < o.runs; ++r) {
            std::copy(orig.begin(), orig.end(), a.begin());  // dữ liệu vào mới, ngoài vùng đo
            double t0 = wtime();
            if (o.algo == "ms_seq") mergesort_seq(a.data(), n);
            else if (o.algo == "ms_par") mergesort_par(a.data(), n, p, o.cutoff);
            else std::sort(a.begin(), a.end());
            double wall_ms = (wtime() - t0) * 1e3;
            bool ok = (a == ref);
            if (r < 0) continue;
            RowTimes t = base;
            t.compute_ms = wall_ms;
            write_raw(csv, o, n, m_col, p, r + 1, t, ok);
            alg_ms.push_back(wall_ms);
            if (!ok) ++n_bad;
        }
        report(o, n, m_col, p, alg_ms, n_bad);
        total_bad += n_bad;
    }
    return total_bad;
}

// ============================================================ DOT
int bench_dot(const Options& o) {
    std::vector<double> x, y;
    RowTimes base;
    if (!o.input.empty()) {
        double t0 = wtime();
        std::ifstream in = open_input(o.input);
        size_t n = 0;
        if (!(in >> n)) die("dong dau cua " + o.input + " phai la 'n'");
        read_values(in, n, x, o.input);
        read_values(in, n, y, o.input);
        base.io_ms = (wtime() - t0) * 1e3;
    } else {
        double t0 = wtime();
        gen_vectors(o.n, o.seed, x, y);
        base.init_ms = (wtime() - t0) * 1e3;
    }
    const size_t n = x.size();
    if (y.size() != n) die("x va y khac kich thuoc");
    // Tham chiếu chính xác hơn bằng long double; ngưỡng sai số tỉ lệ với Σ|x_i y_i|
    // (chặn trên của sai số làm tròn), nên không bị hỏng khi tổng gần 0.
    long double ref = 0, abs_sum = 0;
    for (size_t i = 0; i < n; ++i) {
        long double v = static_cast<long double>(x[i]) * y[i];
        ref += v;
        abs_sum += std::fabs(v);
    }
    const double tol = 1e-9 * static_cast<double>(abs_sum);

    CsvAppender csv(o.out, kRawHeader);
    int total_bad = 0;
    for (int p : o.threads) {
        omp_set_num_threads(p);
        std::vector<double> alg_ms;
        int n_bad = 0;
        for (int r = -o.warmup; r < o.runs; ++r) {
            double res = 0;
            double t0 = wtime();
            for (int k = 0; k < o.inner; ++k) {
                if (o.algo == "seq") res = dot_seq(x.data(), y.data(), n);
                else if (o.algo == "reduction") res = dot_par_reduction(x.data(), y.data(), n, p);
                else res = dot_par_partial(x.data(), y.data(), n, p, o.algo == "partial_pad");
                g_sink = g_sink + res;
            }
            double wall_ms = (wtime() - t0) * 1e3 / o.inner;
            bool ok = std::fabs(static_cast<long double>(res) - ref) <= tol;
            if (r < 0) continue;
            RowTimes t = base;
            t.compute_ms = wall_ms;
            write_raw(csv, o, n, 0, p, r + 1, t, ok);
            alg_ms.push_back(wall_ms);
            if (!ok) ++n_bad;
        }
        report(o, n, 0, p, alg_ms, n_bad);
        total_bad += n_bad;
    }
    return total_bad;
}

}  // namespace

int main(int argc, char** argv) {
    Options o = parse_args(argc, argv);
    {   // Cảnh báo nếu đồng hồ quá thô (độ phân giải đo thực tế > 10 µs).
        double a = wtime(), b = a;
        for (int k = 0; k < 1000000 && b == a; ++k) b = wtime();
        if (b - a > 1e-5)
            std::fprintf(stderr, "bench: CANH BAO: dong ho chi chinh xac %.3f ms, so do nho se sai.\n",
                         (b - a) * 1e3);
    }
#ifdef BENCH_PLACEHOLDER
    std::fprintf(stderr, "bench: CANH BAO: ban placeholder (std::merge/std::sort), "
                         "so lieu KHONG dung cho bao cao.\n");
#endif
    int bad = 0;
    try {
        if (o.problem == "merge") bad = bench_merge(o);
        else if (o.problem == "sort") bad = bench_sort(o);
        else bad = bench_dot(o);
    } catch (const std::bad_alloc&) {
        die("khong du bo nho cho kich thuoc nay");
    } catch (const std::exception& e) {
        die(e.what());
    }
    if (bad) {
        std::fprintf(stderr, "bench: %d lan do cho ket qua SAI (correct = 0)\n", bad);
        return 1;
    }
    return 0;
}
