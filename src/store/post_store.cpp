#include "coursework/store/post_store.hpp"

#include <stdexcept>

#include "coursework/credentials.hpp"
#include "coursework/db/db_params.hpp"

using namespace std;
using namespace coursework;

PostStore::PostStore(DbSession& db) : db(db) {}

void PostStore::CheckText(const string& text, size_t limit) {
    if (text.size() > limit || text.find('\0') != string::npos)
        throw invalid_argument("Слишком длинное или недопустимое поле");
}

void PostStore::CheckBody(const string& body) {
    CheckText(body, 1024);
    if (body.empty())
        throw invalid_argument("Введите текст сообщения");
}

string PostStore::DeriveSubject(const string& body) {
    string result;
    string word;
    size_t words = 0;
    for (char c : body) {
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
            if (!word.empty()) {
                if (!result.empty()) {
                    if (result.size() + 1 + word.size() > 56)
                        break;
                    result += ' ';
                }
                result += word;
                word.clear();
                if (++words >= 7)
                    break;
            }
            if (c == '\n' || c == '\r')
                break;
        } else {
            word += c;
            if (word.size() > 56)
                break;
        }
    }
    if (result.empty() && !word.empty() && word.size() <= 56)
        result = word;
    return result.empty() ? "Без названия" : result;
}

Vector<Post> PostStore::ReadPosts(const DbResult& rows) {
    Vector<Post> posts;
    for (int i = 0; i < rows.RowCount(); ++i) {
        posts.PushBack(Post{ rows.GetText(i, "ref"), rows.GetText(i, "thread_ref"), rows.GetInt(i, "created_at"),
                             rows.GetText(i, "is_deleted") == "t", rows.GetText(i, "is_flagged") == "t",
                             rows.GetText(i, "is_hidden") == "t", rows.GetText(i, "author"), rows.GetText(i, "subject"),
                             rows.GetText(i, "body"), rows.GetText(i, "trip_hash"), rows.GetText(i, "board") });
    }
    return posts;
}

PostId PostStore::BoardId(const string& slug) {
    DbParams params;
    params.Add(slug);
    DbResult rows = db.Execute("boards/find_id", params);
    if (rows.RowCount() == 0)
        throw invalid_argument("Нет такой доски");
    return rows.GetInt(0, "id");
}

string PostStore::Insert(PostId parent, const PostInput& post, Timestamp now, PostId boardId) {
    CheckText(post.author, 32);
    CheckText(post.subject, 64);
    CheckText(post.secret, 1024);
    CheckBody(post.body);
    string author = post.author.empty() ? "Anonymous" : post.author;
    string subject = parent == 0 ? post.subject : "";
    if (parent == 0 && subject.empty())
        subject = DeriveSubject(post.body);
    DbParams params;
    params.Add(parent);
    params.Add(boardId);
    params.Add(now);
    params.Add(RandomToken().substr(0, 16));
    params.Add(post.authorLogin);
    params.Add(Tripcode(post.secret));
    params.Add(author);
    params.Add(subject);
    params.Add(post.body);
    try {
        return db.Execute("posts/insert", params).GetText(0, "public_ref");
    } catch (const pqxx::sql_error& error) {
        if (error.sqlstate() == "22021")
            throw invalid_argument("Используйте кодировку UTF-8");
        throw;
    }
}

string PostStore::CreateThread(const PostInput& post, Timestamp now) {
    DbTransaction transaction(db);
    string ref = Insert(0, post, now, BoardId(post.board));
    transaction.Commit();
    return ref;
}

void PostStore::Reply(const string& threadRef, const PostInput& post, Timestamp now) {
    DbTransaction transaction(db);
    DbParams lock;
    lock.Add(threadRef);
    DbResult parent = db.Execute("posts/lock_thread", lock);
    if (parent.RowCount() == 0)
        throw ThreadNotFound("Тред не найден");
    PostId parentId = parent.GetInt(0, "id");
    PostId boardId = parent.GetInt(0, "board_id");
    Insert(parentId, post, now, boardId);
    DbParams bump;
    bump.Add(parentId);
    bump.Add(now);
    db.Execute("posts/update_activity", bump);
    transaction.Commit();
}

Vector<Thread> PostStore::Threads(const string& board, bool byReplies, bool ascending) {
    DbParams params;
    params.Add(string(byReplies ? "true" : "false"));
    params.Add(string(ascending ? "true" : "false"));
    params.Add(board);
    DbResult rows = db.Execute("posts/threads", params);
    Vector<Thread> threads;
    for (int i = 0; i < rows.RowCount(); ++i)
        threads.PushBack(Thread{ rows.GetText(i, "ref"), rows.GetInt(i, "bumped_at"), rows.GetInt(i, "replies"), rows.GetText(i, "subject") });
    return threads;
}

Vector<Post> PostStore::ThreadPosts(const string& threadRef) {
    DbParams params;
    params.Add(threadRef);
    Vector<Post> posts = ReadPosts(db.Execute("posts/in_thread", params));
    if (posts.Size() == 0)
        throw ThreadNotFound("Тред не найден");
    return posts;
}
