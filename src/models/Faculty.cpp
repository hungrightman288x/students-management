#include "models/Faculty.h"
#include <iostream>
#include <stdexcept>
using namespace std;
bool Faculty::IsValidID(const string& id){
    if(id.size() != 4 || id.substr(0, 2) != "KH"){
        return false;
    }
    for(int i = 2; i < 4; i++){
        if(id[i] < '0' || id[i] > '9'){
            return false;
        }
    }
    return true;
}

Faculty::Faculty(const string& id, const string& name) : FacultyID(id), FacultyName(name){
    if(!IsValidID(id)){
        throw invalid_argument("Ma khoa phai co dang KHxx");
    }
}
Faculty::~Faculty(){}

string Faculty::GetID() const{
    return this->FacultyID;
}
string Faculty::getFacultyID() const{
    return this->FacultyID;
}
string Faculty::getFacultyName() const{
    return this->FacultyName;
}

void Faculty::setFacultyID(const string& id){
    if(!IsValidID(id)){
        throw invalid_argument("Ma khoa phai co dang KHxx");
    }
    this->FacultyID = id;
}
void Faculty::setFacultyName(const string& name){
    this->FacultyName = name;
}

void Faculty::DisplayInfo() const{
    cout << "Faculty ID: " << this->FacultyID << endl;
    cout << "Faculty Name: " << this->FacultyName << endl;
}
