#pragma once
#include "managers/FileBatch.h"
#include "models/Faculty.h"
#include "managers/Manager.h"
#include <string>
using namespace std;
class FacultyManager : public Manager<Faculty> {
private:
    string FileName;
    void LoadFromFile();

public:
    void SaveToFile(FileBatch& batch) const;
    FacultyManager(const string&);
};
