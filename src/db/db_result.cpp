#include "coursework/db/db_result.hpp"

using namespace std;

namespace coursework {

DbResult::DbResult(pqxx::result rows)
    : rows(move(rows)) {
}

int DbResult::RowCount() const {
    return int(rows.size());
}

string DbResult::GetText(int row, const string& name) const {
    return rows[row][name].as<string>();
}

int DbResult::GetInt(int row, const string& name) const {
    return rows[row][name].as<int>();
}

}  // namespace coursework
