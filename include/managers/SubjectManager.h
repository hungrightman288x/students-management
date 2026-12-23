#pragma once
#include "managers/FileBatch.h"
#include "models/Subject.h"
#include "managers/Manager.h"
#include <string>
using namespace std;
class SubjectManager : public Manager<Subject> {
private:
    string FileName;
    void LoadFromFile();

public:
    void SaveToFile(FileBatch& batch) const;
    SubjectManager(const string&);
};
