# Nhat ky cong viec - 03/12/2026

Yeu cau:
1. Danh gia cau truc phan app (`src/ui/App.cpp`) va sua neu chua phu hop.
2. Dung MinHeap da viet de lay 5 sinh vien diem cao nhat moi khoa de trao hoc bong. Chi admin duoc xem.

Gia dinh: "moi qua" duoc hieu la **moi khoa** (Faculty), vi nhanh hien tai la `feat/faculty` va du lieu co san khoa (KH01, KH02...).
Neu y ban la khac (vi du moi hoc ky) thi bao lai, phan heap van dung lai duoc.

---

## Buoc 1 - Danh gia App.cpp (truoc khi sua)

`src/ui/App.cpp` dai 2021 dong va lam tat ca moi viec trong mot file:

| Nhom viec | Vi tri cu | Van de |
|---|---|---|
| Doi chuoi UTF-8 <-> UTF-16, tao control, ListView | dong 85-343 | Code giao dien chung, khong lien quan nghiep vu, nhung nam chung file |
| Nap du lieu (tao 7 manager theo dung thu tu) | dong 349-382 | Logic du lieu nam trong UI |
| Ve 8 trang trong mot ham `enter()` | dong 432-946 | Mot ham ~500 dong, if/else theo trang |
| Nghiep vu trong `apply()` | dong 1143-1528 | Kiem tra quyen, kiem tra trung, kiem tra si so, rollback khi luu loi, ghi file... deu nam trong UI. Khong test duoc neu khong mo cua so |
| Dang nhap (kiem tra tai khoan co ho so) | dong 1534-1575 | Nghiep vu nam trong UI |
| Window procedure, tao cua so | dong 1642-2021 | Dung cho, cua UI |

Ket luan: dung la App "om" qua nhieu viec. Van de lon nhat la **nghiep vu nam trong UI**,
vi vay khong the test cac quy tac (dang ky hoc, sua diem...) ma khong chay giao dien.

Huong sua:
- Tach nghiep vu ra lop `SchoolService` (`include/services`, `src/services`). Lop nay so huu cac manager,
  nap du lieu, kiem tra quyen va thuc hien cac thao tac. UI chi doc o nhap, goi service, hien ket qua.
- Tach cac ham tien ich giao dien (doi chuoi, ListView, doc o nhap) ra `ui/Controls`.
- `App.cpp` chi con: ve trang, xu ly su kien, tao cua so.

---

## Buoc 2 - Tong quat hoa MinHeap cua ban (`include/ds/MinHeap.h`)

Ban cu chi so sanh `Enrollment*`. Hoc bong can xep **sinh vien**, nen minh doi 3 ham cua ban
(`exchange`, `MinHeapify`, `MinHeap`) thanh template, giu nguyen cach lam tren mang.
Ham so sanh duoc truyen vao lam tham so cuoi `Less`:

```cpp
MinHeapify(a, n, i, Less);   // truoc: MinHeapify(a, n, i)
MinHeap(a, n, Less);         // truoc: MinHeap(a, n)
```

Them 2 ham dung chung cho moi bai toan "top K" (truoc day GetTopK tu viet vong lap nay):
- `PushTopK(heap, K, x, Less)`: chua du K thi them vao (du K thi xay heap); da du K thi neu
  `x` lon hon dinh `heap[0]` thi thay dinh roi `MinHeapify(..., 0)`.
- `SortDescending(heap, Less)`: heap sort voi min heap -> mang xep tu cao xuong thap.

`LowerTotal` (so diem dang ky) chuyen lai vao `EnrollmentManager.cpp`, vi no chi dung o do.
`EnrollmentManager::GetTopK` gio chi con vong lap goi `PushTopK` roi `SortDescending`.

## Buoc 3 - Tao lop nghiep vu `SchoolService`

File moi: `include/services/SchoolService.h`, `src/services/SchoolService.cpp`.

- So huu 7 manager (truoc day la bien toan cuc trong App.cpp) va nap theo dung thu tu: `Load("data")`.
- Giu tai khoan dang nhap: `Login`, `Logout`, `CurrentUser`. Moi thao tac tu kiem tra quyen
  (`RequireRole`), nen du UI co goi nham thi service van chan.
- Cac thao tac chuyen tu `apply()` sang, giu nguyen thong bao loi cu:
  `UpdateMyTeacherProfile`, `UpdateGrade`, `AddStudent`, `UpdateStudent`, `AddTeacher`,
  `UpdateTeacher`, `AddSubject`, `AddSection`, `RegisterEnrollment`, `CheckTeachesSection`.
- Sua nho khi chuyen `UpdateGrade`: tao `Grade` moi truoc roi moi gan, nen neu mot diem sai thi
  diem cu khong bi sua mot nua; them chan NaN (Grade khong chan NaN).

### Hoc bong - `GetScholarshipCandidates(facultyId, K = 5)`
- Chi ADMIN goi duoc (service throw "Operation not allowed" voi vai tro khac).
- Diem xet = **diem trung binh tong ket co trong so tin chi** cua tat ca mon sinh vien da dang ky:
  `sum(Total * TinChi) / sum(TinChi)`.
- Duyet tung sinh vien cua khoa, dua vao heap bang `PushTopK(heap, 5, ...)`, cuoi cung `SortDescending`.
- Bang diem: ai hoc nhieu tin chi hon xep truoc; van bang thi ma sinh vien nho hon xep truoc.
- Sinh vien chua dang ky mon nao thi khong duoc xet.
- **Luu y:** dang ky moi tao co diem 0/0/0 (chua nhap diem) va hien tai van duoc tinh vao trung binh.
  Project chua phan biet "chua nhap diem" voi "diem 0" (TODO.md cung ghi viec nay). Neu can, co the
  them dieu kien bo qua mon chua co diem, hoac yeu cau so tin chi toi thieu / diem san (vi du >= 8.0).

## Buoc 4 - Tach tien ich giao dien ra `ui/Controls`

File moi: `include/ui/Controls.h`, `src/ui/Controls.cpp` (namespace `ui`).
Gom cac ham khong lien quan nghiep vu: `W`/`U` (doi chuoi), `ReadText`, `SetText`, `Show`,
`MakeControl`, ListView (`AddColumn`, `AddRow`, `ClearListView`, `SelectedRow`),
`FormatScore`, `ParseInt`, `ParseScore`.

## Buoc 5 - Viet lai `src/ui/App.cpp` (2021 -> 994 dong)

App gio chi lo giao dien. Ban cu luu tam o scratchpad cua phien lam viec (khong nam trong repo);
muon xem ban cu thi dung `git diff src/ui/App.cpp` hoac `git show HEAD:src/ui/App.cpp`.

- Ham `enter()` 500 dong tach thanh tung ham ve trang: `showProfile`, `showClasses`, `showGrades`,
  `showStudents`, `showTeachers`, `showSubjects`, `showSections`, `showEnrollments`, `showScholarships`.
  `enter()` chi con reset o nhap roi `switch` goi dung ham.
- Ham `apply()` 380 dong con ~50 dong: doc o nhap, goi ham tuong ung cua `SchoolService`.
- `windowProc` tach `createControls()`, `onCommand()`, `onListNotify()`.
- Bien toan cuc 7 manager + `current` thay bang mot doi tuong `SchoolService school`.
- Giao dien, chu tren man hinh va thong bao loi giu nhu cu.

### Trang hoc bong (chi admin)
- Menu admin them nut thu 7 **Scholarships** (so nut menu tu 6 len 7; nut Refresh/Back
  dich xuong mot chut de khong de len nut menu).
- Bang: Faculty | Rank | Student ID | Full name | Credits | Average. Moi khoa toi da 5 dong,
  cac khoa xep theo ma khoa. Khoa khong co ai duoc xet thi hien "(no graded students)".
- Sinh vien va giao vien khong co nut nay; neu co goi thang thi `SchoolService` van throw.

## Buoc 6 - Build, test

- `CMakeLists.txt`: them `src/services/SchoolService.cpp` (vao student_core), `src/ui/Controls.cpp`
  (vao app) va target test moi `school_service_tests` (file `test_school_service.cpp`).
- Build bang g++ (-Wall -Wextra): app, test cu, test moi deu khong loi, khong canh bao.
- `test.cpp` (test cu): **34 PASS, 0 FAIL**.
- `test_school_service.cpp` (moi, du lieu tao trong thu muc tam, khong dung vao data/): **20 PASS, 0 FAIL**.
  Kiem tra: chua dang nhap/sinh vien/giao vien khong xem duoc hoc bong; dung thu tu top 5;
  trung binh theo trong so tin chi; bang diem; khoa it hon 5 nguoi; khoa rong; K=3; khoa sai; K=0;
  lop day; dang ky trung; giao vien sua lop nguoi khac; diem ngoai 0-10 khong lam hong diem cu;
  diem sua duoc luu file va xep hang cap nhat theo sau khi nap lai.
- Chay that: mo app, dang nhap admin, bam Scholarships -> bang hien dung (khop voi ket qua tinh tay
  tren data/). Thu muc `data/` khong bi thay doi.

Lenh build nhanh khong can CMake (chay o thu muc goc):
```
g++ -std=c++17 -Iinclude src/models/*.cpp src/managers/*.cpp src/services/*.cpp test_school_service.cpp -o school_service_tests.exe
```

## Ket qua tren du lieu that (data/), top hoc bong moi khoa

| Khoa | Xep hang |
|---|---|
| KH01 | SV001 (8.80, 5 TC), SV002 (7.58, 5 TC) |
| KH02 | SV008 (7.05), SV003 (6.40) |
| KH03 | SV004 (8.85, 2 TC), SV005 (4.50) |
| KH04 | SV006 (2.70) |
| KH05 | SV007 (5.10), SV010 (0.00 - chua nhap diem) |

Du lieu mau con it nen moi khoa chua du 5 nguoi.

## Can ban quyet dinh / chua lam

1. **"moi qua" = moi khoa?** Minh dang hieu la moi khoa. Neu la moi hoc ky thi project chua co hoc ky
   trong lop hoc phan; can them truong do truoc.
2. **Dieu kien hoc bong:** hien chi xep theo diem trung binh. Co the can them diem san (vd >= 8.0),
   so tin chi toi thieu, hoac bo qua mon chua nhap diem (vd SV010 dang 0.00 vi diem mac dinh 0/0/0).
3. Chua commit. Cac file moi: `include/services/`, `src/services/`, `include/ui/Controls.h`,
   `src/ui/Controls.cpp`, `test_school_service.cpp`, `WORKLOG.md`, `include/ds/` (MinHeap.h, Hashtable.h).
4. `include/managers/StudentManager.h` co thay doi thut le `public:` tu truoc, khong phai minh sua.
5. `include/ds/Hashtable.h` chi con 2 dong ban dau cua ban, khong dung toi; co the xoa.
6. `EnrollmentManager::ViewStudentGrades` (in ra console) khong duoc app dung; de nguyen.

---

## Bo sung du lieu mau (data/)

Khong dung ten that cua giang vien BKDN: du lieu mau kem ngay sinh, email, tai khoan nen gan ten
nguoi that vao se thanh ho so gia ve nguoi that. Ten khoa va ten mon theo kieu BKDN; ho ten la
ten tieng Viet tu ghep ngau nhien, email dung `@example.com`.

Giu nguyen moi dong cu, chi them dong moi:

| File | Truoc | Sau | Them |
|---|---|---|---|
| faculty.txt | 5 | 10 | KH06 Hoa, KH07 Xay dung DD&CN, KH08 Kien truc, KH09 Quan ly du an, KH10 Moi truong |
| teachers.txt | 10 | 30 | GV011 - GV030 |
| subjects.txt | 10 | 30 | MH011 - MH030 (Giai tich, Vat ly, Suc ben vat lieu, Ket cau BTCT, Hoc may...) |
| course_sections.txt | 10 | 50 | LHP011 - LHP050 |
| students.txt | 10 | 130 | SV011 - SV130, chia deu 10 khoa (moi khoa >= 12 nguoi) |
| enrollments.txt | 11 | 483 | Moi sinh vien moi hoc 3-5 lop; diem theo hoc luc tung nguoi; ~5% chua nhap diem (0/0/0) |
| accounts.txt | 10 | 161 | Tai khoan cho moi sinh vien/giang vien chua co, mat khau `Demo123!` |

- Cot si so (StudentNumber) cua **ca 10 lop cu** duoc tinh lai theo so dang ky thuc te
  (truoc do co lop lech, vd LHP002 ghi 1 nhung co 2 dang ky).
- Tai khoan cu giu nguyen (GV001 van la `xincamon`, SV005 van la `xinchao`, admin `Demo123!`).
- Kiem tra: nap du 7 file bang SchoolService khong loi; dang nhap thu SV050, SV130, GV030, GV001, admin
  deu duoc; khong lop nao vuot suc chua; trang Scholarships hien du 5 nguoi cho moi khoa.
- Test cu 34/34 va test service 20/20 van qua (hai bo test dung du lieu rieng, khong phu thuoc data/).
- Ban sao data cu truoc khi them nam o scratchpad cua phien; muon quay lai thi `git checkout -- data/`.

---

## Dua viec loc du lieu theo vai tro vao SchoolService

- Them `SchoolService::GetVisibleSections()` va `GetVisibleEnrollments(sectionId)`: Service quyet dinh
  ai duoc xem lop/diem nao (admin: tat ca; giao vien: lop minh day, xem diem phai chon lop minh day;
  sinh vien: lop/diem cua minh). Ket qua xep theo ma.
- `showClasses` va `showGrades` trong App.cpp bo vong lap `GetAll()` + `if (role ...) continue`,
  goi hai ham tren thay the.
- Test service them 11 kiem tra: 31/31 PASS. Test cu 34/34 PASS. App build khong loi.
- Them `SchoolService::GetEnrollmentForGrading(sectionId, enrollmentId)`; `loadSelectedStudentGrades` trong
  App.cpp goi ham nay thay vi tu kiem tra `GetCourseSectionId() != activeClass`. Ham nay va `UpdateGrade`
  dung chung ham private `FindGradableEnrollment`, nen quy tac chi viet mot cho.
  Test service them 4 kiem tra: 35/35 PASS. Test cu 34/34 PASS. App build khong loi.
- Da thu bo `using namespace std;` khoi header roi khoi phuc lai theo y nguoi dung (khong muon viet `std::`).
- Xoa `src/models/Date.exe`: file chay bien dich rieng tu Date.cpp luc thu nghiem (29/10), git khong theo doi
  (`*.exe` trong .gitignore), CMake khong dung. Test 35/35 + 34/34 PASS, app build khong loi.

---

## Khoi phuc bo nho khi ghi file loi o cac ham them moi

- Truoc day `AddStudent/AddTeacher/AddSubject/AddSection` them vao bo nho roi moi `SaveToFile()`;
  ghi loi thi item van nam trong bo nho (hien tren man hinh, them lai bi bao trung, mo lai app thi mat).
- Them ham `AddAndSave` (template trong SchoolService.cpp): ghi loi thi `Remove` item vua them roi nem lai loi.
  Bon ham Add* dung chung ham nay.
- `RegisterEnrollment` ghi 2 file: loi o file nao cung go dang ky + giam lai si so; neu enrollments.txt
  da ghi xong ma course_sections.txt loi thi ghi lai enrollments.txt de 2 file khong lech nhau.
- Test gia lap file khong ghi duoc (thay file .txt bang thu muc cung ten): them 13 kiem tra.
  Test service 48/48 PASS, test cu 34/34 PASS, app build khong loi.
- Bo het `std::` trong main.cpp, Date.cpp, Controls.cpp, test.cpp, test_school_service.cpp; file nao chua co
  `using namespace std;` thi them vao (theo y nguoi dung). Test 48/48 + 34/34 PASS, app build khong loi.
