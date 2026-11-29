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

// TAM THOI (N2): se thay bang code that
void mergesort_par(int32_t* a, std::size_t n, int, std::size_t) { std::stable_sort(a, a + n); }
