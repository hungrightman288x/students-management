// Test SchoolService: phan quyen, sua diem, dang ky hoc va xet hoc bong (top 5 moi khoa bang MinHeap).
// Du lieu mau duoc tao trong thu muc tam, khong sua thu muc data/.

#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

#include "services/SchoolService.h"

using namespace std;

namespace fs = filesystem;

int passed = 0;
int failed = 0;

void Check(bool condition, const string& description) {
    if (condition) {
        ++passed;
        cout << "[PASS] " << description << '\n';
    } else {
        ++failed;
        cout << "[FAIL] " << description << '\n';
    }
}

void CheckThrows(const function<void()>& action, const string& description) {
    bool threw = false;
    try {
        action();
    } catch (const exception&) {
        threw = true;
    }
    Check(threw, description);
}

void Write(const fs::path& file, const string& content) {
    ofstream out(file);
    out << content;
}

// Diem chuyen can = giua ky = cuoi ky = x nen diem tong ket = x.
string Line(const string& id, const string& student, const string& section, int x) {
    string s = to_string(x);
    return id + "|" + student + "|" + section + "|1|9|2026|" + s + "|" + s + "|" + s + "\n";
}

fs::path MakeData() {
    fs::path dir = fs::temp_directory_path() /
        ("school_service_test_" + to_string(
            chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);

    Write(dir / "faculty.txt",
          "KH01|Cong nghe thong tin\n"
          "KH02|Co khi\n"
          "KH03|Khoa chua co sinh vien\n");

    string students;
    for (int i = 1; i <= 8; ++i) {
        string id = "SV00" + to_string(i);
        students += id + "|Sinh vien " + to_string(i) + "|1|1|2005|" + id + "@example.com|KH01\n";
    }
    students += "SV010|Sinh vien 10|1|1|2005|sv010@example.com|KH02\n";
    students += "SV011|Sinh vien 11|1|1|2005|sv011@example.com|KH02\n";
    Write(dir / "students.txt", students);

    Write(dir / "teachers.txt",
          "GV001|Giao vien 1|1|1|1980|gv1@example.com\n"
          "GV002|Giao vien 2|1|1|1980|gv2@example.com\n");

    // MH001: 3 tin chi, MH002: 2 tin chi, MH003: 1 tin chi.
    Write(dir / "subjects.txt",
          "MH001|Toan|3\n"
          "MH002|Ly|2\n"
          "MH003|The duc|1\n");

    // LHP004 chi chua 1 sinh vien va da day.
    Write(dir / "course_sections.txt",
          "LHP001|MH001|GV001|50|6\n"
          "LHP002|MH002|GV001|50|3\n"
          "LHP003|MH003|GV002|50|2\n"
          "LHP004|MH001|GV002|1|1\n");

    // Diem trung binh co trong so tin chi (KH01):
    // SV001: (9*3 + 8*2) / 5 = 8.6     SV002: (10*3 + 4*1) / 4 = 8.5
    // SV003: 10 (chi 1 tin chi)        SV004: 7
    // SV005: 8 (5 tin chi)             SV006: 8 (2 tin chi)
    // SV007: 5                         SV008: chua dang ky mon nao
    // KH02: SV010: 6, SV011: 9
    Write(dir / "enrollments.txt",
          Line("DK001", "SV001", "LHP001", 9) +
          Line("DK002", "SV001", "LHP002", 8) +
          Line("DK003", "SV002", "LHP001", 10) +
          Line("DK004", "SV002", "LHP003", 4) +
          Line("DK005", "SV003", "LHP003", 10) +
          Line("DK006", "SV004", "LHP001", 7) +
          Line("DK007", "SV005", "LHP001", 8) +
          Line("DK008", "SV005", "LHP002", 8) +
          Line("DK009", "SV006", "LHP002", 8) +
          Line("DK010", "SV007", "LHP001", 5) +
          Line("DK011", "SV010", "LHP001", 6) +
          Line("DK012", "SV011", "LHP004", 9));

    Write(dir / "accounts.txt",
          "admin|admin123|ADMIN\n"
          "GV001|gv1|TEACHER\n"
          "GV002|gv2|TEACHER\n"
          "SV001|sv1|STUDENT\n");

    return dir;
}

vector<string> Ids(const vector<ScholarshipResult>& results) {
    vector<string> ids;
    for (const ScholarshipResult& r : results) ids.push_back(r.student->GetID());
    return ids;
}

vector<string> SectionIds(const vector<const CourseSection*>& items) {
    vector<string> ids;
    for (const CourseSection* c : items) ids.push_back(c->GetID());
    return ids;
}

vector<string> EnrollmentIds(const vector<const Enrollment*>& items) {
    vector<string> ids;
    for (const Enrollment* e : items) ids.push_back(e->GetID());
    return ids;
}

// Gia lap file khong ghi duoc: thay file bang thu muc cung ten, ofstream se mo that bai.
// Tra ve noi dung cu de Unblock ghi lai.
string Block(const fs::path& file) {
    ifstream in(file);
    string content((istreambuf_iterator<char>(in)), istreambuf_iterator<char>());
    in.close();
    fs::remove(file);
    fs::create_directory(file);
    return content;
}

void Unblock(const fs::path& file, const string& content) {
    fs::remove(file);
    Write(file, content);
}

bool FileContains(const fs::path& file, const string& text) {
    ifstream in(file);
    string content((istreambuf_iterator<char>(in)), istreambuf_iterator<char>());
    return content.find(text) != string::npos;
}

bool Near(float a, float b) {
    return fabs(a - b) < 0.001f;
}

int main() {
    fs::path dir = MakeData();
    const string data = dir.string();

    {
        SchoolService school;
        school.Load(data);

        cout << "\n--- Phan quyen xem hoc bong ---\n";
        CheckThrows([&] { school.GetScholarshipCandidates("KH01"); }, "Chua dang nhap thi khong xem duoc");

        school.Login("SV001", "sv1");
        CheckThrows([&] { school.GetScholarshipCandidates("KH01"); }, "Sinh vien khong xem duoc");
        CheckThrows([&] { school.AddSubject("MH009", "Hoa", 2); }, "Sinh vien khong them duoc mon hoc");

        school.Login("GV001", "gv1");
        CheckThrows([&] { school.GetScholarshipCandidates("KH01"); }, "Giao vien khong xem duoc");

        CheckThrows([&] { school.Login("admin", "sai"); }, "Sai mat khau bi tu choi");

        cout << "\n--- Du lieu duoc xem theo vai tro ---\n";
        school.Logout();
        CheckThrows([&] { school.GetVisibleSections(); }, "Chua dang nhap thi khong xem duoc lop");
        CheckThrows([&] { school.GetVisibleEnrollments(); }, "Chua dang nhap thi khong xem duoc diem");

        school.Login("SV001", "sv1");
        Check(SectionIds(school.GetVisibleSections()) == vector<string>({"LHP001", "LHP002"}),
              "Sinh vien chi thay lop minh da dang ky");
        Check(EnrollmentIds(school.GetVisibleEnrollments()) == vector<string>({"DK001", "DK002"}),
              "Sinh vien chi thay diem cua minh");
        Check(EnrollmentIds(school.GetVisibleEnrollments("LHP001")) == vector<string>({"DK001"}),
              "Sinh vien loc theo lop van chi thay diem cua minh");

        school.Login("GV002", "gv2");
        Check(SectionIds(school.GetVisibleSections()) == vector<string>({"LHP003", "LHP004"}),
              "Giao vien chi thay lop minh day");
        Check(EnrollmentIds(school.GetVisibleEnrollments("LHP003")) == vector<string>({"DK004", "DK005"}),
              "Giao vien thay ca lop minh day");
        CheckThrows([&] { school.GetVisibleEnrollments("LHP001"); }, "Giao vien khong xem duoc lop nguoi khac");
        CheckThrows([&] { school.GetVisibleEnrollments(); }, "Giao vien phai chon lop truoc");

        school.Login("admin", "admin123");
        Check(school.GetVisibleSections().size() == 4, "Admin thay moi lop");
        Check(school.GetVisibleEnrollments().size() == 12, "Admin thay moi dang ky");

        cout << "\n--- Xet hoc bong (admin) ---\n";
        school.Login("admin", "admin123");

        vector<ScholarshipResult> kh01 = school.GetScholarshipCandidates("KH01");
        Check(Ids(kh01) == vector<string>({"SV003", "SV001", "SV002", "SV005", "SV006"}),
              "KH01 lay dung 5 sinh vien, xep tu cao xuong thap");
        Check(kh01.size() == 5 && Near(kh01[0].average, 10.0f) && Near(kh01[1].average, 8.6f) &&
              Near(kh01[2].average, 8.5f) && Near(kh01[3].average, 8.0f),
              "Diem trung binh tinh theo trong so tin chi");
        Check(kh01.size() == 5 && kh01[3].credits == 5 && kh01[4].credits == 2,
              "Bang diem thi ai nhieu tin chi hon xep truoc");

        Check(Ids(school.GetScholarshipCandidates("KH02")) == vector<string>({"SV011", "SV010"}),
              "Khoa it hon 5 sinh vien thi tra ve het, dung thu tu");
        Check(school.GetScholarshipCandidates("KH03").empty(), "Khoa khong co sinh vien thi rong");
        Check(Ids(school.GetScholarshipCandidates("KH01", 3)) == vector<string>({"SV003", "SV001", "SV002"}),
              "K = 3 lay 3 sinh vien dau");

        CheckThrows([&] { school.GetScholarshipCandidates("KH99"); }, "Khoa khong ton tai bi tu choi");
        CheckThrows([&] { school.GetScholarshipCandidates("KH01", 0); }, "K = 0 bi tu choi");

        cout << "\n--- Dang ky hoc (admin) ---\n";
        CheckThrows([&] { school.RegisterEnrollment("DK020", "SV008", "LHP004", 1, 9, 2026); },
                    "Lop da day thi khong dang ky duoc");
        CheckThrows([&] { school.RegisterEnrollment("DK020", "SV001", "LHP001", 1, 9, 2026); },
                    "Sinh vien da co trong lop thi khong dang ky lai");

        cout << "\n--- Ghi file loi thi bo nho tra ve nhu cu ---\n";
        {
            string old = Block(dir / "students.txt");
            CheckThrows([&] { school.AddStudent("SV099", "Moi", 1, 1, 2005, "sv099@example.com", "KH01"); },
                        "Them sinh vien bao loi khi khong ghi duoc file");
            Check(school.Students().FindByID("SV099") == nullptr, "Sinh vien loi khong con trong bo nho");
            Unblock(dir / "students.txt", old);

            school.AddStudent("SV099", "Moi", 1, 1, 2005, "sv099@example.com", "KH01");
            Check(school.Students().FindByID("SV099") != nullptr,
                  "Ghi duoc file roi thi them lai cung ma, khong bi bao trung");
        }
        {
            string old = Block(dir / "subjects.txt");
            CheckThrows([&] { school.AddSubject("MH099", "Hoa", 2); }, "Them mon hoc bao loi khi khong ghi duoc file");
            Check(school.Subjects().FindByID("MH099") == nullptr, "Mon hoc loi khong con trong bo nho");
            Unblock(dir / "subjects.txt", old);
        }
        {
            // enrollments.txt loi: khong ghi duoc gi ca.
            string old = Block(dir / "enrollments.txt");
            CheckThrows([&] { school.RegisterEnrollment("DK030", "SV008", "LHP001", 1, 9, 2026); },
                        "Dang ky bao loi khi khong ghi duoc enrollments.txt");
            Check(school.Enrollments().FindByID("DK030") == nullptr, "Dang ky loi khong con trong bo nho");
            Check(school.Sections().FindByID("LHP001")->GetStudentNumber() == 6, "Si so tra ve nhu cu");
            Unblock(dir / "enrollments.txt", old);
        }
        {
            // enrollments.txt ghi duoc, course_sections.txt loi: enrollments.txt phai duoc ghi lai nhu cu.
            string old = Block(dir / "course_sections.txt");
            CheckThrows([&] { school.RegisterEnrollment("DK031", "SV008", "LHP001", 1, 9, 2026); },
                        "Dang ky bao loi khi khong ghi duoc course_sections.txt");
            Check(school.Enrollments().FindByID("DK031") == nullptr, "Dang ky loi khong con trong bo nho (file 2)");
            Check(school.Sections().FindByID("LHP001")->GetStudentNumber() == 6, "Si so tra ve nhu cu (file 2)");
            Check(!FileContains(dir / "enrollments.txt", "DK031"),
                  "enrollments.txt duoc ghi lai, khong lech voi course_sections.txt");
            Unblock(dir / "course_sections.txt", old);

            school.RegisterEnrollment("DK031", "SV008", "LHP001", 1, 9, 2026);
            Check(school.Sections().FindByID("LHP001")->GetStudentNumber() == 7 &&
                  FileContains(dir / "enrollments.txt", "DK031"),
                  "Ghi duoc file roi thi dang ky lai thanh cong");
        }

        cout << "\n--- Giao vien sua diem ---\n";
        school.Login("GV001", "gv1");

        const Enrollment* picked = school.GetEnrollmentForGrading("LHP001", "DK006");
        Check(picked != nullptr && picked->GetID() == "DK006", "Giao vien lay duoc dang ky trong lop minh day");
        CheckThrows([&] { school.GetEnrollmentForGrading("LHP003", "DK005"); },
                    "Khong lay duoc dang ky o lop giao vien khac");
        CheckThrows([&] { school.GetEnrollmentForGrading("LHP001", "DK001X"); },
                    "Dang ky khong ton tai bi tu choi");
        CheckThrows([&] { school.GetEnrollmentForGrading("LHP001", "DK002"); },
                    "Dang ky thuoc lop khac (LHP002) bi tu choi du cung giao vien");

        CheckThrows([&] { school.UpdateGrade("LHP003", "DK005", 1, 1, 1); },
                    "Khong sua duoc diem lop cua giao vien khac");
        CheckThrows([&] { school.UpdateGrade("LHP001", "DK006", 10, 11, 10); },
                    "Diem ngoai 0-10 bi tu choi");
        Check(Near(school.Enrollments().FindByID("DK006")->GetScore().GetAttendance(), 7.0f),
              "Diem sai thi diem cu giu nguyen");

        school.UpdateGrade("LHP001", "DK006", 10, 10, 10);
    }

    {
        // Nap lai tu file: diem moi phai con, va SV004 (10 diem, 3 tin chi) dung dau KH01.
        SchoolService school;
        school.Load(data);
        school.Login("admin", "admin123");

        Check(Near(school.Enrollments().FindByID("DK006")->GetScore().GetTotal(), 10.0f),
              "Diem da sua duoc luu xuong file");

        vector<string> ids = Ids(school.GetScholarshipCandidates("KH01"));
        Check(!ids.empty() && ids[0] == "SV004" && ids.size() > 1 && ids[1] == "SV003",
              "Sau khi sua diem, xep hang hoc bong cap nhat theo");
    }

    error_code ignored;
    fs::remove_all(dir, ignored);

    cout << "\nKet qua: " << passed << " PASS, " << failed << " FAIL\n";
    return failed == 0 ? 0 : 1;
}
