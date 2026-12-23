#pragma once
#include "managers/FileBatch.h"
#include <string>
#include "models/Account.h"
#include "managers/Manager.h"
using namespace std;
class AccountManager : public Manager<Account> {
private:
    string FileName;
    void LoadFromFile();

public:
    AccountManager(const string&);
    void SaveToFile(FileBatch& batch) const;
    Account* Login(const string&, const string&) const;
};
