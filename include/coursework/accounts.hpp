#pragma once

#include <string>

#include "coursework/db/db_session.hpp"

using namespace std;

namespace coursework {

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

}  // namespace coursework
