#pragma once
#include <string>
using namespace std;
class Faculty {
private:
    string FacultyID;
    string FacultyName;

public:
    Faculty(const string& = "", const string& = "");

    // Kiem tra ma khoa co dang KHxx (x la chu so).
    static bool IsValidID(const string&);

    // GetID() la ten Manager<T> yeu cau.
    string GetID() const;
    string GetFacultyName() const;
};
