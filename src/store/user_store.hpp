#pragma once
#include <string>

#include "credentials.hpp"
#include "db/db_session.hpp"

using namespace std;

class UserStore {
public:
    UserStore(DbSession& db);
    bool Create(const string& login, const string& email, const PasswordRecord& record);
    bool Find(const string& login, PasswordRecord& record);

private:
    DbSession& db;
};
