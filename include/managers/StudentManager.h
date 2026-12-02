#pragma once
#include "managers/Manager.h"
#include "managers/FacultyManager.h"
#include "models/Student.h"
#include <iostream>
using namespace std;
class StudentManager : public Manager<Student>{
    private:
        string FileName;
        void LoadFromFile(const FacultyManager&);
        public:
        void SaveToFile() const;
        StudentManager(const string&, const FacultyManager&);
        ~StudentManager();
};
