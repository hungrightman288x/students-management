#pragma once
#include "managers/FileBatch.h"
#include "models/Teacher.h"
#include "managers/Manager.h"
#include <string>
using namespace std;
class TeacherManager : public Manager<Teacher> {
private:
    string FileName;
    void LoadFromFile();

public:
    void SaveToFile(FileBatch& batch) const;
    TeacherManager(const string&);
};
