# Student Management — Phần mềm quản lý sinh viên

Dự án xây dựng phần mềm quản lý sinh viên bằng **C++**, áp dụng lập trình hướng đối tượng (OOP), class template và lưu trữ dữ liệu bằng file văn bản (`.txt`).

Một sinh viên có thể tham gia nhiều lớp học phần. Mỗi lớp học phần do một giáo viên phụ trách; giáo viên được nhập và cập nhật điểm cho lớp mình được phân công.

> **Trạng thái:** Đã có giao diện Windows (Win32) với đăng nhập theo vai trò, quản lý sinh viên (gắn với khoa), giáo viên, môn học, lớp học phần, đăng ký học và điểm. Một số chức năng trong mục 2 vẫn đang hoàn thiện.

## 1. Mục tiêu

- Quản lý thông tin sinh viên, giáo viên, môn học và lớp học phần.
- Quản lý đăng ký học và điểm của sinh viên theo từng lớp học phần.
- Đăng nhập và phân quyền sử dụng theo tài khoản.
- Thực hành thiết kế class, tái sử dụng code và tổ chức dự án C++ nhiều file.
- Thực hành làm việc nhóm với Git, GitHub và Pull Request.

## 2. Chức năng dự kiến

| Nhóm chức năng | Nội dung |
| --- | --- |
| Tài khoản | Đăng nhập, xác định vai trò và điều hướng đến menu phù hợp |
| Sinh viên | Thêm, sửa, xóa, tìm kiếm và hiển thị thông tin |
| Giáo viên | Quản lý thông tin giáo viên và liên kết với lớp phụ trách |
| Môn học | Quản lý mã môn, tên môn và số tín chỉ |
| Lớp học phần | Quản lý lớp, môn học, giáo viên, học kỳ và số lượng sinh viên tối đa |
| Đăng ký học | Liên kết sinh viên với lớp học phần, kiểm tra điều kiện đăng ký |
| Điểm | Nhập, cập nhật và tính điểm tổng kết theo quy tắc nhóm thống nhất |
| Lưu trữ | Đọc dữ liệu từ file TXT và ghi lại khi có thay đổi |

Các quy tắc nghiệp vụ cần bảo đảm khi triển khai:

- Mã định danh không được trùng trong cùng loại đối tượng.
- Không đăng ký trùng một sinh viên vào cùng một lớp học phần.
- Chỉ đăng ký khi sinh viên và lớp học phần tồn tại, lớp còn chỗ.
- Chỉ giáo viên phụ trách lớp được nhập hoặc sửa điểm của lớp đó.
- Sinh viên chỉ được xem thông tin và kết quả học tập thuộc quyền của mình.
- Khi xóa đối tượng có liên kết, phải xử lý hoặc từ chối thao tác theo quy tắc đã thống nhất để tránh dữ liệu không hợp lệ.

## 3. Công nghệ và công cụ

| Thành phần | Lựa chọn dự kiến |
| --- | --- |
| Ngôn ngữ | C++17 |
| Giao diện | Cửa sổ Windows viết bằng Win32 API (chỉ chạy trên Windows) |
| Trình biên dịch | GCC/G++ (MinGW/MSYS2) hoặc MSVC hỗ trợ C++17 |
| Công cụ build | CMake từ phiên bản 3.16 |
| Lưu trữ | File `.txt` trong thư mục `data/` |
| Quản lý mã nguồn | Git và GitHub |

## 4. Cấu trúc thư mục

```text
students-management/
├── data/                            # Dữ liệu lưu trong file TXT
│   ├── accounts.txt
│   ├── faculty.txt
│   ├── students.txt
│   ├── teachers.txt
│   ├── subjects.txt
│   ├── course_sections.txt
│   └── enrollments.txt
├── include/                         # Khai báo class và hàm
│   ├── models/
│   │   ├── Account.h
│   │   ├── Faculty.h
│   │   ├── Student.h
│   │   ├── Teacher.h
│   │   ├── Subject.h
│   │   ├── CourseSection.h
│   │   ├── Enrollment.h
│   │   ├── Grade.h
│   │   └── Date.h
│   ├── managers/
│   │   ├── Manager.h
│   │   ├── AccountManager.h
│   │   ├── FacultyManager.h
│   │   ├── StudentManager.h
│   │   ├── TeacherManager.h
│   │   ├── SubjectManager.h
│   │   ├── CourseSectionManager.h
│   │   └── EnrollmentManager.h
│   └── ui/
│       └── App.h
├── src/                             # Định nghĩa các hàm
│   ├── models/
│   │   ├── Account.cpp
│   │   ├── Faculty.cpp
│   │   ├── Student.cpp
│   │   ├── Teacher.cpp
│   │   ├── Subject.cpp
│   │   ├── CourseSection.cpp
│   │   ├── Enrollment.cpp
│   │   ├── Grade.cpp
│   │   └── Date.cpp
│   ├── managers/
│   │   ├── Manager.cpp
│   │   ├── AccountManager.cpp
│   │   ├── FacultyManager.cpp
│   │   ├── StudentManager.cpp
│   │   ├── TeacherManager.cpp
│   │   ├── SubjectManager.cpp
│   │   ├── CourseSectionManager.cpp
│   │   └── EnrollmentManager.cpp
│   ├── ui/
│   │   └── App.cpp                  # Giao diện Win32
│   └── main.cpp                     # Điểm bắt đầu chương trình (WinMain)
├── test.cpp                         # Test cho StudentManager
├── build/                           # CMake tạo khi build; không đưa lên Git
├── CMakeLists.txt                    # Cấu hình biên dịch
├── .gitignore
└── README.md
```

`Manager<T>` là class template. Phần định nghĩa nằm trong `Manager.cpp`, cuối file khởi tạo tường minh (`template class Manager<...>;`) cho từng model. Khi thêm model mới dùng `Manager<T>`, cần thêm một dòng khởi tạo tương ứng. `Manager<T>` sở hữu các con trỏ nó quản lý nên không cho phép sao chép.

## 5. Các class chính

| Class | Vai trò |
| --- | --- |
| `Account` | Thông tin tài khoản và vai trò người dùng |
| `Faculty` | Thông tin khoa (mã dạng `KHxx`) |
| `Student` | Thông tin sinh viên, thuộc một khoa |
| `Teacher` | Thông tin giáo viên |
| `Subject` | Thông tin môn học |
| `CourseSection` | Một lớp học phần cụ thể thuộc môn học, có giáo viên phụ trách |
| `Enrollment` | Một lần đăng ký của sinh viên vào lớp học phần, gắn với điểm học tập |
| `Grade` | Các thành phần điểm và cách tính điểm tổng kết |
| `Date` | Biểu diễn và kiểm tra ngày tháng |
| `Manager<T>` | Các thao tác quản lý dùng chung cho danh sách đối tượng |
| Các class `...Manager` | Xử lý nghiệp vụ và đọc/ghi dữ liệu tương ứng |
| `App` (`src/ui/App.cpp`) | Giao diện Win32: hiển thị màn hình, nhận dữ liệu nhập và gọi chức năng phù hợp |

Ví dụ: môn **Lập trình C++** là một `Subject`; **Lập trình C++ nhóm 01** và **nhóm 02** là hai `CourseSection`. Một sinh viên đăng ký nhóm 01 sẽ có một `Enrollment` tương ứng.

## 6. Quy ước dữ liệu

- Dữ liệu TXT đặt trong `data/`; tên file phải thống nhất giữa các thành viên.
- Nhóm thống nhất thứ tự trường, ký tự phân cách và cách biểu diễn ngày tháng trước khi viết phần đọc/ghi.
- Lưu liên kết bằng mã định danh, ví dụ mã sinh viên và mã lớp học phần trong một đăng ký học.
- Điểm có thể lưu cùng đăng ký học trong `enrollments.txt`; định dạng cụ thể sẽ được chốt khi triển khai.
- Định dạng khoa và sinh viên (các trường phân cách bằng `|`):

  ```text
  faculty.txt:  FacultyID|FacultyName                          ví dụ: KH01|Cong nghe thong tin
  students.txt: StudentID|FullName|Day|Month|Year|Email|FacultyID
                ví dụ: SV001|Nguyen Van An|20|1|2005|an@example.com|KH01
  ```

  Từ khi có chức năng Khoa, mỗi dòng `students.txt` **bắt buộc** có cột mã khoa ở cuối, và mã đó phải có trong `faculty.txt`. Dữ liệu theo định dạng cũ (6 cột) sẽ bị từ chối khi chương trình khởi động.
- Không đưa tài khoản, mật khẩu thật hoặc thông tin cá nhân thật lên repository công khai. Dữ liệu chia sẻ trong dự án phải là dữ liệu mẫu.

## 7. Phân công cho hai thành viên và tên branch

Nhóm sử dụng một repository chung với **ba branch chính: `main` và hai branch làm việc**. Chưa có tên hai thành viên nên tạm dùng Thành viên 1 và Thành viên 2; nhóm tự gán người cho từng vai trò.

| Branch | Người phụ trách | Phạm vi |
| --- | --- | --- |
| `main` | Cả nhóm review | Bộ khung và code đã được ghép, kiểm tra |
| `feat/academic-management` | Thành viên 1 | Sinh viên, giáo viên, môn học, lớp học phần và các thành phần nền tảng |
| `feat/account-enrollment-ui` | Thành viên 2 | Tài khoản, đăng nhập, phân quyền, đăng ký học, điểm và tích hợp menu |

### 7.1. Thành viên 1 — `feat/academic-management`

**Chức năng:**

- Quản lý sinh viên, giáo viên, môn học và lớp học phần: thêm, sửa, xóa, tìm kiếm và hiển thị.
- Gán giáo viên phụ trách cho lớp học phần; quản lý sức chứa của lớp.
- Viết các hàm đọc/ghi dữ liệu cho phần mình phụ trách.
- Triển khai `Manager<T>` và `Date` theo thiết kế hai người đã thống nhất.
- Cung cấp hàm kiểm tra sinh viên, lớp học phần và giáo viên phụ trách để Thành viên 2 sử dụng.

**File phụ trách:**

| Nhóm file | Danh sách |
| --- | --- |
| `include/models/` và `src/models/` | `Student.h/.cpp`, `Teacher.h/.cpp`, `Subject.h/.cpp`, `CourseSection.h/.cpp`, `Date.h/.cpp` |
| `include/managers/` và `src/managers/` | `StudentManager.h/.cpp`, `TeacherManager.h/.cpp`, `SubjectManager.h/.cpp`, `CourseSectionManager.h/.cpp` |
| Thành phần template | `include/managers/Manager.h` — đặt cả khai báo và định nghĩa ở đây |
| Dữ liệu mẫu | `data/students.txt`, `data/teachers.txt`, `data/subjects.txt`, `data/course_sections.txt` |

Ký hiệu `Student.h/.cpp` nghĩa là hai file: `include/models/Student.h` và `src/models/Student.cpp`; các cặp còn lại áp dụng tương tự.

### 7.2. Thành viên 2 — `feat/account-enrollment-ui`

**Chức năng:**

- Quản lý tài khoản, đăng nhập, đăng xuất và điều hướng theo vai trò.
- Đăng ký học, kiểm tra trùng đăng ký và kiểm tra sức chứa lớp bằng dữ liệu Thành viên 1 cung cấp.
- Nhập, cập nhật và tính điểm; kiểm tra giáo viên phụ trách trước khi cho sửa điểm.
- Cho sinh viên xem các lớp đã đăng ký và kết quả học tập của mình.
- Đọc/ghi tài khoản, đăng ký học và điểm.
- Viết menu, ghép các chức năng và duy trì cấu hình build chung.

**File phụ trách:**

| Nhóm file | Danh sách |
| --- | --- |
| `include/models/` và `src/models/` | `Account.h/.cpp`, `Enrollment.h/.cpp`, `Grade.h/.cpp` |
| `include/managers/` và `src/managers/` | `AccountManager.h/.cpp`, `EnrollmentManager.h/.cpp` |
| Giao diện | `include/ui/Menu.h`, `src/ui/Menu.cpp` |
| Tích hợp | `src/main.cpp`, `CMakeLists.txt` |
| Dữ liệu mẫu | `data/accounts.txt`, `data/enrollments.txt` — điểm lưu cùng đăng ký học theo định dạng đã chốt |

### 7.3. Thứ tự phối hợp

1. **Cùng chốt thiết kế:** tên hàm trong `.h`, tham số, kiểu trả về, định dạng TXT, quy tắc phân quyền và công thức tính điểm.
2. **Chuẩn bị nền tảng:** Thành viên 1 ưu tiên `Manager.h`, `Date` và các header cần dùng chung; Thành viên 2 chuẩn bị `main.cpp` tối thiểu và CMake. Đưa từng phần lên PR để ghép sớm.
3. **Phát triển song song:** mỗi người viết cả `.h`, `.cpp` và đọc/ghi dữ liệu thuộc phần mình. Thành viên 2 có thể viết phần tài khoản trong khi chờ các chức năng học vụ.
4. **Tích hợp:** Thành viên 1 gửi tên hàm và cách gọi chức năng cho Thành viên 2 để nối vào `Menu`. Hạn chế cả hai cùng sửa `Menu.cpp` và `CMakeLists.txt`.
5. **Kiểm tra chung:** đăng nhập → đăng ký lớp → giáo viên nhập điểm → sinh viên xem điểm → đóng và mở lại chương trình để kiểm tra dữ liệu.

Khi Thành viên 1 thêm file `.cpp`, ghi rõ danh sách trong PR để Thành viên 2 cập nhật CMake trước khi kiểm tra tích hợp. Nếu cần tự sửa file do người khác phụ trách, trao đổi trước để tránh sửa chồng nhau.

## 8. Thiết lập và chạy dự án

### 8.1. Lấy mã nguồn

Mở terminal tại thư mục muốn chứa dự án:

```bash
git clone https://github.com/hungrightman288x/students-management.git
cd students-management
```

### 8.2. Kiểm tra công cụ

Cần cài Git, CMake và một trình biên dịch C++17. Trong terminal đã cấu hình môi trường biên dịch, kiểm tra:

```bash
git --version
cmake --version
```

Nếu dùng GCC/G++, kiểm tra thêm `g++ --version`; nếu dùng Clang, dùng `clang++ --version`. Với MSVC trên Windows, dùng terminal môi trường phát triển đi kèm Visual Studio/Build Tools và kiểm tra bằng `cl`.

### 8.3. Build và chạy

`CMakeLists.txt` tạo hai chương trình:

- `student_management`: ứng dụng giao diện Windows.
- `student_manager_tests`: test console cho `StudentManager`.

Tại thư mục gốc dự án, chạy:

```bash
cmake -S . -B build
cmake --build build --config Debug
```

Vị trí file chạy tùy công cụ build mà CMake chọn:

| Môi trường | Lệnh chạy từ thư mục gốc |
| --- | --- |
| Windows PowerShell, Visual Studio generator, cấu hình Debug | `.\build\Debug\student_management.exe` |
| Windows PowerShell, Ninja/MinGW generator dạng một cấu hình | `.\build\student_management.exe` |

Chạy test tương tự, thay `student_management` bằng `student_manager_tests`.

Nếu chưa cài CMake, có thể build trực tiếp bằng g++ (MSYS2/MinGW) từ thư mục gốc:

```bash
g++ -std=c++17 -DUNICODE -D_UNICODE -Iinclude src/main.cpp src/ui/App.cpp src/models/*.cpp src/managers/*.cpp -o student_management.exe -mwindows -static -lcomctl32 -lgdi32 -luser32
g++ -std=c++17 -Iinclude test.cpp src/models/*.cpp src/managers/*.cpp -o test.exe -static
```

Giao diện dùng Unicode, nên bắt buộc phải có `-DUNICODE -D_UNICODE`; CMake đã tự thêm hai cờ này.

Giữ terminal ở thư mục gốc khi chạy để đường dẫn tương đối `data/` trỏ đúng thư mục dữ liệu. Khi thêm file `.cpp`, cần thêm file đó vào `student_core` (model/manager) hoặc `student_management` (giao diện) trong `CMakeLists.txt` rồi build lại.

## 9. Quy trình làm việc nhóm với GitHub

### 9.1. Quy ước branch

- `main`: chỉ nhận bộ khung ban đầu và code đã được review, tích hợp.
- Thành viên 1 làm trên `feat/academic-management`.
- Thành viên 2 làm trên `feat/account-enrollment-ui`.
- Cả hai dùng chung repository; mỗi người clone về máy riêng.
- Với cách chia cố định này, giữ lại hai branch sau khi merge PR để tiếp tục phần việc sau. Không xóa branch hoặc tạo lại bằng `git switch -c` mỗi ngày.
- Tên branch là quy ước làm việc, không tự hạn chế quyền sửa file của từng người.

### 9.2. Tạo branch — mỗi người chỉ làm một lần

**Thành viên 1**, chạy tại thư mục gốc dự án:

```bash
git switch main
git pull --ff-only origin main
git switch -c feat/academic-management
git push -u origin feat/academic-management
```

**Thành viên 2**, chạy tại thư mục gốc dự án trên máy của mình:

```bash
git switch main
git pull --ff-only origin main
git switch -c feat/account-enrollment-ui
git push -u origin feat/account-enrollment-ui
```

Các lệnh trên giả định branch chưa được tạo. Nếu branch đã có trên máy, dùng `git switch TEN_BRANCH`. Nếu chỉ có trên GitHub, chạy `git fetch origin` rồi `git switch --track origin/TEN_BRANCH`, thay `TEN_BRANCH` bằng tên đã phân công.

### 9.3. Tiếp tục làm việc và cập nhật code chung

Trước khi chuyển branch hoặc cập nhật, commit phần việc hiện tại; không chuyển sang branch khác khi còn thay đổi chưa xử lý.

Mỗi người chuyển về branch của mình:

```bash
# Thành viên 1
git switch feat/academic-management
```

```bash
# Thành viên 2
git switch feat/account-enrollment-ui
```

Sau đó cập nhật code đã được ghép vào `main`:

```bash
git fetch origin
git merge origin/main
```

Nếu có conflict, kiểm tra và sửa các đoạn xung đột, lưu file, `git add` các file đã giải quyết rồi `git commit` để hoàn tất merge. Không chọn bỏ toàn bộ code của một bên khi chưa hiểu phần khác nhau.

### 9.4. Commit và push phần việc

**Thành viên 1:**

```bash
git status
git add .
git commit -m "feat(academic): add student management"
git push -u origin feat/academic-management
```

**Thành viên 2:**

```bash
git status
git add .
git commit -m "feat(account): add login and role checks"
git push -u origin feat/account-enrollment-ui
```

Đổi nội dung commit cho đúng thay đổi thực tế. Sau khi thiết lập theo dõi, có thể dùng `git push`. Chỉ commit khi có thay đổi; không cần chờ làm xong toàn bộ nhiệm vụ mới commit.

### 9.5. Tạo Pull Request và ghép code

| Người tạo PR | Base (nhánh nhận code) | Compare (nhánh chứa thay đổi) | Người review |
| --- | --- | --- | --- |
| Thành viên 1 | `main` | `feat/academic-management` | Thành viên 2 |
| Thành viên 2 | `main` | `feat/account-enrollment-ui` | Thành viên 1 |

1. Push phần việc lên branch của mình rồi tạo PR theo bảng trên.
2. Ghi chức năng đã làm, cách kiểm tra, file CMake cần bổ sung và phần còn thiếu nếu có.
3. Người còn lại review, kiểm tra phần liên quan và yêu cầu sửa nếu cần. Push thêm commit lên cùng branch sẽ cập nhật PR đang mở.
4. Chỉ ghép khi người review đồng ý và phần code trong PR đã được kiểm tra phù hợp. Các PR chỉ cập nhật tài liệu hoặc bộ khung chưa chạy được cần ghi rõ giới hạn đó.
5. Với hai branch dùng lại lâu dài, chọn **Create a merge commit** khi merge PR, nếu repository cho phép; không xóa branch sau khi merge.
6. Sau khi PR được merge, cả hai cập nhật branch của mình bằng `git fetch origin` và `git merge origin/main` trước khi tiếp tục. Đây là bước cần thiết để branch vừa merge cũng nhận phần tích hợp mới trên `main`.

Khi tiếp tục sửa sau một PR đã merge, commit và push lên branch được giao rồi tạo **PR mới**. PR cũ đã merge không mở lại để bổ sung code. Nếu cần xem bản chung trên máy, chuyển sang `main` và chạy `git pull --ff-only origin main` khi thư mục làm việc đã sạch.

Không force push lên `main` để xử lý lỗi hoặc xung đột.

## 10. Kiểm tra trước khi tạo Pull Request

- Build thành công với cấu hình chung của dự án.
- Chạy thử chức năng vừa thay đổi, gồm dữ liệu đúng và dữ liệu không hợp lệ.
- Kiểm tra đọc/ghi lại file nếu thay đổi liên quan đến lưu trữ.
- Kiểm tra quyền truy cập nếu thay đổi liên quan đến tài khoản, đăng ký hoặc nhập điểm.
- Không commit file kết quả build; kiểm tra bằng `git status`.
- Cập nhật README nếu thay đổi cách thiết lập, chạy hoặc định dạng dữ liệu.

## 11. Nội dung `.gitignore` ban đầu

```gitignore
build/
*.exe
*.o
*.obj
*.out
```

Giữ các file mã nguồn `.h`, `.cpp`, `CMakeLists.txt`, `.gitignore` và tài liệu trong Git. Mỗi thành viên tự build trên máy để tạo file chạy phù hợp với môi trường của mình.
