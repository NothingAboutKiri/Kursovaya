#pragma once

#include <string>

#include "db/db_session.hpp"

using namespace std;


class EmailVerifier {
public:
    bool Confirm(const string& email);
};

class AccountMediator {
public:
    AccountMediator(DbSession& database);
    void Register(const string& login, const string& password, const string& email);
    bool SignIn(const string& login, const string& password);

private:
    DbSession& data;
    EmailVerifier verifier;
};

