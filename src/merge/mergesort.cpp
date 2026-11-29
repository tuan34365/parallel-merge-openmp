// mergesort.cpp - Merge sort tuần tự và song song (OpenMP task). Chủ sở hữu: Người 2.
//
// Bộ nhớ phụ: ĐÚNG 1 buffer tmp n phần tử (4n byte với int32_t), cấp phát một lần ở hàm ngoài cùng
// rồi truyền con trỏ xuống mọi lần đệ quy. Không cấp phát thêm trong đệ quy. Cộng thêm ngăn xếp đệ quy
// O(log n) khung (độ sâu ≈ log2(n / 32)).
//
// Đổi vai a <-> tmp để khỏi chép ngược sau mỗi lần trộn: có hai hàm đệ quy gọi lẫn nhau
//   sort_in_place(a, tmp, n): kết quả nằm trong a, tmp là nháp.
//       = sắp hai nửa VÀO tmp (sort_to), rồi trộn hai nửa của tmp về a.
//   sort_to(a, out, n):       kết quả nằm trong out, a là nháp.
//       = sắp hai nửa TẠI CHỖ trong a (sort_in_place, dùng out làm nháp), rồi trộn hai nửa của a sang out.
// Mỗi mức đệ quy chỉ đọc n + ghi n phần tử một lần (một lần trộn), không có lần chép thứ hai.
//
// Ổn định: insertion sort ở lá dùng ">" (không đổi chỗ hai phần tử bằng nhau), và khi trộn luôn truyền
// nửa TRÁI vào vị trí A của merge_seq, nên bằng nhau thì lấy nửa trái trước (giống std::stable_sort).
#include <algorithm>
#include <memory>

#include "co_rank.hpp"
#include "merge.hpp"

namespace {

// Đoạn <= 32 phần tử dùng insertion sort thay vì đệ quy tiếp: insertion sort ổn định (std::sort thì không),
// và với đoạn nhỏ nó nhanh hơn đệ quy vì ít lời gọi hàm, dữ liệu nằm gọn trong cache L1.
// shortcut: 32 là ngưỡng thường dùng, chưa đo trên máy nhóm; muốn tối ưu thì đo lại vài giá trị 16..64.
constexpr std::size_t kInsertionMax = 32;

void insertion_sort(int32_t* a, std::size_t n) {
    for (std::size_t i = 1; i < n; ++i) {
        const int32_t x = a[i];
        std::size_t j = i;
        while (j > 0 && a[j - 1] > x) {  // ">" chứ không ">=": phần tử bằng nhau giữ nguyên thứ tự
            a[j] = a[j - 1];
            --j;
        }
        a[j] = x;
    }
}

void sort_to(int32_t* a, int32_t* out, std::size_t n);

void sort_in_place(int32_t* a, int32_t* tmp, std::size_t n) {
    if (n <= kInsertionMax) {
        insertion_sort(a, n);
        return;
    }
    const std::size_t h = n / 2;
    sort_to(a, tmp, h);                    // nửa trái đã sắp, nằm trong tmp[0, h)
    sort_to(a + h, tmp + h, n - h);        // nửa phải đã sắp, nằm trong tmp[h, n)
    merge_seq(tmp, h, tmp + h, n - h, a);  // trộn về a
}

void sort_to(int32_t* a, int32_t* out, std::size_t n) {
    if (n <= kInsertionMax) {
        std::copy(a, a + n, out);
        insertion_sort(out, n);
        return;
    }
    const std::size_t h = n / 2;
    sort_in_place(a, out, h);              // nửa trái đã sắp, nằm trong a[0, h)
    sort_in_place(a + h, out + h, n - h);  // nửa phải đã sắp, nằm trong a[h, n)
    merge_seq(a, h, a + h, n - h, out);    // trộn sang out
}

}  // namespace

void mergesort_seq(int32_t* a, std::size_t n) {
    if (n < 2) return;
    // new int32_t[n] không khởi tạo giá trị (khác std::vector), đỡ n lần ghi số 0 vô ích.
    std::unique_ptr<int32_t[]> tmp(new int32_t[n]);
    sort_in_place(a, tmp.get(), n);
}

// ------------------------------------------------------------------ bản song song
//
// Một vùng #pragma omp parallel num_threads(p) + single ở ngoài cùng; bên trong chỉ dùng task.
// KHÔNG gọi merge_par_path ở bước trộn: hàm đó có #pragma omp parallel riêng, gọi từ trong task là
// parallel lồng nhau, libgomp mặc định chỉ cho vùng bên trong 1 luồng (trộn ở gốc thành tuần tự);
// nếu bật lồng nhau thì lại tạo p x p luồng. Thay vào đó merge_tasks chia bước trộn thành nhiều task
// theo ý tưởng Merge Path (co_rank), chạy trên chính p luồng đã có.
//
// cutoff: đoạn <= cutoff phần tử thì sắp tuần tự (sort_in_place / sort_to trên đúng vùng buffer của nó),
// không tạo task nữa. cutoff nhỏ: nhiều task, chi phí tạo/điều phối task lớn; cutoff lớn: ít task, khó
// chia đều cho p luồng. Lượt S3 đo cutoff ∈ {1024, 16384, 262144} để chọn (RQ4).
//
// parts = số task dùng để trộn ở một nút: gốc là p, mỗi mức xuống chia đôi (vì có 2 nút trộn song song),
// không chia đoạn trộn thành mẩu ngắn hơn cutoff. parts = 1 thì trộn tuần tự bằng merge_seq. Vì vậy chỉ
// khoảng log2(p) mức trên cùng trộn song song.
//
// Không race: task nửa trái chỉ ghi a[0, h) và tmp[0, h), task nửa phải chỉ ghi [h, n); taskwait xong mới
// trộn. Mỗi task trộn chỉ ghi đoạn out[k0, k1) của riêng nó, chỉ đọc hai nửa đã sắp xong.

namespace {

// Trộn L[0, nl) và R[0, nr) vào out bằng `parts` task, mỗi task một đoạn đều nhau của out.
void merge_tasks(const int32_t* L, std::size_t nl, const int32_t* R, std::size_t nr, int32_t* out,
                 std::size_t parts) {
    if (parts <= 1) {
        merge_seq(L, nl, R, nr, out);
        return;
    }
    const std::size_t N = nl + nr, q = N / parts, r = N % parts;
    for (std::size_t t = 0; t < parts; ++t) {
#pragma omp task  // L, R, out, nl, nr, q, r, t: firstprivate (bản sao riêng của task)
        {
            const std::size_t k0 = t * q + std::min(t, r), k1 = (t + 1) * q + std::min(t + 1, r);
            const std::size_t i0 = co_rank(k0, L, nl, R, nr), i1 = co_rank(k1, L, nl, R, nr);
            merge_seq(L + i0, i1 - i0, R + (k0 - i0), (k1 - i1) - (k0 - i0), out + k0);
        }
    }
#pragma omp taskwait
}

std::size_t merge_parts(std::size_t n, std::size_t cutoff, std::size_t parts) {
    return std::max<std::size_t>(1, std::min(parts, n / cutoff));
}

void psort_to(int32_t* a, int32_t* out, std::size_t n, std::size_t cutoff, std::size_t parts);

// Giống sort_in_place nhưng hai nửa chạy song song (task) và bước trộn chia task.
void psort_in_place(int32_t* a, int32_t* tmp, std::size_t n, std::size_t cutoff, std::size_t parts) {
    if (n <= cutoff) {
        sort_in_place(a, tmp, n);
        return;
    }
    const std::size_t h = n / 2, sub = std::max<std::size_t>(1, parts / 2);
#pragma omp task
    psort_to(a, tmp, h, cutoff, sub);          // nửa trái -> tmp[0, h), do một luồng khác nhận
    psort_to(a + h, tmp + h, n - h, cutoff, sub);  // nửa phải -> tmp[h, n), luồng hiện tại tự làm
#pragma omp taskwait
    merge_tasks(tmp, h, tmp + h, n - h, a, merge_parts(n, cutoff, parts));
}

void psort_to(int32_t* a, int32_t* out, std::size_t n, std::size_t cutoff, std::size_t parts) {
    if (n <= cutoff) {
        sort_to(a, out, n);
        return;
    }
    const std::size_t h = n / 2, sub = std::max<std::size_t>(1, parts / 2);
#pragma omp task
    psort_in_place(a, out, h, cutoff, sub);
    psort_in_place(a + h, out + h, n - h, cutoff, sub);
#pragma omp taskwait
    merge_tasks(a, h, a + h, n - h, out, merge_parts(n, cutoff, parts));
}

}  // namespace

void mergesort_par(int32_t* a, std::size_t n, int p, std::size_t cutoff) {
    if (n < 2) return;
    if (p < 1) p = 1;
    cutoff = std::max(cutoff, kInsertionMax);  // tách task nhỏ hơn đoạn insertion sort là vô ích (và tránh chia cho 0)
    std::unique_ptr<int32_t[]> tmp(new int32_t[n]);  // buffer phụ duy nhất, dùng chung cho mọi task
    int32_t* const t = tmp.get();
#pragma omp parallel num_threads(p)
#pragma omp single
    psort_in_place(a, t, n, cutoff, static_cast<std::size_t>(p));
    // Hết single có rào chắn ngầm: mọi task đã xong trước khi tmp bị giải phóng.
}
