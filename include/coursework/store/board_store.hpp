#pragma once
#include <string>

#include "coursework/database.hpp"
#include "coursework/db/db_session.hpp"
#include "coursework/util/vector.h"

using namespace std;
using namespace coursework;

class BoardStore {
public:
    BoardStore(DbSession& db);
    void SeedFromFile(const string& path);
    Vector<Board> All();
    PostId FindId(const string& slug);
    bool Exists(const string& slug);

private:
    DbSession& db;
};
