#include "coursework/store/operator_store.hpp"

#include "coursework/db/db_params.hpp"

using namespace std;
using namespace coursework;

OperatorStore::OperatorStore(DbSession& db) : db(db) {}

PasswordRecord OperatorStore::Password() {
    string name = OperatorName();
    DbParams key;
    key.Add(name);
    DbTransaction transaction(db);
    DbResult account = db.Execute("operators/password", key);
    if (account.RowCount() == 0) {
        PasswordRecord password = StorePassword(RequiredSecret("MOD_PASSWORD"));
        DbParams insert;
        insert.Add(name);
        insert.Add(password.salt);
        insert.Add(password.hash);
        db.Execute("operators/create", insert);
        account = db.Execute("operators/password", key);
    }
    PasswordRecord record{ account.GetText(0, "salt"), account.GetText(0, "password_hash") };
    transaction.Commit();
    return record;
}
