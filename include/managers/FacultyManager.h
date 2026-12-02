#pragma once
#include "models/Faculty.h"
#include "managers/Manager.h"
#include <string>
using namespace std;
class FacultyManager : public Manager<Faculty>{
    private:
        string FileName;
        void LoadFromFile();
    public:
        void SaveToFile() const;
        FacultyManager(const string&);
        ~FacultyManager();
};
