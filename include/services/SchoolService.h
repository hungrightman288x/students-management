#pragma once
#include "managers/AccountManager.h"
#include "managers/FacultyManager.h"
#include "managers/StudentManager.h"
#include "managers/TeacherManager.h"
#include "managers/SubjectManager.h"
#include "managers/CourseSectionManager.h"
#include "managers/EnrollmentManager.h"

#include <memory>
#include <string>
#include <vector>
using namespace std;

enum class ListOrder { Original, NameAsc, NameDesc, ScoreAsc, ScoreDesc };

// Dung chung cho bang sinh vien va xet hoc bong.
struct StudentResult {
    const Student* student = nullptr;
    float average = 0; // diem trung binh tong ket, co trong so theo tin chi
    int credits = 0;   // tong so tin chi da hoc
};

// Lop nghiep vu cua chuong trinh: so huu cac manager, giu tai khoan dang nhap,
// kiem tra quyen va thuc hien cac thao tac them/sua/luu.
// Giao dien (App.cpp) chi doc du lieu nhap, goi cac ham o day va hien ket qua.
// Moi ham loi deu throw exception; noi goi (UI) bat va hien thong bao.
class SchoolService {
private:
    unique_ptr<FacultyManager> faculties;
    unique_ptr<StudentManager> students;
    unique_ptr<TeacherManager> teachers;
    unique_ptr<SubjectManager> subjects;
    unique_ptr<CourseSectionManager> sections;
    unique_ptr<EnrollmentManager> enrollments;
    unique_ptr<AccountManager> accounts;

    void CheckPasswordInput(const string& password, const string& confirm) const;
    Account* current = nullptr;

    void RequireLoaded() const;
    void RequireRole(Role role) const;
    static void CheckField(const string& value);
    Enrollment* FindGradableEnrollment(const string& sectionId, const string& enrollmentId) const;

public:
    SchoolService() = default;
    SchoolService(const SchoolService&) = delete;
    SchoolService& operator=(const SchoolService&) = delete;

    // Nap toan bo du lieu tu thu muc dataDir theo dung thu tu phu thuoc.
    void Load(const string& dataDir = "data");
    bool IsLoaded() const;

    // ---------- Dang nhap ----------
    const Account* Login(const string& username, const string& password);
    void Logout();
    const Account* CurrentUser() const;

    // ---------- Doc du lieu de hien thi ----------
    const FacultyManager& Faculties() const;
    const StudentManager& Students() const;
    const TeacherManager& Teachers() const;
    const SubjectManager& Subjects() const;
    const CourseSectionManager& Sections() const;
    const EnrollmentManager& Enrollments() const;

    bool IsStudentInSection(const string& studentId, const string& sectionId) const;

    // ---------- Du lieu duoc phep xem theo vai tro ----------
    // Quy tac "ai duoc xem gi" nam o day, UI chi hien ket qua. Ket qua xep theo ma.
    // Admin: moi lop. Giao vien: lop minh day. Sinh vien: lop minh da dang ky.
    vector<const CourseSection*> GetVisibleSections() const;

    // Admin: moi dang ky (loc theo sectionId neu co).
    // Giao vien: bat buoc sectionId la lop minh day, throw neu khong.
    // Sinh vien: chi dang ky cua chinh minh (loc theo sectionId neu co).
    vector<const Enrollment*> GetVisibleEnrollments(const string& sectionId = "") const;

    // ---------- Giao vien ----------
    // Throw neu giao vien dang nhap khong day lop nay.
    void CheckTeachesSection(const string& sectionId) const;
    // Lay dang ky de giao vien sua diem. Throw neu giao vien khong day lop nay
    // hoac dang ky khong thuoc lop nay. UpdateGrade dung chung quy tac nay.
    const Enrollment* GetEnrollmentForGrading(const string& sectionId, const string& enrollmentId) const;
    void UpdateMyTeacherProfile(const string& name, const string& email);
    void UpdateGrade(const string& sectionId, const string& enrollmentId, float attendance,
                     float midterm, float final);

    static string PasswordRules();
    void ChangePassword(const string& oldPassword, const string& password, const string& confirm);
    int MyCredits() const;

    // Tim dung ma. Ma rong nghia la lay tat ca cac dong phu hop.
    vector<StudentResult> ListStudents(const string& id, const string& faculty, ListOrder order) const;
    vector<const Teacher*> ListTeachers(const string& id, ListOrder order) const;
    vector<const Subject*> ListSubjects(const string& id) const;
    vector<const CourseSection*> ListSections(const string& id) const;
    vector<const Enrollment*> ListEnrollments(const string& id, const string& section) const;

    void AddStudent(const string& id, const string& name, int day, int month, int year,
                    const string& email, const string& facultyId, const string& password,
                    const string& confirm);
    void UpdateStudent(const string& id, const string& name, int day, int month, int year,
                       const string& email, const string& facultyId);
    void DeleteStudent(const string& id);

    void AddTeacher(const string& id, const string& name, int day, int month, int year,
                    const string& email, const string& password, const string& confirm);
    void UpdateTeacher(const string& id, const string& name, int day, int month, int year,
                       const string& email);
    void DeleteTeacher(const string& id);

    void AddFaculty(const string& id, const string& name);
    void UpdateFaculty(const string& id, const string& name);
    void AddSubject(const string& id, const string& name, int credits);
    void UpdateSubject(const string& id, const string& name, int credits);
    void DeleteSubject(const string& id);

    void AddSection(const string& id, const string& subjectId, const string& teacherId, int capacity);
    void UpdateSection(const string& id, const string& subjectId, const string& teacherId, int capacity);
    void DeleteSection(const string& id);
    void RegisterEnrollment(const string& id, const string& studentId, const string& sectionId, int day,
                            int month, int year);
    void CancelEnrollment(const string& id);

    // So tin chi toi thieu de duoc xet hoc bong.
    static const int MIN_SCHOLARSHIP_CREDITS = 14;

    // Hoc bong: K sinh vien co diem trung binh cao nhat cua mot khoa, xep tu cao xuong thap.
    // Chi admin duoc goi. Sinh vien co it hon MIN_SCHOLARSHIP_CREDITS tin chi
    // khong duoc xet, du diem trung binh cao.
    vector<StudentResult> GetScholarshipCandidates(const string& facultyId, int K = 5) const;
};
