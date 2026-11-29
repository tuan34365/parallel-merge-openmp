// test_merge.cpp - Kiểm thử tính đúng cho bài merge và merge sort. Chủ sở hữu: Người 2.
// Chạy: bash scripts/build.sh && ./bin/test_merge
// Thêm thuật toán mới: thêm 1 dòng vào kMergeAlgos hoặc kSortAlgos bên dưới.
#include <algorithm>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "../src/merge/co_rank.hpp"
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
    {"path", merge_par_path, true},
};

using SortFn = void (*)(int32_t* a, std::size_t n, int p, std::size_t cutoff);
struct SortAlgo {
    const char* name;
    SortFn fn;
    bool parallel;  // true: chạy với mọi p trong kSortThreads và mọi cutoff trong kCutoffs
};

static const std::vector<SortAlgo> kSortAlgos = {
    {"ms_seq", [](int32_t* a, std::size_t n, int, std::size_t) { mergesort_seq(a, n); }, false},
    {"ms_par", [](int32_t* a, std::size_t n, int p, std::size_t c) { mergesort_par(a, n, p, c); }, true},
};

static const Dist kDists[] = {Dist::Random, Dist::NearlySorted, Dist::DupHeavy};
static const std::size_t kSizes[] = {0, 1, 7, 1000, 1000000};
static const int kThreads[] = {1, 2, 3, 8, 16, 64};  // 64 > n + m ở các cỡ nhỏ (0, 1, 7)
static const int kSortThreads[] = {1, 2, 3, 8, 16};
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

// co_rank so với số tính tay trong notes/merge_path_vidu.md, mục (b) và (c).
static void test_co_rank() {
    // Ví dụ n = 5, m = 4: đường trộn đi qua (i, j) = (0,0) (1,0) (1,1) (2,1) (2,2) (3,2) (3,3) (4,3) (4,4) (5,4).
    const int32_t A[] = {1, 3, 5, 7, 9}, B[] = {2, 4, 6, 8};
    const std::size_t expect_i[] = {0, 1, 1, 2, 2, 3, 3, 4, 4, 5};  // i tại k = 0..9
    for (std::size_t k = 0; k <= 9; ++k)
        check(co_rank(k, A, 5, B, 4) == expect_i[k], "co_rank vi du n=5 m=4 k=" + std::to_string(k));
    check(co_rank(3, A, 5, B, 4) == 2 && co_rank(6, A, 5, B, 4) == 3, "co_rank duong cheo k=3 -> (2,1), k=6 -> (3,3)");

    // Bằng nhau ưu tiên A: A = [1,2,2,5], B = [2,2,3], k = 3 -> 3 phần tử đầu là 1, 2a, 2a -> i = 3.
    const int32_t A2[] = {1, 2, 2, 5}, B2[] = {2, 2, 3};
    check(co_rank(3, A2, 4, B2, 3) == 3, "co_rank uu tien A khi bang nhau (k=3 -> i=3)");

    // Trường hợp biên: k = 0, k = n + m, n = 0, m = 0 (A, B có thể là nullptr khi rỗng).
    check(co_rank(0, A, 5, B, 4) == 0, "co_rank k=0 -> 0");
    check(co_rank(9, A, 5, B, 4) == 5, "co_rank k=n+m -> n");
    check(co_rank(3, nullptr, 0, B, 4) == 0, "co_rank n=0 -> 0");
    check(co_rank(3, A, 5, nullptr, 0) == 3, "co_rank m=0 -> k");
}

// v2: số phần tử các luồng chênh nhau tối đa 1, kể cả với nearly_sorted (v1 lệch 4,5 lần ở đây).
static void test_path_balance() {
    const std::size_t n = 1000000, m = 1000000;
    const int p = 8;
    std::vector<int32_t> A, B;
    gen_sorted_pair(Dist::NearlySorted, n, m, 42, A, B);
    std::vector<int32_t> C(n + m);
    MergeStats st;
    merge_par_path(A.data(), n, B.data(), m, C.data(), p, &st);
    const auto mm = std::minmax_element(st.elems.begin(), st.elems.end());
    check(*mm.second - *mm.first <= 1, "path nearly_sorted n=m=1e6 p=8: elems chenh nhau toi da 1");
}

// Thay cho ThreadSanitizer (MinGW không có): chạy lặp 100 lần, lần nào cũng phải đúng.
// Nếu có race, kết quả sẽ sai ở một vài lần chạy.
static void test_repeat() {
    const std::size_t n = 1000000, m = 1000000;
    const int p = 16, kRepeat = 100;
    std::vector<int32_t> A, B;
    gen_sorted_pair(Dist::Random, n, m, 42, A, B);
    std::vector<int32_t> ref(n + m), C(n + m);
    std::merge(A.begin(), A.end(), B.begin(), B.end(), ref.begin());
    for (const MergeAlgo& algo : kMergeAlgos) {
        if (!algo.parallel) continue;
        int bad = 0;
        for (int rep = 0; rep < kRepeat; ++rep) {
            std::fill(C.begin(), C.end(), kPoison);
            MergeStats st;
            algo.fn(A.data(), n, B.data(), m, C.data(), p, &st);
            if (C != ref) ++bad;
        }
        check(bad == 0, std::string("lap 100 lan algo=") + algo.name + " random n=m=1e6 p=16: " +
                            std::to_string(bad) + " lan sai");
    }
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
                for (int p : kSortThreads)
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

// Như test_repeat nhưng cho merge sort song song: 100 lần, p = 16, random n = 1e6, cutoff mặc định.
static void test_sort_repeat() {
    const std::size_t n = 1000000;
    const int p = 16, kRepeat = 100;
    std::vector<int32_t> orig;
    gen_array(Dist::Random, n, 42, orig);
    std::vector<int32_t> ref(orig);
    std::stable_sort(ref.begin(), ref.end());
    int bad = 0;
    for (int rep = 0; rep < kRepeat; ++rep) {
        std::vector<int32_t> a(orig);
        mergesort_par(a.data(), n, p);
        if (a != ref) ++bad;
    }
    check(bad == 0, "lap 100 lan ms_par random n=1e6 p=16: " + std::to_string(bad) + " lan sai");
}

int main() {
    std::printf("Test merge: so voi std::merge, 3 phan phoi x n, m thuoc {0, 1, 7, 1000, 1e6}\n");
    test_merge_all();
    test_tie_rule();
    test_co_rank();
    test_path_balance();
    std::printf("Chay lap 100 lan, p = 16, random n = m = 1e6\n");
    test_repeat();
    std::printf("Test sort: so voi std::stable_sort (%zu thuat toan)\n", kSortAlgos.size());
    test_sort_all();
    std::printf("Chay lap 100 lan ms_par, p = 16, random n = 1e6\n");
    test_sort_repeat();
    std::printf("Can bang tai (chi in ra, khong tinh pass/fail):\n");
    print_load_balance();

    std::printf("\nKet qua: %d pass, %d fail\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
