#include "managers/FacultyManager.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
using namespace std;
FacultyManager::FacultyManager(const string& FileName) : FileName(FileName){
    this->LoadFromFile();
}
FacultyManager::~FacultyManager(){}
void FacultyManager::LoadFromFile(){
    ifstream file(FileName);

    if (!file.is_open()) {
        throw runtime_error("Khong mo duoc file: " + FileName);
    }

    string line;

    while (getline(file, line)) {
        // Bo ky tu xuong dong CR neu co.
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        if (line.empty()) {
            continue;
        }

        string FacultyID, FacultyName;
        stringstream row(line);

        if (!getline(row, FacultyID, '|') ||
            !getline(row, FacultyName) ||
            FacultyName.find('|') != string::npos) {
            throw invalid_argument("Dong khoa khong dung dinh dang");
        }

        Faculty* faculty = new Faculty(FacultyID, FacultyName);

        if (!Add(faculty)) {
            delete faculty;
            throw invalid_argument("Trung ma khoa: " + FacultyID);
        }
    }

    if (file.bad()) {
        throw runtime_error("Loi khi doc file khoa");
    }
}


void FacultyManager::SaveToFile() const {
    ofstream file(this->FileName);

    if (!file.is_open()) {
        throw runtime_error("Khong the mo file " + FileName);
    }

    for (const auto& pair : this->List) {
        const Faculty* faculty = pair.second;

        file << faculty->GetID() << "|"
             << faculty->getFacultyName() << "\n";
    }

    file.flush();

    if (!file) {
        throw runtime_error("Loi khi ghi file khoa");
    }
}
