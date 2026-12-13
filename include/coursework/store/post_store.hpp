#pragma once
#include <string>

#include "coursework/database.hpp"
#include "coursework/db/db_session.hpp"

using namespace std;
using namespace coursework;

class PostStore {
public:
    PostStore(DbSession& db);
    string CreateThread(const PostInput& post, Timestamp now);
    void Reply(const string& threadRef, const PostInput& post, Timestamp now);
    Vector<Thread> Threads(const string& board, bool byReplies, bool ascending);
    Vector<Post> ThreadPosts(const string& threadRef);
    Vector<Post> Find(const Search& search);
    Vector<Post> Journal();
    bool Edit(const string& ref, const string& body);
    bool Delete(const string& ref);
    size_t Moderate(const string& ref);
    Vector<string> LiveThreads();
    Vector<LogEntry> ModerationLog();

private:
    string Insert(PostId parent, const PostInput& post, Timestamp now, PostId boardId);
    PostId BoardId(const string& slug);
    void LogAction(PostId postId, const string& action);
    void CheckText(const string& text, size_t limit);
    void CheckBody(const string& body);
    string DeriveSubject(const string& body);
    Vector<Post> ReadPosts(const DbResult& rows);
    DbSession& db;
};
