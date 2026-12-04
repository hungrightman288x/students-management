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

// Ket qua xet hoc bong cua mot sinh vien.
struct ScholarshipResult {
    const Student* student;
    float average;   // diem trung binh tong ket, co trong so theo tin chi
    int credits;     // tong so tin chi da hoc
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
    const Enrollment* GetEnrollmentForGrading(const string& sectionId,
                                              const string& enrollmentId) const;
    void UpdateMyTeacherProfile(const string& name, const string& email);
    void UpdateGrade(const string& sectionId, const string& enrollmentId,
                     float attendance, float midterm, float final);

    // ---------- Admin ----------
    void AddStudent(const string& id, const string& name, int day, int month, int year,
                    const string& email, const string& facultyId);
    void UpdateStudent(const string& id, const string& name,
                       const string& email, const string& facultyId);
    void AddTeacher(const string& id, const string& name, int day, int month, int year,
                    const string& email);
    void UpdateTeacher(const string& id, const string& name, const string& email);
    void AddSubject(const string& id, const string& name, int credits);
    void AddSection(const string& id, const string& subjectId,
                    const string& teacherId, int capacity);
    void RegisterEnrollment(const string& id, const string& studentId,
                            const string& sectionId, int day, int month, int year);

    // So tin chi toi thieu de duoc xet hoc bong.
    static const int MIN_SCHOLARSHIP_CREDITS = 14;

    // Hoc bong: K sinh vien co diem trung binh cao nhat cua mot khoa, xep tu cao xuong thap.
    // Chi admin duoc goi. Sinh vien co it hon MIN_SCHOLARSHIP_CREDITS tin chi
    // khong duoc xet, du diem trung binh cao.
    vector<ScholarshipResult> GetScholarshipCandidates(const string& facultyId, int K = 5) const;
};
