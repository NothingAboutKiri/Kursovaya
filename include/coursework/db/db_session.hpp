#pragma once
#include <memory>
#include <string>
#include <pqxx/pqxx>

#include "coursework/db/db_params.hpp"
#include "coursework/db/db_result.hpp"
#include "coursework/db/query_store.hpp"

using namespace std;

namespace coursework {

class DbSession {
public:
    virtual ~DbSession() {}
    virtual DbResult Execute(const string& query, const DbParams& params) = 0;
    virtual void Begin() = 0;
    virtual void Commit() = 0;
    virtual void Rollback() noexcept = 0;
    virtual void Reconnect() = 0;
};

class DbTransaction {
public:
    DbTransaction(DbSession& session);
    ~DbTransaction();
    DbTransaction(const DbTransaction&) = delete;
    DbTransaction& operator=(const DbTransaction&) = delete;

    void Commit();

private:
    DbSession& session;
    bool committed = false;
};

class PgSession : public DbSession {
public:
    PgSession();
    DbResult Execute(const string& query, const DbParams& params) override;
    void Begin() override;
    void Commit() override;
    void Rollback() noexcept override;
    void Reconnect() override;

private:
    void Connect();
    pqxx::connection& Connection();
    pqxx::params Build(const DbParams& params) const;
    QueryStore queries;
    unique_ptr<pqxx::connection> conn;
    unique_ptr<pqxx::work> active;
};

}  // namespace coursework
