#include "coursework/store/user_store.hpp"

#include "coursework/db/db_params.hpp"

using namespace std;
using namespace coursework;

UserStore::UserStore(DbSession& db) : db(db) {}

bool UserStore::Create(const string& login, const string& email, const PasswordRecord& record) {
    DbParams params;
    params.Add(login);
    params.Add(email);
    params.Add(record.salt);
    params.Add(record.hash);
    return db.Execute("users/create", params).RowCount() > 0;
}

bool UserStore::Find(const string& login, PasswordRecord& record) {
    DbParams params;
    params.Add(login);
    DbResult result = db.Execute("users/by_login", params);
    if (result.RowCount() == 0)
        return false;
    record = PasswordRecord{ result.GetText(0, "salt"), result.GetText(0, "password_hash") };
    return true;
}
