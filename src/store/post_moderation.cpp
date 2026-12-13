#include "coursework/store/post_store.hpp"

#include "coursework/credentials.hpp"
#include "coursework/db/db_params.hpp"
#include "coursework/words.hpp"

using namespace std;
using namespace coursework;

void PostStore::LogAction(PostId postId, const string& action) {
    DbParams params;
    params.Add(OperatorName());
    params.Add(postId);
    params.Add(action);
    params.Add(Now());
    db.Execute("moderation_log/insert", params);
}

Vector<Post> PostStore::Find(const Search& search) {
    DbParams params;
    params.Add(string(search.flagged ? "true" : "false"));
    params.Add(search.ref);
    params.Add(search.threadRef);
    params.Add(search.tripcode);
    params.Add(search.text);
    return ReadPosts(db.Execute("posts/find", params));
}

Vector<Post> PostStore::Journal() {
    DbParams params;
    return ReadPosts(db.Execute("posts/journal", params));
}

bool PostStore::Edit(const string& ref, const string& body) {
    CheckBody(body);
    DbParams params;
    params.Add(ref);
    params.Add(body);
    return db.Execute("posts/edit", params).RowCount() > 0;
}

bool PostStore::Delete(const string& ref) {
    DbTransaction transaction(db);
    DbParams params;
    params.Add(ref);
    DbResult result = db.Execute("posts/delete", params);
    bool done = result.RowCount() > 0;
    if (done)
        LogAction(result.GetInt(0, "id"), "delete");
    transaction.Commit();
    return done;
}

size_t PostStore::Moderate(const string& ref) {
    DbTransaction transaction(db);
    DbParams lock;
    lock.Add(ref);
    DbResult rows = db.Execute("posts/lock", lock);
    if (rows.RowCount() == 0) {
        transaction.Commit();
        return 0;
    }
    PostId id = rows.GetInt(0, "id");
    string text = rows.GetText(0, "body");
    size_t removed = RemoveBlockedWords(text);
    if (removed > 0) {
        DbParams mark;
        mark.Add(ref);
        mark.Add(text);
        db.Execute("posts/mark", mark);
        LogAction(id, "sanitize");
    }
    transaction.Commit();
    return removed;
}

Vector<string> PostStore::LiveThreads() {
    DbParams params;
    DbResult rows = db.Execute("moderation/threads", params);
    Vector<string> refs;
    for (int i = 0; i < rows.RowCount(); ++i)
        refs.PushBack(rows.GetText(i, "ref"));
    return refs;
}

Vector<LogEntry> PostStore::ModerationLog() {
    DbParams params;
    DbResult rows = db.Execute("moderation_log/recent", params);
    Vector<LogEntry> log;
    for (int i = 0; i < rows.RowCount(); ++i)
        log.PushBack(LogEntry{ rows.GetInt(i, "created_at"), rows.GetText(i, "action"), rows.GetText(i, "operator_username"),
                               rows.GetText(i, "thread_ref"), rows.GetText(i, "subject") });
    return log;
}
