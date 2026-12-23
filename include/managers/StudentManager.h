#pragma once
#include "managers/FileBatch.h"
#include "managers/Manager.h"
#include "managers/FacultyManager.h"
#include "models/Student.h"
using namespace std;
class StudentManager : public Manager<Student> {
private:
    string FileName;
    void LoadFromFile(const FacultyManager&);

public:
    void SaveToFile(FileBatch& batch) const;
    StudentManager(const string&, const FacultyManager&);
};
