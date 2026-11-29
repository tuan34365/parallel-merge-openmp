// test_merge.cpp - Kiểm thử tính đúng cho bài merge và merge sort. Chủ sở hữu: Người 2.
// Chạy: bash scripts/build.sh && ./bin/test_merge
// Thêm thuật toán mới: thêm 1 dòng vào kMergeAlgos hoặc kSortAlgos bên dưới.
#include <algorithm>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "datagen.hpp"
#include "merge.hpp"

static int g_fail = 0, g_pass = 0;

static void check(bool ok, const std::string& what) {
    if (ok) {
        ++g_pass;
    } else {
        ++g_fail;
        std::printf("  [FAIL] %s\n", what.c_str());
    }
}

// Mọi thuật toán merge gọi qua cùng một kiểu hàm (giống chữ ký merge_par_*); bản tuần tự bỏ qua p, st.
using MergeFn = void (*)(const int32_t* A, std::size_t n, const int32_t* B, std::size_t m, int32_t* C, int p,
                         MergeStats* st);
struct MergeAlgo {
    const char* name;
    MergeFn fn;
    bool parallel;  // true: chạy với mọi p trong kThreads và kiểm tra MergeStats; false: chạy 1 lần
};

static const MergeAlgo kMergeAlgos[] = {
    {"seq", [](const int32_t* A, std::size_t n, const int32_t* B, std::size_t m, int32_t* C, int, MergeStats*) { merge_seq(A, n, B, m, C); }, false},
    {"naive", merge_par_naive, true},
};

using SortFn = void (*)(int32_t* a, std::size_t n, int p, std::size_t cutoff);
struct SortAlgo {
    const char* name;
    SortFn fn;
    bool parallel;  // true: chạy với mọi p trong kThreads và mọi cutoff trong kCutoffs
};

// Chưa test merge sort ở bước này (mergesort.cpp còn là bản tạm).
static const std::vector<SortAlgo> kSortAlgos = {
    // {"ms_seq", [](int32_t* a, std::size_t n, int, std::size_t) { mergesort_seq(a, n); }, false},
    // {"ms_par", [](int32_t* a, std::size_t n, int p, std::size_t c) { mergesort_par(a, n, p, c); }, true},
};

static const Dist kDists[] = {Dist::Random, Dist::NearlySorted, Dist::DupHeavy};
static const std::size_t kSizes[] = {0, 1, 7, 1000, 1000000};
static const int kThreads[] = {1, 2, 3, 8, 16, 64};  // 64 > n + m ở các cỡ nhỏ (0, 1, 7)
static const std::size_t kCutoffs[] = {1024, 16384, 262144};

// Giá trị lạ không bao giờ có trong dữ liệu (datagen sinh số >= 0): ô nào thuật toán quên ghi sẽ lộ ra.
static constexpr int32_t kPoison = std::numeric_limits<int32_t>::min();

static void test_merge_all() {
    for (Dist d : kDists)
        for (std::size_t n : kSizes)
            for (std::size_t m : kSizes) {
                std::vector<int32_t> A, B;
                gen_sorted_pair(d, n, m, 42, A, B);
                std::vector<int32_t> ref(n + m);
                std::merge(A.begin(), A.end(), B.begin(), B.end(), ref.begin());
                for (const MergeAlgo& algo : kMergeAlgos)
                    for (int p : kThreads) {
                        if (!algo.parallel && p != 1) continue;
                        std::vector<int32_t> C(n + m, kPoison);
                        MergeStats st;
                        algo.fn(A.data(), n, B.data(), m, C.data(), p, &st);
                        const std::string label = std::string("merge algo=") + algo.name + " dist=" + dist_name(d) +
                                                  " n=" + std::to_string(n) + " m=" + std::to_string(m) +
                                                  " p=" + std::to_string(p);
                        check(C == ref, label);
                        if (!algo.parallel) continue;
                        // MergeStats: đúng p phần tử, tổng số phần tử các luồng = n + m (bench đọc để ghi loadbalance.csv).
                        std::size_t sum = 0;
                        for (std::size_t e : st.elems) sum += e;
                        check(st.elems.size() == static_cast<std::size_t>(p) &&
                                  st.time_ms.size() == static_cast<std::size_t>(p) && sum == n + m,
                              label + " MergeStats (elems.size=" + std::to_string(st.elems.size()) +
                                  " tong elems=" + std::to_string(sum) + ")");
                    }
            }
}

// Quy tắc bằng nhau ưu tiên A ở điểm cắt của v1 (ví dụ (c) trong notes/merge_path_vidu.md).
// So với std::merge không phát hiện được (giá trị như nhau), nên kiểm tra số phần tử mỗi đoạn:
// lower_bound cho {2, 5}; nếu lỡ dùng upper_bound sẽ ra {4, 3}.
static void test_tie_rule() {
    const int32_t A[] = {1, 2, 2, 5}, B[] = {2, 2, 3};
    int32_t C[7];
    MergeStats st;
    merge_par_naive(A, 4, B, 3, C, 2, &st);
    check(st.elems == std::vector<std::size_t>{2, 5}, "naive: diem cat uu tien A khi bang nhau (elems = {2, 5})");
}

// In (không phải test) tỉ lệ max/mean số phần tử mỗi luồng, để so với lý thuyết (p + 1) / 2 của v1.
static void print_load_balance() {
    const std::size_t n = 1000000, m = 1000000;
    const int p = 8;
    std::vector<int32_t> A, B;
    gen_sorted_pair(Dist::NearlySorted, n, m, 42, A, B);
    std::vector<int32_t> C(n + m);
    for (const MergeAlgo& algo : kMergeAlgos) {
        if (!algo.parallel) continue;
        MergeStats st;
        algo.fn(A.data(), n, B.data(), m, C.data(), p, &st);
        const double mean = static_cast<double>(n + m) / p;
        const std::size_t mx = *std::max_element(st.elems.begin(), st.elems.end());
        std::printf("  %-6s nearly_sorted n=m=1e6 p=%d: max/mean = %.3f (ly thuyet v1: (p+1)/2 = %.1f)\n",
                    algo.name, p, mx / mean, (p + 1) / 2.0);
        std::printf("         elems:");
        for (std::size_t e : st.elems) std::printf(" %zu", e);
        std::printf("\n");
    }
}

static void test_sort_all() {
    if (kSortAlgos.empty()) return;
    for (Dist d : kDists)
        for (std::size_t n : kSizes) {
            std::vector<int32_t> orig;
            gen_array(d, n, 42, orig);
            std::vector<int32_t> ref(orig);
            std::stable_sort(ref.begin(), ref.end());
            for (const SortAlgo& algo : kSortAlgos)
                for (int p : kThreads)
                    for (std::size_t cutoff : kCutoffs) {
                        if (!algo.parallel && (p != 1 || cutoff != kCutoffs[0])) continue;
                        std::vector<int32_t> a(orig);
                        algo.fn(a.data(), n, p, cutoff);
                        check(a == ref, std::string("sort algo=") + algo.name + " dist=" + dist_name(d) +
                                            " n=" + std::to_string(n) + " p=" + std::to_string(p) +
                                            " cutoff=" + std::to_string(cutoff));
                    }
        }
}

int main() {
    std::printf("Test merge: so voi std::merge, 3 phan phoi x n, m thuoc {0, 1, 7, 1000, 1e6}\n");
    test_merge_all();
    test_tie_rule();
    std::printf("Test sort: so voi std::stable_sort (%zu thuat toan)\n", kSortAlgos.size());
    test_sort_all();
    std::printf("Can bang tai (chi in ra, khong tinh pass/fail):\n");
    print_load_balance();

    std::printf("\nKet qua: %d pass, %d fail\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
