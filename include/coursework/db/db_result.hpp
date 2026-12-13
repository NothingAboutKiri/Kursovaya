#pragma once
#include <string>
#include <pqxx/pqxx>

using namespace std;

namespace coursework {

class DbResult {
public:
    DbResult(pqxx::result rows);
    int RowCount() const;
    string GetText(int row, const string& name) const;
    int GetInt(int row, const string& name) const;

private:
    pqxx::result rows;
};

}  // namespace coursework
