#include "coursework/journal.hpp"

#include <fstream>
#include "coursework/credentials.hpp"
#include "json.hpp"

using namespace std;
using nlohmann::json;

namespace coursework {

void WriteJournal(const filesystem::path& path, const Vector<Post>& posts) {
    json records = json::array();
    for (size_t i = 0; i < posts.Size(); ++i) {
        const Post& post = posts[i];
        records.push_back({ { "ref", post.ref }, { "thread_ref", post.threadRef }, { "time", post.created }, { "deleted", post.deleted }, { "flagged", post.flagged }, { "hidden", post.hidden }, { "author", post.author }, { "subject", post.subject }, { "body", post.body }, { "tripcode", post.tripcode }, { "board", post.board } });
    }

    filesystem::path temporary = path;
    temporary += "." + RandomToken();
    try {
        ofstream stream(temporary);
        if (!stream)
            throw runtime_error("Не удалось открыть журнал");
        stream << records.dump(2) << '\n';
        stream.close();
        if (!stream)
            throw runtime_error("Не удалось записать журнал");
        filesystem::rename(temporary, path);
    } catch (...) {
        error_code ignored;
        filesystem::remove(temporary, ignored);
        throw;
    }
}

Vector<Post> ReadJournal(const filesystem::path& path) {
    ifstream stream(path);
    if (!stream)
        throw runtime_error("Не удалось открыть журнал");

    json rows;
    stream >> rows;
    if (!rows.is_array())
        throw runtime_error("Ожидался JSON-массив записей");
    Vector<Post> posts;
    for (const json& row : rows) {
        posts.PushBack(Post{
            row.at("ref").get<string>(), row.at("thread_ref").get<string>(),
            row.at("time").get<Timestamp>(), row.at("deleted").get<bool>(), row.at("flagged").get<bool>(),
            row.at("hidden").get<bool>(), row.at("author").get<string>(), row.at("subject").get<string>(),
            row.at("body").get<string>(), row.at("tripcode").get<string>(), row.at("board").get<string>() });
    }
    return posts;
}

}  // namespace coursework
