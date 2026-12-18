#pragma once
#include "credentials.hpp"
#include "db/db_session.hpp"

using namespace std;

class OperatorStore {
public:
    OperatorStore(DbSession& db);
    PasswordRecord Password();

private:
    DbSession& db;
};
