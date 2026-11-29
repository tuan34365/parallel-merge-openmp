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

// Mọi thuật toán merge gọi qua cùng một kiểu hàm; bản tuần tự bỏ qua p.
using MergeFn = void (*)(const int32_t* A, std::size_t n, const int32_t* B, std::size_t m, int32_t* C, int p);
struct MergeAlgo {
    const char* name;
    MergeFn fn;
    bool parallel;  // true: chạy với mọi p trong kThreads; false: chạy 1 lần
};

static const MergeAlgo kMergeAlgos[] = {
    {"seq", [](const int32_t* A, std::size_t n, const int32_t* B, std::size_t m, int32_t* C, int) { merge_seq(A, n, B, m, C); }, false},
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
                        algo.fn(A.data(), n, B.data(), m, C.data(), p);
                        check(C == ref, std::string("merge algo=") + algo.name + " dist=" + dist_name(d) +
                                            " n=" + std::to_string(n) + " m=" + std::to_string(m) +
                                            " p=" + std::to_string(p));
                    }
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
    std::printf("Test sort: so voi std::stable_sort (%zu thuat toan)\n", kSortAlgos.size());
    test_sort_all();

    std::printf("\nKet qua: %d pass, %d fail\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
