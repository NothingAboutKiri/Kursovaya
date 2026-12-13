#include "coursework/db/query_store.hpp"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>

using namespace std;

namespace coursework {

static string ReadFile(const filesystem::path& path) {
    ifstream file(path);
    if (!file)
        throw runtime_error("Не удалось прочитать запрос: " + path.string());
    return string(istreambuf_iterator<char>(file), istreambuf_iterator<char>());
}

QueryStore::QueryStore(const string& directory) {
    filesystem::path root(directory);
    if (!filesystem::is_directory(root))
        throw runtime_error("Нет каталога запросов: " + directory);
    for (const filesystem::directory_entry& entry : filesystem::recursive_directory_iterator(root)) {
        if (entry.is_regular_file() && entry.path().extension() == ".sql") {
            filesystem::path name = filesystem::relative(entry.path(), root).replace_extension();
            queries.Set(name.generic_string(), ReadFile(entry.path()));
        }
    }
}

const string& QueryStore::Get(const string& name) const {
    const string* found = queries.Find(name);
    if (!found)
        throw runtime_error("Нет запроса: " + name);
    return *found;
}

int QueryStore::Count() const {
    return int(queries.Size());
}

}  // namespace coursework
