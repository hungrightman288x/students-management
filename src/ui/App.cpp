
#include "ui/App.h"
#include "ui/Controls.h"
#include "services/SchoolService.h"

#include <commctrl.h>
#include <algorithm>
#include <string>
#include <vector>
#include <stdexcept>

using namespace std;
using namespace ui;

// File nay chi lo giao dien: ve tung trang, doc o nhap, goi SchoolService va hien ket qua.
// Moi quy tac nghiep vu (quyen, trung ma, si so, luu file...) nam trong SchoolService.

namespace {

enum {
    LOGIN = 100,
    LOGOUT = 101,

    NAV0 = 200,
    NAV_COUNT = 7,

    APPLY = 300,
    REFRESH = 301,
    BACK = 302,

    LIST = 400,
    FIELD = 500
};

enum class Page {
    Profile,
    Classes,
    Grades,
    Students,
    Teachers,
    Subjects,
    Sections,
    Enrollments,
    Scholarships
};

const int FIELD_COUNT = 8;

// ---------- Control ----------
HWND wnd = nullptr;
HWND headline = nullptr;
HWND note = nullptr;
HWND list = nullptr;

HWND input[FIELD_COUNT]{};
HWND caption[FIELD_COUNT]{};
HWND nav[NAV_COUNT]{};

HWND btnApply = nullptr;
HWND btnRefresh = nullptr;
HWND btnBack = nullptr;
HWND btnLogin = nullptr;
HWND btnLogout = nullptr;

HFONT regular = nullptr;
HFONT strong = nullptr;
HBRUSH background = nullptr;

// ---------- Trang thai ----------
SchoolService school;

Page page = Page::Profile;
string activeClass;       // lop giao vien dang mo
bool editingPerson = false;
string editingId;
vector<string> rowIds;    // ma doi tuong cua tung dong trong ListView

// =====================================================
// TIEN ICH CHO MAN HINH NAY
// =====================================================

const Account& user() {
    const Account* a = school.CurrentUser();
    if (!a) throw runtime_error("Login required");
    return *a;
}

void error(const string& e) {
    MessageBoxW(wnd, W(e).c_str(), L"Student Management - Error", MB_OK | MB_ICONERROR);
}

void info(const wstring& s) {
    SetText(note, s);
}

void col(int i, const wchar_t* name, int width) {
    AddColumn(list, i, name, width);
}

void row(const vector<wstring>& cells, const string& id = "") {
    if (cells.empty()) return;
    AddRow(list, cells);
    rowIds.push_back(id);
}

void clearList() {
    ClearListView(list);
    rowIds.clear();
}

string picked() {
    int i = SelectedRow(list);
    if (i >= 0 && i < (int)rowIds.size()) return rowIds[i];
    return "";
}

string val(int i) {
    return U(ReadText(input[i]));
}

int integer(int i) {
    return ParseInt(val(i));
}

float decimal(int i) {
    return ParseScore(val(i));
}

// Hien cac o nhap theo nhan; action rong thi an nut Apply.
void configure(const vector<wstring>& labels, const wstring& action) {
    for (int i = 0; i < FIELD_COUNT; ++i) {
        bool yes = i < (int)labels.size();

        Show(caption[i], yes);
        Show(input[i], yes);

        if (yes) {
            SetText(caption[i], labels[i]);
            SetText(input[i], L"");
        }
    }

    Show(btnApply, !action.empty());
    SetText(btnApply, action);
}

// Hien thi "KH01 - Ten khoa"; neu khong tim thay chi hien ma khoa.
wstring facultyText(const string& id) {
    const Faculty* f = school.Faculties().FindByID(id);
    if (!f) return W(id);
    return W(f->GetID() + " - " + f->getFacultyName());
}

// =====================================================
// MENU BEN TRAI
// =====================================================

const vector<Page>& navPages() {
    static const vector<Page> student = {Page::Profile, Page::Classes, Page::Grades};
    static const vector<Page> teacher = {Page::Profile, Page::Classes};
    static const vector<Page> admin = {
        Page::Students, Page::Teachers, Page::Subjects, Page::Sections,
        Page::Enrollments, Page::Grades, Page::Scholarships
    };

    Role r = user().GetUserRole();
    if (r == STUDENT) return student;
    if (r == TEACHER) return teacher;
    return admin;
}

void navSetup() {
    vector<wstring> labels;
    Role r = user().GetUserRole();

    if (r == STUDENT) {
        labels = {L"My profile", L"My classes", L"My grades"};
    }
    else if (r == TEACHER) {
        labels = {L"My profile", L"My classes"};
    }
    else {
        labels = {
            L"Students", L"Teachers", L"Subjects", L"Sections",
            L"Enrollments", L"Grades (view)", L"Scholarships"
        };
    }

    for (int i = 0; i < NAV_COUNT; ++i) {
        Show(nav[i], i < (int)labels.size());
        if (i < (int)labels.size()) SetText(nav[i], labels[i]);
    }
}

void enter(Page next);

void chooseNav(int i) {
    const vector<Page>& pages = navPages();
    if (i >= 0 && i < (int)pages.size()) enter(pages[i]);
}

// =====================================================
// VE TUNG TRANG
// =====================================================

void showProfile() {
    const Account& a = user();
    const string id = a.GetID();

    SetText(headline, L"Personal profile");

    col(0, L"ID", 120);
    col(1, L"Name", 250);
    col(2, L"Date of birth", 130);
    col(3, L"Email", 240);

    if (a.GetUserRole() == STUDENT) {
        col(4, L"Faculty", 200);

        const Student* s = school.Students().FindByID(id);
        if (!s) throw runtime_error("Student profile missing");

        row({
            W(s->GetID()), W(s->GetFullName()),
            W(s->GetDateOfBirth().to_string()), W(s->GetEmail()),
            facultyText(s->GetFacultyID())
        }, id);

        info(L"Your personal information is read-only.");
    }
    else if (a.GetUserRole() == TEACHER) {
        const Teacher* t = school.Teachers().FindByID(id);
        if (!t) throw runtime_error("Teacher profile missing");

        row({
            W(t->GetID()), W(t->GetFullName()),
            W(t->GetDateOfBirth().to_string()), W(t->GetEmail())
        }, id);

        configure({L"New full name", L"New email"}, L"Update my profile");
        info(L"Leave a field empty to keep its current value.");
    }
}

void showClasses() {
    const Role r = user().GetUserRole();

    SetText(headline, L"Course sections");

    col(0, L"Section", 110);
    col(1, L"Subject", 260);
    col(2, L"Teacher", 255);
    col(3, L"Students", 95);

    // SchoolService da loc theo vai tro: giao vien thay lop minh day, sinh vien thay lop da dang ky.
    for (const CourseSection* c : school.GetVisibleSections()) {
        const Subject* s = school.Subjects().FindByID(c->GetSubjectId());
        const Teacher* t = school.Teachers().FindByID(c->GetTeacherId());

        row({
            W(c->GetID()),
            s ? W(s->GetSubjectName()) : W(c->GetSubjectId()),
            t ? W(t->GetFullName()) : W(c->GetTeacherId()),
            to_wstring(c->GetStudentNumber())
        }, c->GetID());
    }

    if (r == TEACHER) {
        configure({}, L"View students in selected class");
        info(L"Select a class and click View students, or double-click a class.");
    }
    else {
        info(L"Your registered course sections.");
    }
}

void showGrades() {
    const Role r = user().GetUserRole();

    if (r == TEACHER) {
        if (activeClass.empty()) {
            enter(Page::Classes);
            info(L"Please select a class first.");
            return;
        }

        SetText(headline, L"Students and grades - " + W(activeClass));
    }
    else {
        SetText(headline, L"Grades");
    }

    // Sinh vien: xem mon hoc cua minh.
    // Giao vien: lop chi co mot mon, nen xem ten sinh vien.
    // Admin: can ca sinh vien lan mon hoc.
    const bool showStudent = (r != STUDENT);
    const bool showSubject = (r != TEACHER);

    int column = 0;
    col(column++, L"No.", 55);

    if (showStudent && showSubject) {
        col(column++, L"Student", 160);
        col(column++, L"Subject", 170);
    }
    else if (showStudent) {
        col(column++, L"Student", 195);
    }
    else {
        col(column++, L"Subject", 195);
    }

    const int scoreWidth = (showStudent && showSubject) ? 85 : 100;

    col(column++, L"Attendance", scoreWidth + 10);
    col(column++, L"Midterm", scoreWidth);
    col(column++, L"Final", scoreWidth);
    col(column++, L"Total", scoreWidth);

    int index = 0;

    // SchoolService kiem tra quyen va loc: sinh vien chi thay diem cua minh,
    // giao vien chi thay lop dang mo (va phai la lop minh day), admin thay tat ca.
    const string section = (r == TEACHER) ? activeClass : "";

    for (const Enrollment* e : school.GetVisibleEnrollments(section)) {
        const CourseSection* c = school.Sections().FindByID(e->GetCourseSectionId());
        const Grade& g = e->GetScore();

        vector<wstring> cells;
        cells.push_back(to_wstring(++index));

        if (showStudent) {
            const Student* s = school.Students().FindByID(e->GetStudentId());
            cells.push_back(s ? W(s->GetFullName()) : W(e->GetStudentId()));
        }

        if (showSubject) {
            const Subject* subject = school.Subjects().FindByID(c->GetSubjectId());

            // Kem ma lop hoc phan de phan biet cac lop cung mon.
            cells.push_back(
                (subject ? W(subject->GetSubjectName()) : W(c->GetSubjectId())) +
                L" (" + W(c->GetID()) + L")"
            );
        }

        cells.push_back(FormatScore(g.GetAttendance()));
        cells.push_back(FormatScore(g.GetMidterm()));
        cells.push_back(FormatScore(g.GetFinal()));
        cells.push_back(FormatScore(g.GetTotal()));

        row(cells, e->GetID());
    }

    if (r == TEACHER) {
        configure({L"Attendance (0-10)", L"Midterm (0-10)", L"Final (0-10)"}, L"Save grades");
        Show(btnBack, true);
        info(L"Select a student, edit the scores, then click Save.");
    }
    else {
        info(L"Grades are read-only.");
    }
}

void showStudents() {
    SetText(headline, L"Manage students");

    col(0, L"Student ID", 115);
    col(1, L"Full name", 205);
    col(2, L"Date of birth", 130);
    col(3, L"Email", 240);
    col(4, L"Faculty", 200);

    for (const auto& kv : school.Students().GetAll()) {
        const Student* s = kv.second;

        row({
            W(s->GetID()), W(s->GetFullName()),
            W(s->GetDateOfBirth().to_string()), W(s->GetEmail()),
            facultyText(s->GetFacultyID())
        }, s->GetID());
    }

    configure({
        L"Student ID (SVxxx)", L"Full name", L"Day", L"Month",
        L"Year", L"Email", L"Faculty ID (KHxx)"
    }, L"Add student");

    info(L"Fill all fields to add a student. Select a row to update an existing student.");
}

void showTeachers() {
    SetText(headline, L"Manage teachers");

    col(0, L"Teacher ID", 115);
    col(1, L"Full name", 205);
    col(2, L"Date of birth", 130);
    col(3, L"Email", 290);

    for (const auto& kv : school.Teachers().GetAll()) {
        const Teacher* t = kv.second;

        row({
            W(t->GetID()), W(t->GetFullName()),
            W(t->GetDateOfBirth().to_string()), W(t->GetEmail())
        }, t->GetID());
    }

    configure({
        L"Teacher ID (GVxxx)", L"Full name", L"Day", L"Month", L"Year", L"Email"
    }, L"Add teacher");

    info(L"Fill all fields to add a teacher. Select a row to update an existing teacher.");
}

void showSubjects() {
    SetText(headline, L"Manage subjects");

    col(0, L"Subject ID", 150);
    col(1, L"Subject name", 370);
    col(2, L"Credits", 100);

    for (const auto& kv : school.Subjects().GetAll()) {
        const Subject* s = kv.second;
        row({W(s->GetID()), W(s->GetSubjectName()), to_wstring(s->GetCredits())}, s->GetID());
    }

    configure({L"Subject ID (MHxxx)", L"Subject name", L"Credits"}, L"Add subject");
}

void showSections() {
    SetText(headline, L"Manage course sections");

    col(0, L"Section", 110);
    col(1, L"Subject", 120);
    col(2, L"Teacher", 250);
    col(3, L"Capacity", 100);
    col(4, L"Current", 90);

    for (const auto& kv : school.Sections().GetAll()) {
        const CourseSection* c = kv.second;
        const Teacher* t = school.Teachers().FindByID(c->GetTeacherId());

        row({
            W(c->GetID()), W(c->GetSubjectId()),
            t ? W(t->GetFullName()) : W(c->GetTeacherId()),
            to_wstring(c->GetMaxStudents()), to_wstring(c->GetStudentNumber())
        }, c->GetID());
    }

    configure({L"Section ID (LHPxxx)", L"Subject ID", L"Teacher ID", L"Capacity"}, L"Add empty section");
}

void showEnrollments() {
    SetText(headline, L"Manage enrollments");

    col(0, L"Enrollment", 120);
    col(1, L"Student", 110);
    col(2, L"Section", 110);
    col(3, L"Date", 150);

    for (const auto& kv : school.Enrollments().GetAll()) {
        const Enrollment* e = kv.second;

        row({
            W(e->GetID()), W(e->GetStudentId()),
            W(e->GetCourseSectionId()), W(e->GetEnrollmentDate().to_string())
        }, e->GetID());
    }

    configure({
        L"Enrollment ID (DKxxx)", L"Student ID", L"Section ID", L"Day", L"Month", L"Year"
    }, L"Register student");

    info(L"Admin can register students but cannot edit their grades.");
}

// Chi admin: top 5 sinh vien diem trung binh cao nhat cua moi khoa.
void showScholarships() {
    const int TOP = 5;

    SetText(headline, L"Scholarship candidates");

    col(0, L"Faculty", 190);
    col(1, L"Rank", 55);
    col(2, L"Student ID", 100);
    col(3, L"Full name", 190);
    col(4, L"Credits", 75);
    col(5, L"Average", 85);

    // Hien cac khoa theo thu tu ma khoa cho de doc.
    vector<string> facultyIds;
    for (const auto& kv : school.Faculties().GetAll()) {
        facultyIds.push_back(kv.first);
    }
    sort(facultyIds.begin(), facultyIds.end());

    for (const string& fid : facultyIds) {
        vector<ScholarshipResult> top = school.GetScholarshipCandidates(fid, TOP);

        if (top.empty()) {
            row({facultyText(fid), L"-", L"", L"(no eligible students)", L"", L""});
            continue;
        }

        for (size_t i = 0; i < top.size(); ++i) {
            const Student* s = top[i].student;

            row({
                facultyText(fid), to_wstring(i + 1),
                W(s->GetID()), W(s->GetFullName()),
                to_wstring(top[i].credits), FormatScore(top[i].average)
            }, s->GetID());
        }
    }

    info(
        L"Top 5 students of each faculty by average total score, weighted by credits. "
        L"Students need at least " + to_wstring(SchoolService::MIN_SCHOLARSHIP_CREDITS) +
        L" credits to be considered. Only admins can see this page."
    );
}

// =====================================================
// CHUYEN TRANG
// =====================================================

void resetInputs() {
    SendMessageW(input[1], EM_SETPASSWORDCHAR, 0, 0);

    for (int i = 0; i < FIELD_COUNT; ++i) {
        int x = 225 + (i % 4) * 185;
        int y = 420 + (i / 4) * 68;

        MoveWindow(caption[i], x, y, 175, 20, TRUE);
        MoveWindow(input[i], x, y + 20, 169, 28, TRUE);

        Show(input[i], false);
        Show(caption[i], false);
    }

    SendMessageW(input[0], EM_SETREADONLY, FALSE, 0);
    Show(btnApply, false);
}

void enter(Page next) {
    resetInputs();

    page = next;
    editingPerson = false;
    editingId.clear();

    Show(btnBack, false);
    clearList();

    Show(list, true);
    Show(btnRefresh, true);
    Show(btnLogout, true);

    SetText(headline, L"Student Management");
    info(L"Select an item to continue.");

    switch (next) {
    case Page::Profile:      showProfile(); break;
    case Page::Classes:      showClasses(); break;
    case Page::Grades:       showGrades(); break;
    case Page::Students:     showStudents(); break;
    case Page::Teachers:     showTeachers(); break;
    case Page::Subjects:     showSubjects(); break;
    case Page::Sections:     showSections(); break;
    case Page::Enrollments:  showEnrollments(); break;
    case Page::Scholarships: showScholarships(); break;
    }
}

// =====================================================
// GIAO VIEN - MO LOP, CHON SINH VIEN
// =====================================================

void openSelectedClass() {
    if (!school.CurrentUser() || user().GetUserRole() != TEACHER || page != Page::Classes) return;

    string cid = picked();
    if (cid.empty()) throw runtime_error("Please select a class first");

    school.CheckTeachesSection(cid);
    activeClass = cid;
    enter(Page::Grades);
}

void loadSelectedStudentGrades() {
    if (!school.CurrentUser() || user().GetUserRole() != TEACHER || page != Page::Grades) return;

    string eid = picked();
    if (eid.empty()) return;

    // SchoolService kiem tra giao vien day lop nay va dang ky thuoc dung lop.
    const Enrollment* e = school.GetEnrollmentForGrading(activeClass, eid);

    const Student* student = school.Students().FindByID(e->GetStudentId());
    if (!student) throw runtime_error("Student not found");

    const Grade& g = e->GetScore();

    SetText(input[0], FormatScore(g.GetAttendance()));
    SetText(input[1], FormatScore(g.GetMidterm()));
    SetText(input[2], FormatScore(g.GetFinal()));

    info(L"Selected student: " + W(student->GetFullName()) + L". Edit the scores and click Save.");
}

// =====================================================
// ADMIN - CHON SINH VIEN HOAC GIAO VIEN DE SUA
// =====================================================

void selectPerson() {
    if (!school.CurrentUser() || user().GetUserRole() != ADMIN) return;
    if (page != Page::Students && page != Page::Teachers) return;

    string id = picked();
    if (id.empty()) return;

    string name, email;
    wstring date, faculty;

    if (page == Page::Students) {
        const Student* s = school.Students().FindByID(id);
        if (!s) throw runtime_error("Student not found");

        name = s->GetFullName();
        email = s->GetEmail();
        date = W(s->GetDateOfBirth().to_string());
        faculty = facultyText(s->GetFacultyID());
    }
    else {
        const Teacher* t = school.Teachers().FindByID(id);
        if (!t) throw runtime_error("Teacher not found");

        name = t->GetFullName();
        email = t->GetEmail();
        date = W(t->GetDateOfBirth().to_string());
    }

    editingPerson = true;
    editingId = id;

    SetText(input[0], W(id));
    for (int i = 1; i < 7; ++i) SetText(input[i], L"");

    // An 3 o ngay, thang, nam khi cap nhat.
    for (int i = 2; i <= 4; ++i) {
        Show(input[i], false);
        Show(caption[i], false);
    }

    // Khong cho sua ma (khoa chinh).
    SendMessageW(input[0], EM_SETREADONLY, TRUE, 0);

    SetText(btnApply, L"Update information");
    Show(btnBack, true);

    info(
        L"Selected: " + W(name) + L" | DOB: " + date + L" | Email: " + W(email) +
        (faculty.empty() ? L"" : L" | Faculty: " + faculty) +
        L". Empty fields keep old values."
    );
}

// =====================================================
// NUT APPLY: DOC O NHAP ROI GOI SERVICE
// =====================================================

void apply() {
    const Role r = user().GetUserRole();

    if (r == TEACHER && page == Page::Classes) {
        openSelectedClass();
        return;
    }

    if (r == TEACHER && page == Page::Profile) {
        school.UpdateMyTeacherProfile(val(0), val(1));
    }
    else if (r == TEACHER && page == Page::Grades) {
        string eid = picked();
        if (eid.empty()) throw runtime_error("Select a student first");

        school.UpdateGrade(activeClass, eid, decimal(0), decimal(1), decimal(2));
    }
    else if (r == ADMIN && page == Page::Students) {
        if (editingPerson) {
            school.UpdateStudent(editingId, val(1), val(5), val(6));
        }
        else {
            school.AddStudent(val(0), val(1), integer(2), integer(3), integer(4), val(5), val(6));
        }
    }
    else if (r == ADMIN && page == Page::Teachers) {
        if (editingPerson) {
            school.UpdateTeacher(editingId, val(1), val(5));
        }
        else {
            school.AddTeacher(val(0), val(1), integer(2), integer(3), integer(4), val(5));
        }
    }
    else if (r == ADMIN && page == Page::Subjects) {
        school.AddSubject(val(0), val(1), integer(2));
    }
    else if (r == ADMIN && page == Page::Sections) {
        school.AddSection(val(0), val(1), val(2), integer(3));
    }
    else if (r == ADMIN && page == Page::Enrollments) {
        school.RegisterEnrollment(val(0), val(1), val(2), integer(3), integer(4), integer(5));
    }
    else {
        throw runtime_error("Operation not allowed");
    }

    enter(page);
    info(L"Saved successfully.");
}

// =====================================================
// DANG NHAP / DANG XUAT
// =====================================================

void login() {
    school.Login(val(0), val(1));

    Show(btnLogin, false);
    navSetup();
    Show(btnLogout, true);

    chooseNav(0);
}

void logout() {
    school.Logout();

    activeClass.clear();
    editingPerson = false;
    editingId.clear();

    clearList();

    Show(list, false);
    Show(btnRefresh, false);
    Show(btnBack, false);
    Show(btnLogout, false);
    Show(btnApply, false);

    for (HWND n : nav) Show(n, false);

    SetText(headline, L"STUDENT MANAGEMENT");
    info(L"Log in using your username and password.");

    configure({L"Username", L"Password"}, L"");

    for (int i = 0; i < 2; ++i) {
        MoveWindow(caption[i], 225, 130 + i * 68, 350, 22, TRUE);
        MoveWindow(input[i], 225, 156 + i * 68, 330, 32, TRUE);
    }

    SendMessageW(input[1], EM_SETPASSWORDCHAR, (WPARAM)L'\x25cf', 0);
    InvalidateRect(input[1], nullptr, TRUE);

    Show(btnLogin, true);
}

// =====================================================
// TAO CONTROL KHI MO CUA SO
// =====================================================

HWND make(const wchar_t* cls, const wchar_t* text, int x, int y, int w, int h,
          int id = 0, DWORD style = 0, DWORD extra = 0) {
    return MakeControl(wnd, regular, cls, text, x, y, w, h, id, style, extra);
}

void createControls() {
    regular = CreateFontW(-17, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                          0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    strong = CreateFontW(-28, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET,
                         0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    background = CreateSolidBrush(RGB(245, 247, 252));

    headline = make(L"STATIC", L"STUDENT MANAGEMENT", 25, 22, 820, 44);
    SendMessageW(headline, WM_SETFONT, (WPARAM)strong, TRUE);

    // Dong trang thai nam duoi nut Save.
    note = make(L"STATIC", L"", 225, 650, 735, 56);

    for (int i = 0; i < NAV_COUNT; ++i) {
        nav[i] = make(L"BUTTON", L"", 20, 105 + i * 53, 175, 43, NAV0 + i, BS_PUSHBUTTON);
    }

    btnLogout = make(L"BUTTON", L"Logout", 840, 22, 110, 38, LOGOUT, BS_PUSHBUTTON);

    list = make(WC_LISTVIEWW, L"", 225, 105, 740, 300, LIST,
                LVS_REPORT | LVS_SINGLESEL | WS_BORDER, WS_EX_CLIENTEDGE);

    ListView_SetExtendedListViewStyle(list,
        LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);

    for (int i = 0; i < FIELD_COUNT; ++i) {
        int x = 225 + (i % 4) * 185;
        int y = 420 + (i / 4) * 68;

        caption[i] = make(L"STATIC", L"", x, y, 175, 20);
        input[i] = make(L"EDIT", L"", x, y + 20, 169, 28, FIELD + i,
                        WS_BORDER | ES_AUTOHSCROLL | WS_TABSTOP, WS_EX_CLIENTEDGE);
    }

    btnApply = make(L"BUTTON", L"Save", 225, 580, 270, 40, APPLY, BS_PUSHBUTTON);

    // Menu co toi da 7 nut (den y = 466), nen Refresh/Back dat ben duoi.
    btnRefresh = make(L"BUTTON", L"Refresh", 20, 490, 175, 40, REFRESH, BS_PUSHBUTTON);
    btnBack = make(L"BUTTON", L"Back to list", 20, 545, 175, 40, BACK, BS_PUSHBUTTON);

    btnLogin = make(L"BUTTON", L"Login", 225, 280, 160, 40, LOGIN, BS_DEFPUSHBUTTON);
}

// =====================================================
// XU LY SU KIEN
// =====================================================

void onCommand(int id) {
    const bool loggedIn = school.CurrentUser() != nullptr;

    if (id == LOGIN) {
        login();
    }
    else if (id == LOGOUT) {
        logout();
    }
    else if (id >= NAV0 && id < NAV0 + NAV_COUNT && loggedIn) {
        chooseNav(id - NAV0);
    }
    else if (id == APPLY && loggedIn) {
        apply();
    }
    else if (id == REFRESH && loggedIn) {
        enter(page);
    }
    else if (id == BACK && loggedIn) {
        if (user().GetUserRole() == TEACHER && page == Page::Grades) {
            activeClass.clear();
            enter(Page::Classes);
        }
        else if (page == Page::Students || page == Page::Teachers) {
            enter(page);
        }
        else {
            chooseNav(0);
        }
    }
}

// Chi xu ly khi mot dong vua duoc chon (khong phai bo chon).
bool rowJustSelected(LPARAM lp) {
    const NMLISTVIEW* evt = (const NMLISTVIEW*)lp;
    return (evt->uChanged & LVIF_STATE) &&
           (evt->uNewState & LVIS_SELECTED) &&
           !(evt->uOldState & LVIS_SELECTED);
}

void onListNotify(const NMHDR* hdr, LPARAM lp) {
    const Role r = user().GetUserRole();

    if (hdr->code == NM_DBLCLK && page == Page::Classes && r == TEACHER) {
        openSelectedClass();
    }
    else if (hdr->code == LVN_ITEMCHANGED && page == Page::Grades && r == TEACHER) {
        if (rowJustSelected(lp)) loadSelectedStudentGrades();
    }
    else if (hdr->code == LVN_ITEMCHANGED && r == ADMIN &&
             (page == Page::Students || page == Page::Teachers)) {
        if (rowJustSelected(lp)) selectPerson();
    }
}

LRESULT CALLBACK windowProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {

    case WM_CREATE:
        wnd = h;
        createControls();
        logout();

        try {
            school.Load("data");
        }
        catch (const exception& e) {
            error(string("Cannot load data: ") + e.what());
        }
        return 0;

    case WM_COMMAND:
        try {
            onCommand(LOWORD(wp));
        }
        catch (const exception& e) {
            error(e.what());
        }
        return 0;

    case WM_NOTIFY: {
        const NMHDR* hdr = (const NMHDR*)lp;

        if (hdr && hdr->idFrom == LIST && school.CurrentUser()) {
            try {
                onListNotify(hdr, lp);
            }
            catch (const exception& e) {
                error(e.what());
            }
        }
        return 0;
    }

    case WM_ERASEBKGND: {
        RECT rc;
        GetClientRect(h, &rc);
        FillRect((HDC)wp, &rc, background);
        return 1;
    }

    case WM_CTLCOLORSTATIC:
        SetBkMode((HDC)wp, TRANSPARENT);
        SetTextColor((HDC)wp, RGB(29, 50, 83));
        return (LRESULT)background;

    case WM_DESTROY:
        DeleteObject(regular);
        DeleteObject(strong);
        DeleteObject(background);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(h, msg, wp, lp);
}

} // namespace

// =====================================================
// DIEM VAO CUA GIAO DIEN
// =====================================================

int RunApplication(HINSTANCE instance, int showCommand) {
    INITCOMMONCONTROLSEX cc{sizeof(cc), ICC_LISTVIEW_CLASSES};
    InitCommonControlsEx(&cc);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.hInstance = instance;
    wc.lpfnWndProc = windowProc;
    wc.lpszClassName = L"SMS2026Desktop";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    if (!RegisterClassExW(&wc)) return 1;

    HWND h = CreateWindowExW(
        0, wc.lpszClassName, L"Student Management System",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1000, 790,
        nullptr, nullptr, instance, nullptr
    );

    if (!h) return 1;

    ShowWindow(h, showCommand);
    UpdateWindow(h);

    MSG m{};
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }

    return (int)m.wParam;
}
