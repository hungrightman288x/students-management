#include <stdexcept>
#include "models/Student.h"
#include "models/Faculty.h"
using namespace std;

Student::Student(string id, string name, int day, int month, int year, string email, string facultyID)
    : StudentID(id), FullName(name), DateOfBirth(day, month, year), email(email) {
    if (id.size() != 5 || id.substr(0, 2) != "SV") {
        throw invalid_argument("Ma sinh vien co dang SVxxx");
    }
    for (int i = 2; i < 5; i++) {
        if (id[i] < '0' || id[i] > '9') {
            throw invalid_argument("Ba ky tu cuoi phai la int");
        }
    }
    SetFacultyID(facultyID);
}

string Student::GetID() const {
    return this->StudentID;
}

string Student::GetFullName() const {
    return this->FullName;
}

string Student::GetEmail() const {
    return this->email;
}

string Student::GetFacultyID() const {
    return this->FacultyID;
}

void Student::SetFacultyID(string facultyID) {
    if (!Faculty::IsValidID(facultyID)) {
        throw invalid_argument("Ma khoa phai co dang KHxx");
    }
    this->FacultyID = facultyID;
}

const Date& Student::GetDateOfBirth() const {
    return this->DateOfBirth;
}
