#pragma once
#include <string>
#include "models/Role.h"
using namespace std;

class Account {
    friend class AccountManager; // Chi manager can ghi mat khau xuong file.
private:
    string UserName;
    string Password;
    Role UserRole;

public:
    Account(string = "", string = "", Role = STUDENT);

    string GetID() const;
    Role GetUserRole() const;

    bool CheckPassword(const string& pass) const;
    void ChangePassword(const string& pass);
};
