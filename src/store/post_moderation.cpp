#include "store/post_store.hpp"

#include "credentials.hpp"
#include "db/db_params.hpp"
#include "words.hpp"

using namespace std;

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
    string body = rows.GetText(0, "body");
    string subject = rows.GetText(0, "subject");
    string author = rows.GetText(0, "author");
    size_t removed = RemoveBlockedWords(body) + RemoveBlockedWords(subject) + RemoveBlockedWords(author);
    if (removed > 0) {
        DbParams mark;
        mark.Add(ref);
        mark.Add(body);
        mark.Add(subject);
        mark.Add(author);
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
    for (int i = 0; i < rows.RowCount(); ++i) {
        if (ContainsBlockedWords(rows.GetText(i, "body")) || ContainsBlockedWords(rows.GetText(i, "subject")) || ContainsBlockedWords(rows.GetText(i, "author")))
            refs.PushBack(rows.GetText(i, "ref"));
    }
    return refs;
}

Vector<Thread> PostStore::ManageThreads() {
    DbParams params;
    DbResult rows = db.Execute("moderation/manage", params);
    Vector<Thread> threads;
    for (int i = 0; i < rows.RowCount(); ++i) {
        Thread thread;
        thread.ref = rows.GetText(i, "ref");
        thread.subject = rows.GetText(i, "subject");
        thread.activity = 0;
        thread.replies = 0;
        threads.PushBack(thread);
    }
    return threads;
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
