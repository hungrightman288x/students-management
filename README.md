# Student Management System · PBL2

Ứng dụng C++17, Win32 và 7 file TXT. Bản này giữ cấu trúc 3 lớp và một file App.cpp.

## Chạy nhanh trên Windows 64-bit

1. Giải nén toàn bộ ZIP ra một thư mục riêng. Không ghi đè thư mục Git đang làm việc.
2. Mở RUN.bat hoặc chạy build/student_management.exe. File EXE đã được biên dịch từ source trong ZIP.
3. Mở data/accounts.txt để xem tài khoản mẫu. Mỗi dòng theo dạng username|password|role.
4. Thử trên bản sao nếu muốn xóa hoặc đổi điểm. Ứng dụng lưu thao tác ngay vào data của thư mục đang chạy.

## Sau khi chỉnh sửa code

Đóng cửa sổ Student Management, chạy BUILD_AND_RUN.bat. Cần CMake, MinGW-w64 g++ và Ninja hoặc mingw32-make trong PATH. Script dừng nếu build hay test thất bại để tránh mở nhầm EXE cũ.

Hoặc mở thư mục có CMakeLists.txt trong VS Code và chạy từng dòng PowerShell dưới đây. Chỉ chuyển sang bước tiếp theo khi bước trước thành công. Đổi Ninja thành "MinGW Makefiles" nếu dùng mingw32-make.

~~~powershell
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
.\build\student_management.exe
~~~

Với CMake 3.16–3.19, mở Terminal trong build và gõ "ctest --output-on-failure". Lần đầu cần cấu hình CMake vì ZIP không chứa cache gắn với đường dẫn máy khác. Tránh chạy riêng từng file .cpp bằng Code Runner.

## Thao tác

| Màn hình | Cách dùng |
| --- | --- |
| Students | Nhập đúng ID rồi Enter hoặc Search ID. Chọn khoa, chọn thứ tự chữ đầu họ hoặc Average. Hai lựa chọn kết hợp được. N/A nghĩa là chưa có tín chỉ. |
| Teachers | Tìm theo ID và xếp theo chữ cái đầu của họ. |
| Subjects, Sections | Tìm theo ID. Chọn dòng để sửa. Lớp đã có người học thì giữ nguyên môn. |
| Enrollments | Tìm mã DKxxx hoặc chọn lớp. Chọn dòng để hủy. Hủy sẽ xóa cả điểm của lượt đăng ký đó và giảm sĩ số. |
| Grades (view) | Admin lọc điểm theo lớp. Giảng viên sửa điểm từ My classes, chỉ trong lớp mình dạy. |
| Faculties | Thêm, xem sĩ số từng khoa và sửa tên. Mã khoa bị khóa khi sửa. Không có lệnh xóa khoa. |
| Scholarships | Chọn khoa hoặc All faculties. Xét tối đa 5 người mỗi khoa, từ 14 tín chỉ. |
| Password | Cả ba vai trò chỉ đổi mật khẩu của chính mình. Nhập mật khẩu hiện tại, mật khẩu mới và xác nhận mật khẩu mới. |
| My classes, My grades | Sinh viên xem số tín chỉ mỗi môn và tổng số tín chỉ đã đăng ký. |

Khi thêm sinh viên hoặc giảng viên, admin nhập mật khẩu khởi tạo và xác nhận. Tên đăng nhập trùng mã hồ sơ. Khi sửa, chọn dòng để tự điền dữ liệu. Back thoát chế độ sửa. Refresh đặt lại ô tìm kiếm, sắp xếp, bộ lọc và biểu mẫu. Chọn No trong hộp thoại xóa để giữ dữ liệu.

## Mật khẩu

- Mật khẩu hiện có vẫn dùng để đăng nhập. Chỉ áp dụng quy tắc mới khi đổi mật khẩu hoặc tạo tài khoản.
- Dài 8–64 ký tự, không có khoảng trắng. Cần ít nhất một chữ hoa A–Z, một chữ thường a–z, một số 0–9 và một ký tự đặc biệt trong danh sách bên dưới. Không dùng ký tự ngoài các nhóm này.

    !@#$%^&*()-_=+[]{};:,.?/

- Sau khi lưu, dùng mật khẩu mới cho lần đăng nhập tiếp theo. Admin chỉ nhập mật khẩu cho người khác khi tạo hồ sơ mới.
- Nếu đã chỉnh dữ liệu ở bản trước, đóng ứng dụng rồi sao chép nguyên thư mục data của phiên bản đang dùng vào bản mới. Hãy sao lưu trước khi thay thế.

## Lưu ý khi demo

- Bộ dữ liệu dùng tên không dấu. Counting Sort chỉ xét ký tự đầu tiên sau khoảng trắng, gộp chữ thường và hoa A–Z. Ký tự khác vào nhóm cuối.
- Tín chỉ tính theo lượt đăng ký. Điểm chưa nhập vẫn là 0 theo định dạng cũ và vẫn tham gia tính trung bình. Giới hạn ID hiện tại là 3 chữ số cho SV, GV, MH, LHP và DK, 2 chữ số cho KH.
- Mật khẩu vẫn lưu nguyên văn trong TXT. Chỉ dùng dữ liệu demo. Không sử dụng mật khẩu thật.
- Dùng một phiên ứng dụng trên mỗi thư mục dữ liệu. Nếu gặp file .bak hoặc .tmp còn lại sau sự cố, sao lưu cả thư mục data và đối chiếu các bản trước khi khôi phục. FileBatch hỗ trợ hoàn tác khi ghi lỗi, không bảo đảm phục hồi tự động nếu mất điện.
- Đọc BAO_VE_DU_AN.txt để ôn bản hiện tại. Tài liệu gốc nằm trong docs/lich-su để tham khảo phiên bản trước.
