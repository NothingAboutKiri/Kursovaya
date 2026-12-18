#pragma once
#include <string>

#include "database.hpp"
#include "db/db_session.hpp"
#include "util/vector.h"

using namespace std;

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
