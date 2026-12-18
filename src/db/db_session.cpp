#include "db/db_session.hpp"

#include <cstdlib>
#include <stdexcept>

using namespace std;


static string DatabaseAddress() {
    const char* address = getenv("DATABASE_URL");
    if (address)
        return address;
    return "";
}

static string EnvOr(const char* name, const char* fallback) {
    const char* value = getenv(name);
    return value ? string(value) : string(fallback);
}

DbTransaction::DbTransaction(DbSession& session)
    : session(session) {
    session.Begin();
}

DbTransaction::~DbTransaction() {
    if (!committed)
        session.Rollback();
}

void DbTransaction::Commit() {
    session.Commit();
    committed = true;
}

PgSession::PgSession()
    : queries(EnvOr("QUERY_DIR", "database/queries")) {
    Connect();
}

void PgSession::Connect() {
    active.reset();
    auto connection = make_unique<pqxx::connection>(DatabaseAddress());
    connection->set_client_encoding("UTF8");
    if (connection->get_var("server_encoding") != "UTF8")
        throw runtime_error("Для PostgreSQL требуется база в UTF-8");
    conn = move(connection);
}

void PgSession::Reconnect() {
    Connect();
}

pqxx::connection& PgSession::Connection() {
    if (!conn->is_open())
        Connect();
    return *conn;
}

pqxx::params PgSession::Build(const DbParams& params) const {
    pqxx::params prepared;
    const Vector<string>& values = params.Values();
    for (int i = 0; i < params.Count(); ++i)
        prepared.append(values[size_t(i)]);
    return prepared;
}

DbResult PgSession::Execute(const string& query, const DbParams& params) {
    const string& text = queries.Get(query);
    pqxx::params prepared = Build(params);
    if (active)
        return DbResult(active->exec_params(text, prepared));
    pqxx::work transaction(Connection());
    pqxx::result rows = transaction.exec_params(text, prepared);
    transaction.commit();
    return DbResult(move(rows));
}

void PgSession::Begin() {
    if (active)
        throw logic_error("Транзакция уже начата");
    active = make_unique<pqxx::work>(Connection());
}

void PgSession::Commit() {
    if (active) {
        active->commit();
        active.reset();
    }
}

void PgSession::Rollback() noexcept {
    active.reset();
}

