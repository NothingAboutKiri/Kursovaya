#include "coursework/store/board_store.hpp"

#include <fstream>

#include "coursework/db/db_params.hpp"

using namespace std;
using namespace coursework;

BoardStore::BoardStore(DbSession& db) : db(db) {}

void BoardStore::SeedFromFile(const string& path) {
    ifstream file(path);
    string line;
    DbTransaction transaction(db);
    while (getline(file, line)) {
        size_t a = line.find('\t');
        if (a == string::npos)
            continue;
        size_t b = line.find('\t', a + 1);
        if (b == string::npos)
            continue;
        size_t c = line.find('\t', b + 1);
        if (c == string::npos)
            continue;
        DbParams params;
        params.Add(line.substr(a + 1, b - a - 1));
        params.Add(line.substr(0, a));
        params.Add(line.substr(b + 1, c - b - 1));
        params.Add(line.substr(c + 1));
        db.Execute("boards/seed", params);
    }
    transaction.Commit();
}

Vector<Board> BoardStore::All() {
    DbParams params;
    DbResult rows = db.Execute("boards/all", params);
    Vector<Board> boards;
    for (int i = 0; i < rows.RowCount(); ++i)
        boards.PushBack(Board{ rows.GetText(i, "section"), rows.GetText(i, "slug"), rows.GetText(i, "title"), rows.GetText(i, "description") });
    return boards;
}

PostId BoardStore::FindId(const string& slug) {
    DbParams params;
    params.Add(slug);
    DbResult rows = db.Execute("boards/find_id", params);
    if (rows.RowCount() == 0)
        return 0;
    return rows.GetInt(0, "id");
}

bool BoardStore::Exists(const string& slug) {
    return FindId(slug) != 0;
}
