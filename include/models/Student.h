
#pragma once
#include <string>
#include "models/Date.h"
using namespace std;

class Student {
    private:
        string StudentID;
        string FullName;
        Date DateOfBirth;
        string email;
        string FacultyID;

    public:
        Student(string = "", string = "", int = 1, int = 1,
                int = 2000, string = "", string = "");

        string GetID() const;
        string GetFullName() const;
        string GetEmail() const;
        string GetFacultyID() const;

        void SetEmail(string email);
        void SetFacultyID(string facultyID);
        void SetFullName(string name);
        
        const Date& GetDateOfBirth() const;

        void DisplayInfo() const;
};
