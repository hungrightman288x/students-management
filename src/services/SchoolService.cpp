#include "services/SchoolService.h"
#include "ds/MinHeap.h"
#include "ds/MergeSort.h"
#include "ds/CountingSort.h"

#include <algorithm>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <utility>
using namespace std;

// =====================================================
// KIEM TRA CHUNG
// =====================================================

void SchoolService::RequireLoaded() const {
    if (!IsLoaded()) {
        throw runtime_error("Data was not loaded");
    }
}

void SchoolService::RequireRole(Role role) const {
    RequireLoaded();
    if (current == nullptr) {
        throw runtime_error("Login required");
    }
    if (current->GetUserRole() != role) {
        throw runtime_error("Operation not allowed");
    }
}

// Truong luu xuong file khong duoc rong va khong duoc chua ky tu phan cach.
void SchoolService::CheckField(const string& value) {
    if (value.find_first_not_of(" \t") == string::npos || value.find_first_of("|\r\n") != string::npos) {
        throw invalid_argument("Empty field or invalid separator");
    }
}

// =====================================================
// NAP DU LIEU
// =====================================================

void SchoolService::Load(const string& dataDir) {
    current = nullptr;
    accounts.reset();

    // Thu tu nap theo phu thuoc: khoa -> sinh vien; mon + giao vien -> lop; sinh vien + lop -> dang ky.
    faculties = make_unique<FacultyManager>(dataDir + "/faculty.txt");
    students = make_unique<StudentManager>(dataDir + "/students.txt", *faculties);
    teachers = make_unique<TeacherManager>(dataDir + "/teachers.txt");
    subjects = make_unique<SubjectManager>(dataDir + "/subjects.txt");
    sections = make_unique<CourseSectionManager>(dataDir + "/course_sections.txt", *subjects, *teachers);
    enrollments = make_unique<EnrollmentManager>(dataDir + "/enrollments.txt", *students, *sections);
    accounts = make_unique<AccountManager>(dataDir + "/accounts.txt");
}

bool SchoolService::IsLoaded() const {
    return accounts != nullptr;
}

// =====================================================
// DANG NHAP
// =====================================================

const Account* SchoolService::Login(const string& username, const string& password) {
    RequireLoaded();

    current = nullptr;
    Account* account = accounts->Login(username, password);

    if (account == nullptr) {
        throw runtime_error("Wrong username or password");
    }
    if (account->GetUserRole() == STUDENT && !students->FindByID(account->GetID())) {
        throw runtime_error("Student account has no profile");
    }
    if (account->GetUserRole() == TEACHER && !teachers->FindByID(account->GetID())) {
        throw runtime_error("Teacher account has no profile");
    }

    current = account;
    return current;
}

void SchoolService::Logout() {
    current = nullptr;
}

const Account* SchoolService::CurrentUser() const {
    return current;
}

// =====================================================
// DOC DU LIEU
// =====================================================

const FacultyManager& SchoolService::Faculties() const {
    RequireLoaded();
    return *faculties;
}
const StudentManager& SchoolService::Students() const {
    RequireLoaded();
    return *students;
}
const TeacherManager& SchoolService::Teachers() const {
    RequireLoaded();
    return *teachers;
}
const SubjectManager& SchoolService::Subjects() const {
    RequireLoaded();
    return *subjects;
}
const CourseSectionManager& SchoolService::Sections() const {
    RequireLoaded();
    return *sections;
}
const EnrollmentManager& SchoolService::Enrollments() const {
    RequireLoaded();
    return *enrollments;
}

bool SchoolService::IsStudentInSection(const string& studentId, const string& sectionId) const {
    RequireLoaded();

    for (const auto& kv : enrollments->GetAll()) {
        const Enrollment* e = kv.second;
        if (e->GetStudentId() == studentId && e->GetCourseSectionId() == sectionId) {
            return true;
        }
    }
    return false;
}

// =====================================================
// DU LIEU DUOC PHEP XEM THEO VAI TRO
// =====================================================

template <typename T> static void SortById(vector<const T*>& items) {
    sort(items.begin(), items.end(), [](const T* a, const T* b) { return a->GetID() < b->GetID(); });
}

vector<const CourseSection*> SchoolService::GetVisibleSections() const {
    RequireLoaded();
    if (current == nullptr) {
        throw runtime_error("Login required");
    }

    const Role role = current->GetUserRole();
    const string& me = current->GetID();

    // Sinh vien: gom ma cac lop da dang ky trong mot lan duyet.
    unordered_set<string> mySections;
    if (role == STUDENT) {
        for (const auto& kv : enrollments->GetAll()) {
            if (kv.second->GetStudentId() == me) {
                mySections.insert(kv.second->GetCourseSectionId());
            }
        }
    }

    vector<const CourseSection*> result;

    for (const auto& kv : sections->GetAll()) {
        const CourseSection* c = kv.second;

        if (role == TEACHER && c->GetTeacherId() != me) continue;
        if (role == STUDENT && mySections.count(c->GetID()) == 0) continue;

        result.push_back(c);
    }

    SortById(result);
    return result;
}

vector<const Enrollment*> SchoolService::GetVisibleEnrollments(const string& sectionId) const {
    RequireLoaded();
    if (current == nullptr) {
        throw runtime_error("Login required");
    }

    const Role role = current->GetUserRole();
    const string& me = current->GetID();

    if (role == TEACHER) {
        if (sectionId.empty()) {
            throw runtime_error("Please select a class first");
        }
        CheckTeachesSection(sectionId);
    }

    vector<const Enrollment*> result;

    for (const auto& kv : enrollments->GetAll()) {
        const Enrollment* e = kv.second;

        if (!sections->FindByID(e->GetCourseSectionId())) continue;
        if (!sectionId.empty() && e->GetCourseSectionId() != sectionId) continue;
        if (role == STUDENT && e->GetStudentId() != me) continue;

        result.push_back(e);
    }

    SortById(result);
    return result;
}

// =====================================================
// GIAO VIEN
// =====================================================

void SchoolService::CheckTeachesSection(const string& sectionId) const {
    RequireRole(TEACHER);

    const CourseSection* c = sections->FindByID(sectionId);

    if (c == nullptr || c->GetTeacherId() != current->GetID()) {
        throw runtime_error("You do not teach this class");
    }
}

// Giao vien dang nhap phai day lop sectionId, va dang ky phai thuoc dung lop do.
Enrollment* SchoolService::FindGradableEnrollment(const string& sectionId,
                                                  const string& enrollmentId) const {
    CheckTeachesSection(sectionId);

    Enrollment* e = enrollments->FindByID(enrollmentId);
    if (e == nullptr) {
        throw runtime_error("Enrollment missing");
    }
    if (e->GetCourseSectionId() != sectionId) {
        throw runtime_error("You do not teach this class");
    }
    return e;
}

const Enrollment* SchoolService::GetEnrollmentForGrading(const string& sectionId,
                                                         const string& enrollmentId) const {
    return FindGradableEnrollment(sectionId, enrollmentId);
}

void SchoolService::UpdateGrade(const string& sectionId, const string& enrollmentId, float attendance,
                                float midterm, float final) {
    Enrollment* e = FindGradableEnrollment(sectionId, enrollmentId);

    // Tao Grade moi truoc: neu mot diem sai thi throw, diem cu chua bi dong vao.
    Grade updated(attendance, midterm, final);
    Grade previous = e->GetScore();

    e->GetScore() = updated;

    try {
        SaveChanges(*enrollments);
    } catch (...) {
        e->GetScore() = previous;
        throw;
    }
}

// =====================================================
// ADMIN - SINH VIEN, GIAO VIEN
// =====================================================

// Them item vao manager roi ghi file. Ghi file loi thi go item ra khoi bo nho
// (Remove cung delete item) de bo nho va file van giong nhau, roi nem lai loi.
template <typename T, typename M>
static void AddAndSave(M& manager, unique_ptr<T> item, const char* duplicateMessage) {
    T* added = item.get();

    if (!manager.Add(added)) {
        throw runtime_error(duplicateMessage);
    }
    item.release(); // tu day manager so huu item

    try {
        SaveChanges(manager);
    } catch (...) {
        manager.Remove(added);
        throw;
    }
}

// Cap nhat tai dia chi cu. Ghi that bai thi tra lai gia tri cu.
template <typename M, typename T> static void UpdateAndSave(M& manager, const T& item) {
    T* target = manager.FindByID(item.GetID());
    if (!target) throw runtime_error("Record not found");
    T old = *target;
    try {
        manager.Update(item);
        SaveChanges(manager);
    } catch (...) {
        *target = old;
        throw;
    }
}

template <typename T, typename M> static void DeleteAndSave(M& manager, const string& id) {
    unique_ptr<T> removed(manager.Detach(id));
    if (!removed) throw runtime_error("Record not found");
    try {
        SaveChanges(manager);
    } catch (...) {
        manager.Add(removed.release());
        throw;
    }
}

// Dung cung mot danh sach ky tu cho huong dan va kiem tra.
static const string SPECIAL = "!@#$%^&*()-_=+[]{};:,.?/";

string SchoolService::PasswordRules() {
    return "Password: 8-64 characters, no spaces. At least 1 uppercase (A-Z), "
           "1 lowercase (a-z), 1 digit (0-9) and 1 symbol from: " +
           SPECIAL;
}

// Chi kiem tra khi tao hoac doi mat khau. Tai khoan cu van dang nhap duoc.
void SchoolService::CheckPasswordInput(const string& password, const string& confirm) const {
    if (password != confirm) throw invalid_argument("New passwords do not match.");
    if (password.size() < 8 || password.size() > 64)
        throw invalid_argument("Use 8-64 characters for the new password.");

    bool upper = false, lower = false, digit = false, symbol = false;
    for (char c : password) {
        if (c >= 'A' && c <= 'Z')
            upper = true;
        else if (c >= 'a' && c <= 'z')
            lower = true;
        else if (c >= '0' && c <= '9')
            digit = true;
        else if (SPECIAL.find(c) != string::npos)
            symbol = true;
        else
            throw invalid_argument("Invalid character. " + PasswordRules());
    }
    if (!upper) throw invalid_argument("Add at least one uppercase letter (A-Z).");
    if (!lower) throw invalid_argument("Add at least one lowercase letter (a-z).");
    if (!digit) throw invalid_argument("Add at least one digit (0-9).");
    if (!symbol) throw invalid_argument("Add at least one symbol from: " + SPECIAL);
}

// Ca ba vai tro chi duoc doi mat khau cua chinh tai khoan dang dang nhap.
void SchoolService::ChangePassword(const string& oldPassword, const string& password,
                                   const string& confirm) {
    RequireLoaded();
    if (!current) throw runtime_error("Login required");
    if (!current->CheckPassword(oldPassword)) throw runtime_error("Your current password is incorrect.");
    CheckPasswordInput(password, confirm);
    Account updated = *current;
    updated.ChangePassword(password);
    UpdateAndSave(*accounts, updated);
}

// Ho so va tai khoan dung chung ma. Chi nhan quyen so huu sau khi Add thanh cong.
template <typename M, typename T>
static void AddPerson(M& people, unique_ptr<T> person, AccountManager& accounts, const string& password,
                      Role role) {
    auto login = make_unique<Account>(person->GetID(), password, role);
    if (!people.Add(person.get())) throw runtime_error("Duplicate profile ID");
    T* added = person.release();
    Account* created = nullptr;
    try {
        if (!accounts.Add(login.get())) throw runtime_error("Duplicate username");
        created = login.release();
        SaveChanges(people, accounts);
    } catch (...) {
        if (created) accounts.Remove(created);
        people.Remove(added);
        throw;
    }
}

template <typename T, typename M>
static void DeletePerson(M& people, AccountManager& accounts, const string& id) {
    unique_ptr<T> person(people.Detach(id));
    if (!person) throw runtime_error("Profile missing");
    unique_ptr<Account> login(accounts.Detach(id));
    try {
        SaveChanges(people, accounts);
    } catch (...) {
        people.Add(person.release());
        if (login) accounts.Add(login.release());
        throw;
    }
}

void SchoolService::AddStudent(const string& id, const string& name, int d, int m, int y,
                               const string& email, const string& facultyId, const string& password,
                               const string& confirm) {
    RequireRole(ADMIN);
    CheckField(name);
    CheckField(email);
    CheckPasswordInput(password, confirm);
    if (!faculties->FindByID(facultyId)) throw runtime_error("Faculty not found");
    auto student = make_unique<Student>(id, name, d, m, y, email, facultyId);
    AddPerson(*students, move(student), *accounts, password, STUDENT);
}

void SchoolService::UpdateStudent(const string& id, const string& name, int d, int m, int y,
                                  const string& email, const string& facultyId) {
    RequireRole(ADMIN);
    CheckField(name);
    CheckField(email);
    if (!faculties->FindByID(facultyId)) throw runtime_error("Faculty not found");
    UpdateAndSave(*students, Student(id, name, d, m, y, email, facultyId));
}

void SchoolService::DeleteStudent(const string& id) {
    RequireRole(ADMIN);
    for (const auto& entry : enrollments->GetAll()) {
        if (entry.second->GetStudentId() == id) throw runtime_error("Student has enrollments");
    }
    DeletePerson<Student>(*students, *accounts, id);
}

void SchoolService::AddTeacher(const string& id, const string& name, int d, int m, int y,
                               const string& email, const string& password, const string& confirm) {
    RequireRole(ADMIN);
    CheckField(name);
    CheckField(email);
    CheckPasswordInput(password, confirm);
    auto teacher = make_unique<Teacher>(id, name, d, m, y, email);
    AddPerson(*teachers, move(teacher), *accounts, password, TEACHER);
}

void SchoolService::UpdateTeacher(const string& id, const string& name, int d, int m, int y,
                                  const string& email) {
    RequireRole(ADMIN);
    CheckField(name);
    CheckField(email);
    UpdateAndSave(*teachers, Teacher(id, name, d, m, y, email));
}

void SchoolService::UpdateMyTeacherProfile(const string& name, const string& email) {
    RequireRole(TEACHER);
    string id = current->GetID();
    const Teacher* teacher = teachers->FindByID(id);
    if (!teacher) throw runtime_error("Teacher missing");
    const Date& dob = teacher->GetDateOfBirth();
    CheckField(name);
    CheckField(email);
    UpdateAndSave(*teachers, Teacher(id, name, dob.getDay(), dob.getMonth(), dob.getYear(), email));
}

void SchoolService::DeleteTeacher(const string& id) {
    RequireRole(ADMIN);
    for (const auto& entry : sections->GetAll()) {
        if (entry.second->GetTeacherId() == id) throw runtime_error("Teacher still has classes");
    }
    DeletePerson<Teacher>(*teachers, *accounts, id);
}

void SchoolService::AddFaculty(const string& id, const string& name) {
    RequireRole(ADMIN);
    CheckField(name);
    AddAndSave(*faculties, make_unique<Faculty>(id, name), "Duplicate faculty ID");
}

void SchoolService::UpdateFaculty(const string& id, const string& name) {
    RequireRole(ADMIN);
    CheckField(name);
    UpdateAndSave(*faculties, Faculty(id, name));
}

void SchoolService::UpdateSubject(const string& id, const string& name, int credits) {
    RequireRole(ADMIN);
    CheckField(name);
    UpdateAndSave(*subjects, Subject(id, name, credits));
}

void SchoolService::DeleteSubject(const string& id) {
    RequireRole(ADMIN);
    for (const auto& entry : sections->GetAll()) {
        if (entry.second->GetSubjectId() == id) throw runtime_error("Subject has sections");
    }
    DeleteAndSave<Subject>(*subjects, id);
}

void SchoolService::UpdateSection(const string& id, const string& subject, const string& teacher,
                                  int capacity) {
    RequireRole(ADMIN);
    const CourseSection* old = sections->FindByID(id);
    if (!old || !subjects->FindByID(subject) || !teachers->FindByID(teacher))
        throw runtime_error("Section, subject or teacher missing");
    if (old->GetStudentNumber() > 0 && old->GetSubjectId() != subject)
        throw runtime_error("Cannot change subject after registration");
    UpdateAndSave(*sections, CourseSection(id, subject, teacher, capacity, old->GetStudentNumber()));
}

void SchoolService::DeleteSection(const string& id) {
    RequireRole(ADMIN);
    for (const auto& entry : enrollments->GetAll()) {
        if (entry.second->GetCourseSectionId() == id) throw runtime_error("Section has enrollments");
    }
    DeleteAndSave<CourseSection>(*sections, id);
}

void SchoolService::AddSubject(const string& id, const string& name, int credits) {
    RequireRole(ADMIN);

    CheckField(id);
    CheckField(name);

    AddAndSave(*subjects, make_unique<Subject>(id, name, credits), "Duplicate subject ID");
}

void SchoolService::AddSection(const string& id, const string& subjectId, const string& teacherId,
                               int capacity) {
    RequireRole(ADMIN);

    CheckField(id);
    CheckField(subjectId);
    CheckField(teacherId);

    if (!subjects->FindByID(subjectId) || !teachers->FindByID(teacherId)) {
        throw runtime_error("Subject or teacher missing");
    }

    AddAndSave(*sections, make_unique<CourseSection>(id, subjectId, teacherId, capacity, 0),
               "Duplicate section ID");
}

void SchoolService::RegisterEnrollment(const string& id, const string& studentId,
                                       const string& sectionId, int day, int month, int year) {
    RequireRole(ADMIN);

    CheckField(id);
    CheckField(studentId);
    CheckField(sectionId);

    if (!students->FindByID(studentId)) {
        throw runtime_error("Student missing");
    }

    CourseSection* c = sections->FindByID(sectionId);
    if (c == nullptr) {
        throw runtime_error("Section missing");
    }

    if (IsStudentInSection(studentId, sectionId)) {
        throw runtime_error("Student already registered");
    }

    if (c->GetStudentNumber() >= c->GetMaxStudents()) {
        throw runtime_error("Section is full");
    }

    auto p = make_unique<Enrollment>(id, studentId, sectionId, day, month, year, 0, 0, 0);
    Enrollment* added = p.get();

    if (!enrollments->Add(added)) {
        throw runtime_error("Duplicate enrollment ID");
    }

    p.release();
    c->IncreaseStudentNumber();

    try {
        SaveChanges(*enrollments, *sections);
    } catch (...) {
        enrollments->Remove(added);
        c->DecreaseStudentNumber();
        throw;
    }
}

void SchoolService::CancelEnrollment(const string& id) {
    RequireRole(ADMIN);
    Enrollment* e = enrollments->FindByID(id);
    if (!e) throw runtime_error("Enrollment not found");
    CourseSection* c = sections->FindByID(e->GetCourseSectionId());
    if (!c) throw runtime_error("Section not found");

    c->DecreaseStudentNumber();
    unique_ptr<Enrollment> removed(enrollments->Detach(id));
    try {
        SaveChanges(*enrollments, *sections);
    } catch (...) {
        c->IncreaseStudentNumber();
        enrollments->Add(removed.release());
        throw;
    }
}

// TIM KIEM, LOC VA SAP XEP
// Tim mot ID bang bang bam. Chi duyet ca map khi khong nhap ID.
template <typename T> static vector<const T*> FindRows(const Manager<T>& manager, const string& id) {
    vector<const T*> rows;
    if (!id.empty()) {
        const T* item = manager.FindByID(id);
        if (item) rows.push_back(item);
    } else {
        for (const auto& entry : manager.GetAll()) rows.push_back(entry.second);
    }
    return rows;
}

static string StudentName(const StudentResult& row) {
    return row.student->GetFullName();
}
static string TeacherName(const Teacher* const& teacher) {
    return teacher->GetFullName();
}

// Khong co tin chi thi luon xep cuoi, ke ca khi sap xep tang dan.
static bool ScoreAscending(const StudentResult& a, const StudentResult& b) {
    if (a.credits == 0 || b.credits == 0) return a.credits > 0 && b.credits == 0;
    return a.average < b.average;
}

static bool ScoreDescending(const StudentResult& a, const StudentResult& b) {
    if (a.credits == 0 || b.credits == 0) return a.credits > 0 && b.credits == 0;
    return a.average > b.average;
}

vector<StudentResult> SchoolService::ListStudents(const string& id, const string& faculty,
                                                  ListOrder order) const {
    RequireRole(ADMIN);
    vector<StudentResult> rows;
    unordered_map<string, int> position;
    for (const Student* s : FindRows<Student>(*students, id)) {
        if (!faculty.empty() && s->GetFacultyID() != faculty) continue;
        position[s->GetID()] = static_cast<int>(rows.size());
        rows.push_back({s, 0, 0});
    }
    if (rows.empty()) return rows;

    // Duyet dang ky mot lan, cong diem theo tin chi vao dung dong sinh vien.
    vector<double> totals(rows.size(), 0);
    for (const auto& entry : enrollments->GetAll()) {
        const Enrollment* e = entry.second;
        auto it = position.find(e->GetStudentId());
        if (it == position.end()) continue;
        int i = it->second;
        const CourseSection* c = sections->FindByID(e->GetCourseSectionId());
        int credits = subjects->FindByID(c->GetSubjectId())->GetCredits();
        totals[i] += static_cast<double>(e->GetScore().GetTotal()) * credits;
        rows[i].credits += credits;
    }
    for (size_t i = 0; i < rows.size(); ++i) {
        if (rows[i].credits > 0) rows[i].average = static_cast<float>(totals[i] / rows[i].credits);
    }
    if (order == ListOrder::NameAsc || order == ListOrder::NameDesc)
        CountingSort(rows, order == ListOrder::NameDesc, StudentName);
    if (order == ListOrder::ScoreAsc) MergeSort(rows, ScoreAscending);
    if (order == ListOrder::ScoreDesc) MergeSort(rows, ScoreDescending);
    return rows;
}

vector<const Teacher*> SchoolService::ListTeachers(const string& id, ListOrder order) const {
    RequireRole(ADMIN);
    vector<const Teacher*> rows = FindRows<Teacher>(*teachers, id);
    if (order == ListOrder::NameAsc || order == ListOrder::NameDesc)
        CountingSort(rows, order == ListOrder::NameDesc, TeacherName);
    return rows;
}

vector<const Subject*> SchoolService::ListSubjects(const string& id) const {
    RequireRole(ADMIN);
    return FindRows<Subject>(*subjects, id);
}

vector<const CourseSection*> SchoolService::ListSections(const string& id) const {
    RequireRole(ADMIN);
    return FindRows<CourseSection>(*sections, id);
}

vector<const Enrollment*> SchoolService::ListEnrollments(const string& id, const string& section) const {
    RequireRole(ADMIN);
    vector<const Enrollment*> rows;
    for (const Enrollment* e : FindRows<Enrollment>(*enrollments, id)) {
        if (section.empty() || section == e->GetCourseSectionId()) rows.push_back(e);
    }
    return rows;
}

int SchoolService::MyCredits() const {
    RequireRole(STUDENT);
    int total = 0;
    for (const auto& entry : enrollments->GetAll()) {
        const Enrollment* e = entry.second;
        if (e->GetStudentId() != current->GetID()) continue;
        const CourseSection* c = sections->FindByID(e->GetCourseSectionId());
        total += subjects->FindByID(c->GetSubjectId())->GetCredits();
    }
    return total;
}

// ADMIN - HOC BONG
// =====================================================

// a "nho hon" b neu diem trung binh thap hon.
// Bang diem: ai hoc nhieu tin chi hon xep truoc; van bang thi ma sinh vien nho hon xep truoc.
static bool LowerAverage(const StudentResult& a, const StudentResult& b) {
    if (a.average != b.average) {
        return a.average < b.average;
    }
    if (a.credits != b.credits) {
        return a.credits < b.credits;
    }
    return a.student->GetID() > b.student->GetID();
}

vector<StudentResult> SchoolService::GetScholarshipCandidates(const string& facultyId, int K) const {
    RequireRole(ADMIN);

    if (K <= 0) {
        throw invalid_argument("K must be greater than 0");
    }
    if (!faculties->FindByID(facultyId)) {
        throw runtime_error("Faculty not found");
    }

    vector<StudentResult> heap;
    for (const StudentResult& row : ListStudents("", facultyId, ListOrder::Original)) {
        if (row.credits >= MIN_SCHOLARSHIP_CREDITS) PushTopK(heap, K, row, LowerAverage);
    }
    SortDescending(heap, LowerAverage);
    return heap;
}
