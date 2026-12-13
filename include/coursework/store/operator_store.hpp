#pragma once
#include "coursework/credentials.hpp"
#include "coursework/db/db_session.hpp"

using namespace std;
using namespace coursework;

class OperatorStore {
public:
    OperatorStore(DbSession& db);
    PasswordRecord Password();

private:
    DbSession& db;
};
