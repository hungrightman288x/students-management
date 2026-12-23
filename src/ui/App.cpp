#define NOMINMAX
#include "ui/App.h"
#include "ui/Controls.h"
#include "services/SchoolService.h"
#include <algorithm>
#include <commctrl.h>
#include <stdexcept>
#include <unordered_map>
using namespace std;
using namespace ui;

namespace {
enum class Page {
    Login,
    Profile,
    Classes,
    Grades,
    Students,
    Teachers,
    Subjects,
    Sections,
    Enrollments,
    Faculties,
    Scholarships,
    Password
};

enum {
    LOGIN_BUTTON = 100,
    LOGOUT_BUTTON,
    APPLY,
    REFRESH,
    BACK,
    REMOVE_ROW,
    SEARCH,
    SORT_BOX,
    FILTER_BOX,
    TABLE,
    NAV = 200,
    FIELD = 300
};

const int FIELD_COUNT = 9;
const int NAV_COUNT = 9;
SchoolService school;
Page page = Page::Login;
string activeClass, editingId, searchId;
vector<Page> pages;
vector<string> rowIds, filterIds;
vector<int> widths;
int fieldCount = 0;
bool drawing = false;

HWND wnd, headline, accountLabel, note, list, countLabel;
HWND passwordHint;
HWND searchField, searchButton, filterBox, sortBox;
HWND btnLogin, btnLogout, btnApply, btnBack, btnRefresh, btnDelete;
HWND input[FIELD_COUNT], caption[FIELD_COUNT], nav[NAV_COUNT];
HFONT regular, strong;
HBRUSH background, sidebar;

const Account& user() {
    if (!school.CurrentUser()) throw runtime_error("Login required");
    return *school.CurrentUser();
}

void error(const string& message) {
    MessageBoxW(wnd, W(message).c_str(), L"Student Management", MB_OK | MB_ICONERROR);
}

void info(const wstring& text) {
    SetText(note, text);
}
string val(int i) {
    return U(ReadText(input[i]));
}
int number(int i) {
    return ParseInt(val(i));
}
void put(int i, const string& text) {
    SetText(input[i], W(text));
}
void putNumber(int i, int n) {
    SetText(input[i], to_wstring(n));
}

wstring facultyText(const string& id) {
    const Faculty* f = school.Faculties().FindByID(id);
    return f ? W(id + " - " + f->GetFacultyName()) : W(id);
}

// Giu ma thuc cua tung dong. Sau khi loc/sap xep, vi tri dong co the doi.
void row(const vector<wstring>& cells, const string& id) {
    AddRow(list, cells);
    rowIds.push_back(id);
}

string picked() {
    int i = SelectedRow(list);
    if (i < 0 || i >= static_cast<int>(rowIds.size())) return "";
    return rowIds[i];
}

void col(const wchar_t* name, int width) {
    AddColumn(list, static_cast<int>(widths.size()), name, width);
    widths.push_back(width);
}

bool canSearch() {
    return page == Page::Students || page == Page::Teachers || page == Page::Subjects ||
           page == Page::Sections || page == Page::Enrollments;
}

bool canSort() {
    return page == Page::Students || page == Page::Teachers;
}
bool byFaculty() {
    return page == Page::Students || page == Page::Scholarships;
}
bool canFilter() {
    return byFaculty() || page == Page::Enrollments ||
           (page == Page::Grades && user().GetUserRole() == ADMIN);
}

// Tinh bo cuc o moc 96 DPI. Chi doi sang pixel khi dat control.
int uiDpi = 96;

int px(int value) {
    return MulDiv(value, uiDpi, 96);
}

// Khong sao chep vung anh cu hoac ve tung o khi cac o khac con dang di chuyen.
void place(HWND control, int x, int y, int width, int height) {
    SetWindowPos(control, nullptr, px(x), px(y), px(width), px(height),
                 SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW | SWP_NOCOPYBITS);
}

// Bo tri lai khi doi trang hoac thay doi kich thuoc cua so.
void arrangeControls() {
    RECT rect;
    GetClientRect(wnd, &rect);
    int w = MulDiv(rect.right, 96, uiDpi);
    int h = MulDiv(rect.bottom, 96, uiDpi);
    int x = 210, area = w - x - 22;
    int middle = (w - 340) / 2;
    bool login = page == Page::Login;
    bool password = page == Page::Password;
    int titleX = login ? middle : x;
    place(headline, titleX, login ? h / 2 - 170 : 14, login ? 380 : area - 305, 40);
    place(accountLabel, w - 310, 23, 168, 28);
    place(btnLogout, w - 127, 13, 105, 37);
    place(btnLogin, middle, h / 2 + 57, 340, 40);
    place(note, login ? middle : x, login ? h / 2 + 113 : h - 39, login ? 410 : area, 34);

    for (int i = 0; i < NAV_COUNT; ++i) place(nav[i], 14, 18 + i * 46, 165, 37);
    place(btnRefresh, 14, h - 61, 165, 37);

    int pos = x;
    if (canSearch()) {
        place(searchField, pos, 66, 146, 30);
        place(searchButton, pos + 151, 65, 95, 32);
        pos += 258;
    }
    if (canFilter()) {
        int boxWidth = canSort() ? area - 456 : std::min(395, x + area - pos);
        place(filterBox, pos, 66, boxWidth, 340);
    }
    if (canSort()) place(sortBox, x + area - 185, 66, 185, 260);

    int top = (canSearch() || canFilter()) ? 110 : 67;
    int columns = fieldCount <= 3 ? 3 : 5;
    int rows = (fieldCount + columns - 1) / columns;
    int formTop = h - 105 - rows * 62;
    if (login) formTop = h / 2 - 95;
    if (password) {
        formTop = 104;
        place(passwordHint, x + 370, formTop + 70, area - 380, 205);
    } else if (page == Page::Students || page == Page::Teachers) {
        // Giu huong dan ngay duoi hai o mat khau khi tao ho so.
        if (editingId.empty()) {
            formTop -= 54;
            place(passwordHint, x, formTop + rows * 62, area, 52);
        }
    }
    for (int i = 0; i < fieldCount; ++i) {
        int fieldWidth = area / columns;
        int fx = x + (i % columns) * fieldWidth;
        int fy = formTop + (i / columns) * 62;
        if (login || password) {
            fieldWidth = 350;
            fx = login ? middle : x;
            fy = formTop + i * 70;
        }
        place(caption[i], fx, fy, fieldWidth - 8, 21);
        place(input[i], fx, fy + 21, fieldWidth - 10, 30);
    }
    int buttonY = password ? formTop + fieldCount * 70 + 5 : h - 92;
    place(btnApply, x, buttonY, 222, 38);
    place(btnBack, x + 236, buttonY, 164, 38);
    place(btnDelete, x + area - 175, buttonY, 175, 38);
    if (login || password) return;

    int bottom = formTop - 14;
    if (fieldCount == 0 && !IsWindowVisible(btnApply) && !IsWindowVisible(btnBack)) bottom = h - 48;
    place(list, x, top, area, std::max(90, bottom - top - 30));
    place(countLabel, x, bottom - 24, area, 24);
    int total = 0;
    for (int width : widths) total += width;
    int available = px(area) - GetSystemMetrics(SM_CXVSCROLL) - px(8);
    for (int i = 0; i < static_cast<int>(widths.size()); ++i) {
        int width = std::max(widths[i] * available / total, px(widths[i]) * 3 / 4);
        ListView_SetColumnWidth(list, i, width);
    }
}

// Ca man hinh dang nhap va doi mat khau cung phai qua buoc ve lai nay.
void layout() {
    if (!btnLogin) return;
    arrangeControls();
    RedrawWindow(wnd, nullptr, nullptr,
                 RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

void configure(const vector<wstring>& labels, const wstring& action, int passwordFrom = FIELD_COUNT) {
    fieldCount = static_cast<int>(labels.size());
    Show(passwordHint, page != Page::Login && passwordFrom < fieldCount);
    for (int i = 0; i < FIELD_COUNT; ++i) {
        SetText(input[i], L"");
        SendMessageW(input[i], EM_SETREADONLY, FALSE, 0);
        SendMessageW(input[i], EM_SETPASSWORDCHAR, i >= passwordFrom ? L'*' : 0, 0);
        if (i < fieldCount) SetText(caption[i], labels[i]);
        Show(caption[i], i < fieldCount);
        Show(input[i], i < fieldCount);
    }
    SetText(btnApply, action);
    Show(btnApply, !action.empty());
    Show(btnBack, false);
    Show(btnDelete, false);
}

void setupNav() {
    Role role = user().GetUserRole();
    vector<wstring> names;
    wstring title;
    if (role == ADMIN) {
        title = L"Admin";
        pages = {Page::Students, Page::Teachers,  Page::Subjects,     Page::Sections, Page::Enrollments,
                 Page::Grades,   Page::Faculties, Page::Scholarships, Page::Password};
        names = {L"Students",      L"Teachers",  L"Subjects",     L"Sections", L"Enrollments",
                 L"Grades (view)", L"Faculties", L"Scholarships", L"Password"};
    } else if (role == TEACHER) {
        title = L"Teacher";
        pages = {Page::Profile, Page::Classes, Page::Password};
        names = {L"My profile", L"My classes", L"Password"};
    } else {
        title = L"Student";
        pages = {Page::Profile, Page::Classes, Page::Grades, Page::Password};
        names = {L"My profile", L"My classes", L"My grades", L"Password"};
    }
    SetText(accountLabel, title + L"  /  " + W(user().GetID()));
    for (int i = 0; i < NAV_COUNT; ++i) {
        if (i < static_cast<int>(names.size())) SetText(nav[i], names[i]);
        Show(nav[i], i < static_cast<int>(names.size()));
    }
}

void addChoice(HWND box, const wstring& text) {
    SendMessageW(box, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text.c_str()));
}

void setupTools() {
    searchId.clear();
    SetText(searchField, L"");
    SendMessageW(searchField, EM_SETCUEBANNER, TRUE, (LPARAM)L"Enter ID");
    Show(searchField, canSearch());
    Show(searchButton, canSearch());
    Show(sortBox, canSort());
    Show(filterBox, canFilter());
    SendMessageW(sortBox, CB_RESETCONTENT, 0, 0);
    SendMessageW(filterBox, CB_RESETCONTENT, 0, 0);
    filterIds.clear();
    if (canSort()) {
        addChoice(sortBox, L"Sort: original");
        addChoice(sortBox, L"Initial: A to Z");
        addChoice(sortBox, L"Initial: Z to A");
        if (page == Page::Students) {
            addChoice(sortBox, L"Average: low to high");
            addChoice(sortBox, L"Average: high to low");
        }
        SendMessageW(sortBox, CB_SETCURSEL, 0, 0);
    }
    if (canFilter()) {
        addChoice(filterBox, byFaculty() ? L"All faculties" : L"All sections");
        filterIds.push_back("");
        if (byFaculty()) {
            for (const auto& entry : school.Faculties().GetAll()) filterIds.push_back(entry.first);
        } else {
            for (const auto& entry : school.Sections().GetAll()) filterIds.push_back(entry.first);
        }
        sort(filterIds.begin() + 1, filterIds.end());
        for (size_t i = 1; i < filterIds.size(); ++i) {
            const string& id = filterIds[i];
            addChoice(filterBox, byFaculty() ? facultyText(id) : W(id));
        }
        SendMessageW(filterBox, CB_SETCURSEL, 0, 0);
    }
}

string selectedFilter() {
    int i = static_cast<int>(SendMessageW(filterBox, CB_GETCURSEL, 0, 0));
    if (i < 0 || i >= static_cast<int>(filterIds.size())) return "";
    return filterIds[i];
}

ListOrder selectedOrder() {
    switch (SendMessageW(sortBox, CB_GETCURSEL, 0, 0)) {
        case 1:
            return ListOrder::NameAsc;
        case 2:
            return ListOrder::NameDesc;
        case 3:
            return ListOrder::ScoreAsc;
        case 4:
            return ListOrder::ScoreDesc;
        default:
            return ListOrder::Original;
    }
}

// CAC TRANG HIEN THI
void showProfile() {
    string id = user().GetID();
    SetText(headline, L"Personal profile");
    col(L"ID", 90);
    col(L"Full name", 180);
    col(L"Date of birth", 118);
    col(L"Email", 220);
    if (user().GetUserRole() == STUDENT) {
        const Student* s = school.Students().FindByID(id);
        col(L"Faculty", 180);
        row({W(id), W(s->GetFullName()), W(s->GetDateOfBirth().to_string()), W(s->GetEmail()),
             facultyText(s->GetFacultyID())},
            id);
        info(L"Your profile is read-only.");
    } else {
        const Teacher* t = school.Teachers().FindByID(id);
        row({W(id), W(t->GetFullName()), W(t->GetDateOfBirth().to_string()), W(t->GetEmail())}, id);
        configure({L"Full name", L"Email"}, L"Update my profile");
        put(0, t->GetFullName());
        put(1, t->GetEmail());
    }
}

void showClasses() {
    SetText(headline, L"Course sections");
    info(L"Your registered course sections.");
    col(L"Section", 100);
    col(L"Subject", 235);
    col(L"Credits", 80);
    col(L"Teacher", 185);
    col(L"Students", 95);
    for (const CourseSection* c : school.GetVisibleSections()) {
        const Subject* s = school.Subjects().FindByID(c->GetSubjectId());
        const Teacher* t = school.Teachers().FindByID(c->GetTeacherId());
        row({W(c->GetID()), W(s->GetSubjectName()), to_wstring(s->GetCredits()), W(t->GetFullName()),
             to_wstring(c->GetStudentNumber())},
            c->GetID());
    }
    if (user().GetUserRole() == TEACHER) {
        configure({}, L"View students");
        info(L"Select a class and click View students, or double-click the row.");
    }
}

void showGrades() {
    Role r = user().GetUserRole();
    string section = r == TEACHER ? activeClass : selectedFilter();
    SetText(headline, r == TEACHER ? L"Grades  /  " + W(section) : L"Grades");
    if (r != STUDENT) {
        col(L"ID", 78);
        col(L"Student", 160);
    }
    if (r != TEACHER) {
        col(L"Section", 85);
        col(L"Subject", 170);
    }
    if (r == STUDENT) col(L"Credits", 85);
    col(L"Attendance", 105);
    col(L"Midterm", 85);
    col(L"Final", 65);
    col(L"Total", 65);
    for (const Enrollment* e : school.GetVisibleEnrollments(section)) {
        vector<wstring> cells;
        if (r != STUDENT) {
            const Student* s = school.Students().FindByID(e->GetStudentId());
            cells.push_back(W(s->GetID()));
            cells.push_back(W(s->GetFullName()));
        }
        if (r != TEACHER) {
            const CourseSection* c = school.Sections().FindByID(e->GetCourseSectionId());
            const Subject* s = school.Subjects().FindByID(c->GetSubjectId());
            cells.push_back(W(c->GetID()));
            cells.push_back(W(s->GetSubjectName()));
            if (r == STUDENT) cells.push_back(to_wstring(s->GetCredits()));
        }
        const Grade& g = e->GetScore();
        cells.push_back(FormatScore(g.GetAttendance()));
        cells.push_back(FormatScore(g.GetMidterm()));
        cells.push_back(FormatScore(g.GetFinal()));
        cells.push_back(FormatScore(g.GetTotal()));
        row(cells, e->GetID());
    }
    if (r == TEACHER) {
        configure({L"Attendance (0-10)", L"Midterm (0-10)", L"Final (0-10)"}, L"Save grades");
        Show(btnBack, true);
        info(L"Select a student before entering scores.");
    } else
        info(L"Grades are read-only.");
}

void personFields(bool editing) {
    bool student = page == Page::Students;
    vector<wstring> labels = {student ? L"Student ID (SVxxx)" : L"Teacher ID (GVxxx)",
                              L"Full name",
                              L"Day",
                              L"Month",
                              L"Year",
                              L"Email"};
    if (student) labels.push_back(L"Faculty ID (KHxx)");
    int pass = static_cast<int>(labels.size());
    if (!editing) {
        labels.push_back(L"Initial password");
        labels.push_back(L"Confirm password");
    }
    configure(labels, editing ? L"Save changes" : (student ? L"Add student" : L"Add teacher"), pass);
}

void showStudents() {
    SetText(headline, L"Manage students");
    col(L"Student ID", 99);
    col(L"Full name", 158);
    col(L"Date of birth", 116);
    col(L"Email", 205);
    col(L"Faculty", 166);
    col(L"Average", 81);
    for (const StudentResult& r : school.ListStudents(searchId, selectedFilter(), selectedOrder())) {
        const Student* s = r.student;
        row({W(s->GetID()), W(s->GetFullName()), W(s->GetDateOfBirth().to_string()), W(s->GetEmail()),
             facultyText(s->GetFacultyID()), r.credits ? FormatScore(r.average) : L"N/A"},
            s->GetID());
    }
    personFields(false);
}

void showTeachers() {
    SetText(headline, L"Manage teachers");
    col(L"Teacher ID", 115);
    col(L"Full name", 205);
    col(L"Date of birth", 130);
    col(L"Email", 290);
    for (const Teacher* t : school.ListTeachers(searchId, selectedOrder()))
        row({W(t->GetID()), W(t->GetFullName()), W(t->GetDateOfBirth().to_string()), W(t->GetEmail())},
            t->GetID());
    personFields(false);
}

void showSubjects() {
    SetText(headline, L"Manage subjects");
    col(L"Subject ID", 150);
    col(L"Subject name", 370);
    col(L"Credits", 100);
    for (const Subject* s : school.ListSubjects(searchId))
        row({W(s->GetID()), W(s->GetSubjectName()), to_wstring(s->GetCredits())}, s->GetID());
    configure({L"Subject ID (MHxxx)", L"Subject name", L"Credits"}, L"Add subject");
}

void showSections() {
    SetText(headline, L"Manage sections");
    col(L"Section", 110);
    col(L"Subject", 125);
    col(L"Teacher", 250);
    col(L"Capacity", 100);
    col(L"Current", 90);
    for (const CourseSection* c : school.ListSections(searchId)) {
        const Teacher* t = school.Teachers().FindByID(c->GetTeacherId());
        row({W(c->GetID()), W(c->GetSubjectId()), W(t->GetID() + " - " + t->GetFullName()),
             to_wstring(c->GetMaxStudents()), to_wstring(c->GetStudentNumber())},
            c->GetID());
    }
    configure({L"Section ID (LHPxxx)", L"Subject ID", L"Teacher ID", L"Capacity"}, L"Add section");
}

void showEnrollments() {
    SetText(headline, L"Manage enrollments");
    col(L"Enrollment", 120);
    col(L"Student", 110);
    col(L"Section", 110);
    col(L"Date", 150);
    for (const Enrollment* e : school.ListEnrollments(searchId, selectedFilter()))
        row({W(e->GetID()), W(e->GetStudentId()), W(e->GetCourseSectionId()),
             W(e->GetEnrollmentDate().to_string())},
            e->GetID());
    configure({L"Enrollment ID (DKxxx)", L"Student ID", L"Section ID", L"Day", L"Month", L"Year"},
              L"Register student");
    info(L"Select a registration to cancel it. Only the assigned teacher can edit grades.");
}

void showFaculties() {
    SetText(headline, L"Manage faculties");
    col(L"Faculty ID", 125);
    col(L"Faculty name", 360);
    col(L"Students", 100);
    unordered_map<string, int> counts;
    for (const auto& entry : school.Students().GetAll()) ++counts[entry.second->GetFacultyID()];
    for (const auto& entry : school.Faculties().GetAll()) {
        const Faculty* f = entry.second;
        row({W(entry.first), W(f->GetFacultyName()), to_wstring(counts[entry.first])}, entry.first);
    }
    configure({L"Faculty ID (KHxx)", L"Faculty name"}, L"Add faculty");
}

void showScholarships() {
    SetText(headline, L"Scholarship candidates");
    col(L"Faculty", 195);
    col(L"Rank", 65);
    col(L"Student ID", 105);
    col(L"Full name", 185);
    col(L"Credits", 80);
    col(L"Average", 90);
    string selected = selectedFilter();
    for (const string& id : filterIds) {
        if (id.empty() || (!selected.empty() && id != selected)) continue;
        int rank = 0;
        for (const StudentResult& r : school.GetScholarshipCandidates(id)) {
            row({facultyText(id), to_wstring(++rank), W(r.student->GetID()), W(r.student->GetFullName()),
                 to_wstring(r.credits), FormatScore(r.average)},
                r.student->GetID());
        }
    }
    info(L"Top 5 per faculty by weighted average. Minimum credits: " +
         to_wstring(SchoolService::MIN_SCHOLARSHIP_CREDITS) + L".");
}

void showPassword() {
    SetText(headline, L"Change password");
    configure({L"Current password", L"New password", L"Confirm new password"}, L"Save password", 0);
    info(L"Changing your own password for " + W(user().GetID()) + L".");
}

// Ve lai bang tu du lieu moi. Chi xoa tieu chi khi chuyen trang hoac Refresh.
void drawPage() {
    drawing = true;
    SendMessageW(list, WM_SETREDRAW, FALSE, 0);
    editingId.clear();
    ClearListView(list);
    widths.clear();
    rowIds.clear();
    configure({}, L"");
    info(L"Select a row to edit, or fill the form to add a new record.");
    try {
        switch (page) {
            case Page::Profile:
                showProfile();
                break;
            case Page::Classes:
                showClasses();
                break;
            case Page::Grades:
                showGrades();
                break;
            case Page::Students:
                showStudents();
                break;
            case Page::Teachers:
                showTeachers();
                break;
            case Page::Subjects:
                showSubjects();
                break;
            case Page::Sections:
                showSections();
                break;
            case Page::Enrollments:
                showEnrollments();
                break;
            case Page::Faculties:
                showFaculties();
                break;
            case Page::Scholarships:
                showScholarships();
                break;
            case Page::Password:
                showPassword();
                break;
            case Page::Login:
                break;
        }
        wstring summary = L"Results: " + to_wstring(rowIds.size());
        if (user().GetUserRole() == STUDENT && (page == Page::Classes || page == Page::Grades))
            summary += L"      Total registered credits: " + to_wstring(school.MyCredits());
        SetText(countLabel, summary);
        if (rowIds.empty() && page != Page::Password)
            info(searchId.empty() ? L"No records for this selection."
                                  : L"No matching ID in this selection.");
    } catch (...) {
        drawing = false;
        SendMessageW(list, WM_SETREDRAW, TRUE, 0);
        throw;
    }
    drawing = false;
    SendMessageW(list, WM_SETREDRAW, TRUE, 0);
    Show(list, page != Page::Password);
    Show(countLabel, page != Page::Password);
    layout();
}

void enter(Page next) {
    page = next;
    if (page != Page::Grades) activeClass.clear();
    setupTools();
    drawPage();
}

void logout() {
    school.Logout();
    page = Page::Login;
    editingId.clear();
    activeClass.clear();
    searchId.clear();
    pages.clear();
    rowIds.clear();
    widths.clear();
    filterIds.clear();
    ClearListView(list);
    for (HWND h : nav) Show(h, false);
    for (HWND h : {btnLogout, btnRefresh, searchField, searchButton, filterBox, sortBox, list,
                   countLabel, accountLabel})
        Show(h, false);
    SetText(searchField, L"");
    SetText(headline, L"Student Management");
    configure({L"Username", L"Password"}, L"", 1);
    Show(btnLogin, true);
    info(L"Sign in with your student, teacher or admin account.");
    layout();
    SetFocus(input[0]);
}

void login() {
    if (page != Page::Login) return;
    school.Login(val(0), val(1));
    Show(btnLogin, false);
    setupNav();
    Show(btnRefresh, true);
    Show(btnLogout, true);
    Show(accountLabel, true);
    enter(pages.front());
    SetFocus(nav[0]);
}

void openClass() {
    if (page != Page::Classes || user().GetUserRole() != TEACHER) return;
    string id = picked();
    if (id.empty()) throw runtime_error("Select a class first");
    school.CheckTeachesSection(id);
    activeClass = id;
    enter(Page::Grades);
}

void fillPerson(const string& name, const Date& date, const string& email) {
    personFields(true);
    put(1, name);
    putNumber(2, date.getDay());
    putNumber(3, date.getMonth());
    putNumber(4, date.getYear());
    put(5, email);
}

void selectRow() {
    string id = picked();
    if (id.empty()) return;
    if (page == Page::Grades && user().GetUserRole() == TEACHER) {
        const Enrollment* e = school.GetEnrollmentForGrading(activeClass, id);
        const Grade& g = e->GetScore();
        SetText(input[0], FormatScore(g.GetAttendance()));
        SetText(input[1], FormatScore(g.GetMidterm()));
        SetText(input[2], FormatScore(g.GetFinal()));
        info(L"Editing grades for " + W(e->GetStudentId()));
        return;
    }
    if (user().GetUserRole() != ADMIN || (!canSearch() && page != Page::Faculties)) return;
    editingId = id;
    if (page == Page::Students) {
        const Student* s = school.Students().FindByID(id);
        fillPerson(s->GetFullName(), s->GetDateOfBirth(), s->GetEmail());
        put(6, s->GetFacultyID());
    } else if (page == Page::Teachers) {
        const Teacher* t = school.Teachers().FindByID(id);
        fillPerson(t->GetFullName(), t->GetDateOfBirth(), t->GetEmail());
    } else if (page == Page::Subjects) {
        const Subject* s = school.Subjects().FindByID(id);
        put(1, s->GetSubjectName());
        putNumber(2, s->GetCredits());
    } else if (page == Page::Faculties) {
        put(1, school.Faculties().FindByID(id)->GetFacultyName());
    } else if (page == Page::Sections) {
        const CourseSection* c = school.Sections().FindByID(id);
        put(1, c->GetSubjectId());
        put(2, c->GetTeacherId());
        putNumber(3, c->GetMaxStudents());
        SendMessageW(input[1], EM_SETREADONLY, c->GetStudentNumber() > 0, 0);
    } else if (page == Page::Enrollments) {
        configure({}, L"");
    }
    if (page != Page::Enrollments) {
        put(0, id);
        SendMessageW(input[0], EM_SETREADONLY, TRUE, 0);
        SetText(btnApply, L"Save changes");
    }
    SetText(btnDelete, page == Page::Enrollments ? L"Cancel enrollment" : L"Delete");
    Show(btnDelete, page != Page::Faculties);
    Show(btnBack, true);
    info(L"Selected: " + W(id) + L". Use Back to return to the add form.");
    layout();
}

void deleteSelected() {
    if (user().GetUserRole() != ADMIN || editingId.empty() || picked() != editingId)
        throw runtime_error("Select a row first");
    wstring message = L"Delete " + W(editingId) + L"?";
    if (page == Page::Students || page == Page::Teachers)
        message += L"\nThe linked account will also be deleted.";
    if (page == Page::Enrollments) message = L"Cancel " + W(editingId) + L" and remove its grades?";
    int answer = MessageBoxW(wnd, message.c_str(), L"Confirm deletion",
                             MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
    if (answer != IDYES) return;
    switch (page) {
        case Page::Students:
            school.DeleteStudent(editingId);
            break;
        case Page::Teachers:
            school.DeleteTeacher(editingId);
            break;
        case Page::Subjects:
            school.DeleteSubject(editingId);
            break;
        case Page::Sections:
            school.DeleteSection(editingId);
            break;
        case Page::Enrollments:
            school.CancelEnrollment(editingId);
            break;
        default:
            throw runtime_error("Operation not allowed");
    }
    enter(page);
    info(L"Deleted successfully.");
}

void saveAdmin() {
    bool edit = !editingId.empty();
    if (edit && picked() != editingId) throw runtime_error("Select a row first");
    string id = edit ? editingId : val(0);
    switch (page) {
        case Page::Students:
            if (edit)
                school.UpdateStudent(id, val(1), number(2), number(3), number(4), val(5), val(6));
            else
                school.AddStudent(id, val(1), number(2), number(3), number(4), val(5), val(6), val(7),
                                  val(8));
            break;
        case Page::Teachers:
            if (edit)
                school.UpdateTeacher(id, val(1), number(2), number(3), number(4), val(5));
            else
                school.AddTeacher(id, val(1), number(2), number(3), number(4), val(5), val(6), val(7));
            break;
        case Page::Subjects:
            if (edit)
                school.UpdateSubject(id, val(1), number(2));
            else
                school.AddSubject(id, val(1), number(2));
            break;
        case Page::Sections:
            if (edit)
                school.UpdateSection(id, val(1), val(2), number(3));
            else
                school.AddSection(id, val(1), val(2), number(3));
            break;
        case Page::Faculties:
            if (edit)
                school.UpdateFaculty(id, val(1));
            else
                school.AddFaculty(id, val(1));
            break;
        case Page::Enrollments:
            if (edit) throw runtime_error("Use Back before registering a new student");
            school.RegisterEnrollment(id, val(1), val(2), number(3), number(4), number(5));
            break;
        default:
            throw runtime_error("Operation not allowed");
    }
}

void saveForm() {
    if (page == Page::Password) {
        school.ChangePassword(val(0), val(1), val(2));
    } else if (user().GetUserRole() == ADMIN) {
        saveAdmin();
    } else if (page == Page::Classes) {
        openClass();
        return;
    } else if (page == Page::Profile) {
        school.UpdateMyTeacherProfile(val(0), val(1));
    } else if (page == Page::Grades && user().GetUserRole() == TEACHER) {
        string id = picked();
        if (id.empty()) throw runtime_error("Select a student first");
        school.UpdateGrade(activeClass, id, ParseScore(val(0)), ParseScore(val(1)), ParseScore(val(2)));
    } else
        throw runtime_error("Operation not allowed");
    enter(page);
    info(page == Page::Password ? L"Password changed successfully." : L"Saved successfully.");
}

// TAO CONTROL VA XU LY SU KIEN
HWND make(const wchar_t* cls, const wchar_t* text, int id, DWORD style = 0) {
    return MakeControl(wnd, regular, cls, text, 0, 0, 1, 1, id, style);
}

HWND button(const wchar_t* name, int id) {
    return make(L"BUTTON", name, id, WS_TABSTOP | BS_PUSHBUTTON);
}

void createControls() {
    regular = CreateFontW(-px(16), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY,
                          0, L"Segoe UI");
    strong = CreateFontW(-px(25), 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0,
                         L"Segoe UI");
    background = CreateSolidBrush(RGB(245, 248, 252));
    sidebar = CreateSolidBrush(RGB(218, 229, 242));
    headline = make(L"STATIC", L"", 0);
    SendMessageW(headline, WM_SETFONT, (WPARAM)strong, TRUE);
    note = make(L"STATIC", L"", 0);
    accountLabel = make(L"STATIC", L"", 0, SS_RIGHT);
    countLabel = make(L"STATIC", L"", 0);
    passwordHint = make(L"STATIC", W(SchoolService::PasswordRules()).c_str(), 0, SS_NOPREFIX);
    for (int i = 0; i < NAV_COUNT; ++i) nav[i] = button(L"", NAV + i);
    btnLogout = button(L"Logout", LOGOUT_BUTTON);
    searchField = make(L"EDIT", L"", FIELD + FIELD_COUNT, WS_TABSTOP | WS_BORDER | ES_AUTOHSCROLL);
    searchButton = button(L"Search ID", SEARCH);
    DWORD combo = WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST;
    filterBox = make(L"COMBOBOX", L"", FILTER_BOX, combo);
    sortBox = make(L"COMBOBOX", L"", SORT_BOX, combo);
    list = make(WC_LISTVIEWW, L"", TABLE,
                WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_BORDER);
    ListView_SetExtendedListViewStyle(list,
                                      LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
    for (int i = 0; i < FIELD_COUNT; ++i) {
        caption[i] = make(L"STATIC", L"", 0);
        input[i] = make(L"EDIT", L"", FIELD + i, WS_TABSTOP | ES_AUTOHSCROLL | WS_BORDER);
    }
    btnApply = button(L"Save", APPLY);
    btnBack = button(L"Back", BACK);
    btnDelete = button(L"Delete", REMOVE_ROW);
    btnRefresh = button(L"Refresh", REFRESH);
    btnLogin = button(L"Login", LOGIN_BUTTON);
}

void command(int id, int event) {
    if (id == LOGIN_BUTTON) {
        login();
        return;
    }
    if (!school.CurrentUser()) return;
    if (id >= NAV && id < NAV + static_cast<int>(pages.size())) {
        enter(pages[id - NAV]);
    } else if (id == LOGOUT_BUTTON)
        logout();
    else if (id == REFRESH)
        enter(page);
    else if (id == SEARCH && canSearch()) {
        searchId = U(ReadText(searchField));
        drawPage();
    } else if ((id == FILTER_BOX || id == SORT_BOX) && event == CBN_SELCHANGE)
        drawPage();
    else if (id == REMOVE_ROW)
        deleteSelected();
    else if (id == APPLY)
        saveForm();
    else if (id == BACK) {
        if (page == Page::Grades && user().GetUserRole() == TEACHER)
            enter(Page::Classes);
        else
            drawPage();
    }
}

void notify(const NMHDR* hdr) {
    if (!hdr || hdr->idFrom != TABLE || drawing || !school.CurrentUser()) return;
    if (hdr->code == NM_DBLCLK) openClass();
    if (hdr->code == LVN_ITEMCHANGED) {
        const auto* change = reinterpret_cast<const NMLISTVIEW*>(hdr);
        if ((change->uChanged & LVIF_STATE) && (change->uNewState & LVIS_SELECTED) &&
            !(change->uOldState & LVIS_SELECTED))
            selectRow();
    }
}

LRESULT CALLBACK windowProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    try {
        switch (msg) {
            case WM_CREATE:
                wnd = h;
                createControls();
                logout();
                school.Load("data");
                return 0;
            case WM_GETMINMAXINFO: {
                auto* sizes = reinterpret_cast<MINMAXINFO*>(lp);
                sizes->ptMinTrackSize.x = px(1010);
                sizes->ptMinTrackSize.y = px(620);
                return 0;
            }
            case WM_SIZE:
                if (wp != SIZE_MINIMIZED) layout();
                return 0;
            case WM_COMMAND:
                command(LOWORD(wp), HIWORD(wp));
                return 0;
            case WM_NOTIFY:
                notify(reinterpret_cast<const NMHDR*>(lp));
                return 0;
            case WM_ERASEBKGND: {
                RECT rc;
                GetClientRect(h, &rc);
                FillRect((HDC)wp, &rc, background);
                if (page != Page::Login) {
                    rc.right = px(192);
                    FillRect((HDC)wp, &rc, sidebar);
                }
                return 1;
            }
            case WM_CTLCOLORSTATIC:
                SetBkMode((HDC)wp, TRANSPARENT);
                SetTextColor((HDC)wp, RGB(25, 55, 85));
                return (LRESULT)background;
            case WM_DESTROY:
                DeleteObject(regular);
                DeleteObject(strong);
                DeleteObject(background);
                DeleteObject(sidebar);
                PostQuitMessage(0);
                return 0;
        }
    } catch (const exception& ex) {
        error(ex.what());
        if (msg == WM_CREATE) return -1;
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}
} // namespace

int RunApplication(HINSTANCE instance, int showCommand) {
    // Lay DPI truoc khi tao cua so. Gioi han ti le neu man hinh qua nho.
    SetProcessDPIAware();
    RECT screen{};
    if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &screen, 0)) {
        screen.right = GetSystemMetrics(SM_CXSCREEN);
        screen.bottom = GetSystemMetrics(SM_CYSCREEN);
    }
    HDC dc = GetDC(nullptr);
    if (dc) {
        uiDpi = GetDeviceCaps(dc, LOGPIXELSX);
        ReleaseDC(nullptr, dc);
    }
    int maxX = (screen.right - screen.left) * 96 / 1010;
    int maxY = (screen.bottom - screen.top) * 96 / 620;
    uiDpi = std::max(96, std::min(uiDpi, std::min(maxX, maxY)));

    INITCOMMONCONTROLSEX cc{sizeof(cc), ICC_LISTVIEW_CLASSES};
    InitCommonControlsEx(&cc);
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.hInstance = instance;
    wc.lpfnWndProc = windowProc;
    wc.lpszClassName = L"SMS2026Desktop";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    if (!RegisterClassExW(&wc)) return 1;
    int w = std::min(px(1220), int(screen.right - screen.left));
    int h = std::min(px(800), int(screen.bottom - screen.top));
    HWND hWnd =
        CreateWindowExW(0, wc.lpszClassName, L"Student Management System",
                        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, (screen.left + screen.right - w) / 2,
                        (screen.top + screen.bottom - h) / 2, w, h, nullptr, nullptr, instance, nullptr);
    if (!hWnd) return 1;
    ShowWindow(hWnd, showCommand);
    UpdateWindow(hWnd);
    SetFocus(input[0]);
    MSG m{};
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        if (m.message == WM_KEYDOWN && m.wParam == VK_RETURN) {
            if (page == Page::Login) {
                SendMessageW(hWnd, WM_COMMAND, LOGIN_BUTTON, 0);
                continue;
            }
            if (m.hwnd == searchField) {
                SendMessageW(hWnd, WM_COMMAND, SEARCH, 0);
                continue;
            }
        }
        if (m.message == WM_KEYDOWN && m.wParam == VK_TAB) {
            SetFocus(GetNextDlgTabItem(hWnd, GetFocus(), GetKeyState(VK_SHIFT) < 0));
            continue;
        }
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    return static_cast<int>(m.wParam);
}
