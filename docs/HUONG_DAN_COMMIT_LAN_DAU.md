# Hướng dẫn commit lần đầu (dành cho Người 2 và Người 3)

**Hạn: thứ Tư 25/11.** Làm theo thứ tự, mất khoảng 20–30 phút. Không cần biết gì về Git trước.

Vì sao phải làm: đề bắt buộc **mỗi người commit bằng tài khoản GitHub của riêng mình**. Thầy sẽ xem lịch sử commit để biết ai đã làm gì.

## Phần A – Commit đầu tiên (bắt buộc trước 25/11)

### Bước 1. Tạo tài khoản GitHub và gửi tên tài khoản cho Tuấn

- Vào https://github.com → **Sign up**, đăng ký bằng email của bạn. Bỏ qua bước này nếu đã có tài khoản.
- Gửi cho Tuấn **tên tài khoản** (username, ví dụ `nguyenvana123`), không phải email.

### Bước 2. Lấy email ẩn của GitHub

- Trên GitHub, bấm ảnh đại diện góc trên bên phải → **Settings** → **Emails**.
- Tick **Keep my email addresses private**.
- Copy địa chỉ có dạng `12345678+tenban@users.noreply.github.com` và lưu lại. Bước 5 sẽ dùng đến.

### Bước 3. Cài Git

- Tải tại https://git-scm.com/download/win, cài đặt và bấm **Next** liên tục, giữ nguyên mọi lựa chọn mặc định.

### Bước 4. Chấp nhận lời mời vào repo

- Tuấn sẽ mời bạn sau khi nhận được tên tài khoản. Bạn sẽ nhận email *"tuan34365 invited you to collaborate"*.
- Bấm **View invitation** → **Accept invitation**.
- Không thấy email thì vào https://github.com/tuan34365/parallel-merge-openmp/invitations.

### Bước 5. Tải repo về máy

- Mở **Git Bash**: bấm Start, gõ `Git Bash`, rồi Enter.
- Gõ **từng dòng** dưới đây, mỗi dòng Enter một lần. Thay phần trong ngoặc kép bằng thông tin của bạn.

```bash
cd /d
git clone https://github.com/tuan34365/parallel-merge-openmp.git
cd parallel-merge-openmp
git config --global user.name "Họ Tên Của Bạn"
git config --global user.email "email-an-o-buoc-2@users.noreply.github.com"
```

- Lần đầu clone sẽ hiện cửa sổ đăng nhập GitHub. Chọn **Sign in with your browser** → **Authorize**.
- Repo được tải về `D:\parallel-merge-openmp`. **Đừng** đặt repo trong thư mục có dấu tiếng Việt.

### Bước 6. Điền tên của bạn

```bash
notepad CONTRIBUTIONS.md
```

- Notepad sẽ mở ra. Ở dòng `| 2 |` (nếu bạn là Người 2) hoặc `| 3 |` (Người 3), điền họ tên, MSSV, tên tài khoản GitHub vào các ô đang trống.
- Ví dụ: `| 2 | Nguyễn Văn A | 2023xxxx | nguyenvana123 | Thuật toán merge ...`
- Bấm **Ctrl+S** để lưu, rồi đóng Notepad.

### Bước 7. Commit và đẩy lên GitHub

Thay `X` bằng số của bạn (2 hoặc 3):

```bash
git add CONTRIBUTIONS.md
git commit -m "docs: them thong tin Nguoi X"
git pull --rebase
git push
```

### Bước 8. Kiểm tra

- Mở https://github.com/tuan34365/parallel-merge-openmp/commits/main
- Thấy commit *"docs: them thong tin Nguoi X"* kèm **tên tài khoản của bạn** là xong. Chụp màn hình gửi vào nhóm.

### Lỗi thường gặp

| Thông báo | Nguyên nhân | Cách sửa |
|---|---|---|
| `Repository not found` | Chưa chấp nhận lời mời | Làm lại bước 4 |
| `Permission denied` hoặc `403` | Đăng nhập nhầm tài khoản GitHub | Báo Tuấn |
| `Please tell me who you are` | Chưa chạy 2 lệnh `git config` | Chạy lại 2 lệnh đó ở bước 5 |
| `CONFLICT` sau `git pull --rebase` | Hai người sửa cùng một dòng | Chụp màn hình gửi Tuấn, **đừng tự xóa thư mục** |

## Phần B – Cài compiler (cũng trước 25/11)

Làm theo **mục 7.5a** trong file phân công (cài MSYS2 + g++, thêm vào PATH). Sau đó trong Git Bash, tại thư mục repo:

```bash
bash scripts/build.sh && ./bin/test_dot
```

- Thấy `Ket qua: 336 pass, 0 fail` là đúng.
- Nếu Windows báo *"An Application Control policy has blocked this file"* thì máy đang bật Smart App Control. **Báo Tuấn**, đừng tự tắt (tắt rồi không bật lại được).

## Sau 25/11

- **N2:** bắt đầu viết `src/merge/` theo đúng các hàm trong `include/merge.hpp`.
- **N3:** bắt đầu viết `src/datagen/` theo `include/datagen.hpp`.
- Mỗi lần dùng AI, ghi vào `AI_USAGE.md` (có mẫu sẵn trong file).
