#include "services/SchoolService.h"
#include "ds/MinHeap.h"

#include <algorithm>
#include <cmath>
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
    if (value.empty() || value.find_first_of("|\r\n") != string::npos) {
        throw invalid_argument("Empty field or invalid separator");
    }
}

// =====================================================
// NAP DU LIEU
// =====================================================

void SchoolService::Load(const string& dataDir) {
    current = nullptr;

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

const FacultyManager& SchoolService::Faculties() const { RequireLoaded(); return *faculties; }
const StudentManager& SchoolService::Students() const { RequireLoaded(); return *students; }
const TeacherManager& SchoolService::Teachers() const { RequireLoaded(); return *teachers; }
const SubjectManager& SchoolService::Subjects() const { RequireLoaded(); return *subjects; }
const CourseSectionManager& SchoolService::Sections() const { RequireLoaded(); return *sections; }
const EnrollmentManager& SchoolService::Enrollments() const { RequireLoaded(); return *enrollments; }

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

template <typename T>
static void SortById(vector<const T*>& items) {
    sort(items.begin(), items.end(),[](const T* a, const T* b){ 
        return a->GetID() < b->GetID();
    });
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

void SchoolService::UpdateMyTeacherProfile(const string& name, const string& email) {
    RequireRole(TEACHER);

    Teacher* t = teachers->FindByID(current->GetID());
    if (t == nullptr) {
        throw runtime_error("Teacher missing");
    }

    // O trong nghia la giu gia tri cu.
    if (!name.empty()) CheckField(name);
    if (!email.empty()) CheckField(email);

    Teacher old = *t;

    try {
        if (!name.empty()) t->SetFullName(name);
        if (!email.empty()) t->SetEmail(email);
        teachers->SaveToFile();
    }
    catch (...) {
        *t = old;
        throw;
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

void SchoolService::UpdateGrade(const string& sectionId, const string& enrollmentId,
                                float attendance, float midterm, float final) {
    Enrollment* e = FindGradableEnrollment(sectionId, enrollmentId);

    // Grade chi chan diem ngoai 0-10, khong chan NaN nen kiem tra them o day.
    if (!isfinite(attendance) || !isfinite(midterm) || !isfinite(final)) {
        throw invalid_argument("Grade must be between 0 and 10");
    }

    // Tao Grade moi truoc: neu mot diem sai thi throw, diem cu chua bi dong vao.
    Grade updated(attendance, midterm, final);
    Grade previous = e->GetScore();

    e->GetScore() = updated;

    try {
        enrollments->SaveToFile();
    }
    catch (...) {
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
    item.release();   // tu day manager so huu item

    try {
        manager.SaveToFile();
    }
    catch (...) {
        manager.Remove(added);
        throw;
    }
}

void SchoolService::AddStudent(const string& id, const string& name, int day, int month, int year,
                               const string& email, const string& facultyId) {
    RequireRole(ADMIN);

    CheckField(id);
    CheckField(name);
    CheckField(email);
    CheckField(facultyId);

    if (!faculties->FindByID(facultyId)) {
        throw runtime_error("Faculty not found");
    }

    AddAndSave(*students, make_unique<Student>(id, name, day, month, year, email, facultyId),
               "Duplicate student ID");
}

void SchoolService::UpdateStudent(const string& id, const string& name,
                                  const string& email, const string& facultyId) {
    RequireRole(ADMIN);

    Student* s = students->FindByID(id);
    if (s == nullptr) {
        throw runtime_error("Student not found");
    }

    // O trong nghia la giu gia tri cu.
    if (!name.empty()) CheckField(name);
    if (!email.empty()) CheckField(email);
    if (!facultyId.empty()) {
        CheckField(facultyId);
        if (!faculties->FindByID(facultyId)) {
            throw runtime_error("Faculty not found");
        }
    }

    Student previous = *s;

    try {
        if (!name.empty()) s->SetFullName(name);
        if (!email.empty()) s->SetEmail(email);
        if (!facultyId.empty()) s->SetFacultyID(facultyId);
        students->SaveToFile();
    }
    catch (...) {
        *s = previous;
        throw;
    }
}

void SchoolService::AddTeacher(const string& id, const string& name, int day, int month, int year,
                               const string& email) {
    RequireRole(ADMIN);

    CheckField(id);
    CheckField(name);
    CheckField(email);

    AddAndSave(*teachers, make_unique<Teacher>(id, name, day, month, year, email),
               "Duplicate teacher ID");
}

void SchoolService::UpdateTeacher(const string& id, const string& name, const string& email) {
    RequireRole(ADMIN);

    Teacher* t = teachers->FindByID(id);
    if (t == nullptr) {
        throw runtime_error("Teacher not found");
    }

    if (!name.empty()) CheckField(name);
    if (!email.empty()) CheckField(email);

    Teacher previous = *t;

    try {
        if (!name.empty()) t->SetFullName(name);
        if (!email.empty()) t->SetEmail(email);
        teachers->SaveToFile();
    }
    catch (...) {
        *t = previous;
        throw;
    }
}

// =====================================================
// ADMIN - MON HOC, LOP HOC PHAN, DANG KY
// =====================================================

void SchoolService::AddSubject(const string& id, const string& name, int credits) {
    RequireRole(ADMIN);

    CheckField(id);
    CheckField(name);

    AddAndSave(*subjects, make_unique<Subject>(id, name, credits), "Duplicate subject ID");
}

void SchoolService::AddSection(const string& id, const string& subjectId,
                               const string& teacherId, int capacity) {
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

    unique_ptr<Enrollment> p(new Enrollment(id, studentId, sectionId, day, month, year, 0, 0, 0));
    Enrollment* added = p.get();

    if (!enrollments->Add(added)) {
        throw runtime_error("Duplicate enrollment ID");
    }

    p.release();
    c->IncreaseStudentNumber();

    // Phai ghi 2 file. Loi o file nao thi go dang ky, tra lai si so, va neu
    // enrollments.txt da lo ghi thi ghi lai no theo bo nho cu, de 2 file khong lech nhau.
    bool enrollmentsSaved = false;

    try {
        enrollments->SaveToFile();
        enrollmentsSaved = true;
        sections->SaveToFile();
    }
    catch (...) {
        enrollments->Remove(added);
        c->DecreaseStudentNumber();

        if (enrollmentsSaved) {
            // Co gang dua file ve trang thai cu; neu lan ghi nay cung loi thi
            // van bao loi goc ben duoi cho nguoi dung.
            try { enrollments->SaveToFile(); } catch (...) {}
        }
        throw;
    }
}

// =====================================================
// ADMIN - HOC BONG
// =====================================================

// a "nho hon" b neu diem trung binh thap hon.
// Bang diem: ai hoc nhieu tin chi hon xep truoc; van bang thi ma sinh vien nho hon xep truoc.
static bool LowerAverage(const ScholarshipResult& a, const ScholarshipResult& b) {
    if (a.average != b.average) {
        return a.average < b.average;
    }
    if (a.credits != b.credits) {
        return a.credits < b.credits;
    }
    return a.student->GetID() > b.student->GetID();
}

vector<ScholarshipResult> SchoolService::GetScholarshipCandidates(const string& facultyId, int K) const {
    RequireRole(ADMIN);

    if (K <= 0) {
        throw invalid_argument("K must be greater than 0");
    }
    if (!faculties->FindByID(facultyId)) {
        throw runtime_error("Faculty not found");
    }

    // StudentID -> (tong diem tong ket * tin chi, tong tin chi), chi tinh sinh vien thuoc khoa.
    unordered_map<string, pair<double, int>> sums;

    for (const auto& kv : enrollments->GetAll()) {
        const Enrollment* e = kv.second;

        const Student* s = students->FindByID(e->GetStudentId());
        if (s == nullptr || s->GetFacultyID() != facultyId) continue;

        const CourseSection* c = sections->FindByID(e->GetCourseSectionId());
        if (c == nullptr) continue;

        const Subject* subject = subjects->FindByID(c->GetSubjectId());
        if (subject == nullptr) continue;

        int credits = subject->GetCredits();
        pair<double, int>& sum = sums[s->GetID()];
        sum.first += static_cast<double>(e->GetScore().GetTotal()) * credits;
        sum.second += credits;
    }

    // Dung MinHeap giu 5 (K) sinh vien diem cao nhat, roi xep tu cao xuong thap.
    vector<ScholarshipResult> heap;

    for (const auto& kv : sums) {
        // Chua du so tin chi toi thieu thi khong duoc xet, du diem cao.
        if (kv.second.second < MIN_SCHOLARSHIP_CREDITS) continue;

        ScholarshipResult r;
        r.student = students->FindByID(kv.first);
        r.average = static_cast<float>(kv.second.first / kv.second.second);
        r.credits = kv.second.second;

        PushTopK(heap, K, r, LowerAverage);
    }

    SortDescending(heap, LowerAverage);
    return heap;
}
