#include "requests.hpp"

#include <charconv>
#include <fstream>
#include <iterator>
#include <stdexcept>

#include <boost/beast/core/string.hpp>

#include "coursework/credentials.hpp"

using namespace std;

namespace coursework::web {

static string Decode(string_view text) {
    string decoded;
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '%') {
            if (i + 2 >= text.size())
                throw invalid_argument("Неверная кодировка запроса");
            unsigned int code;
            const char* start = text.data() + i + 1;
            from_chars_result result = from_chars(start, start + 2, code, 16);
            if (result.ec != errc{} || result.ptr != start + 2 || code == 0)
                throw invalid_argument("Неверная кодировка запроса");
            decoded += char(code);
            i += 2;
        } else {
            decoded += text[i] == '+' ? ' ' : text[i];
        }
    }
    return decoded;
}

Fields ReadFields(string_view text) {
    Fields fields;
    while (!text.empty()) {
        size_t end = text.find('&');
        string_view part = text.substr(0, end);
        size_t equals = part.find('=');
        if (equals != string_view::npos)
            fields.Set(Decode(part.substr(0, equals)), Decode(part.substr(equals + 1)));
        if (end == string_view::npos)
            break;
        text.remove_prefix(end + 1);
    }
    return fields;
}

string Field(const Fields& fields, const string& name) {
    const string* value = fields.Find(name);
    if (value)
        return *value;
    return "";
}

static bool HasType(const Request& request, string_view type) {
    boost::beast::string_view header = request[http::field::content_type];
    string_view content(header.data(), header.size());
    return content.substr(0, content.find(';')) == type;
}

Fields Form(const Request& request) {
    if (!HasType(request, "application/x-www-form-urlencoded"))
        throw invalid_argument("Ожидалась HTML-форма");
    return ReadFields(request.body());
}

string CookieValue(const Request& request, string_view name) {
    boost::beast::string_view cookies = request[http::field::cookie];
    while (!cookies.empty()) {
        size_t end = cookies.find(';');
        boost::beast::string_view item = cookies.substr(0, end);
        while (!item.empty() && item.front() == ' ') item.remove_prefix(1);
        if (item.size() > name.size() && item[name.size()] == '=' &&
            string_view(item.data(), name.size()) == name) {
            return string(item.data() + name.size() + 1, item.size() - name.size() - 1);
        }
        if (end == boost::beast::string_view::npos)
            break;
        cookies.remove_prefix(end + 1);
    }
    return "";
}

string BearerToken(const Request& request) {
    boost::beast::string_view header = request[http::field::authorization];
    string_view value(header.data(), header.size());
    string_view prefix = "Bearer ";
    if (value.substr(0, prefix.size()) != prefix)
        return "";
    return string(value.substr(prefix.size()));
}

string ThreadsJson(const Vector<string>& refs) {
    string json = "[";
    for (size_t i = 0; i < refs.Size(); ++i) {
        if (i > 0)
            json += ",";
        json += "\"" + refs[i] + "\"";
    }
    json += "]";
    return json;
}

Vector<ShopItem> ShopCatalog() {
    Vector<ShopItem> items;
    ifstream file(Environment("SHOP_CATALOG"));
    string line;
    while (getline(file, line)) {
        size_t first = line.find('\t');
        if (first == string::npos)
            continue;
        size_t second = line.find('\t', first + 1);
        if (second == string::npos)
            continue;
        items.PushBack(ShopItem{ line.substr(0, first), line.substr(first + 1, second - first - 1),
                                 line.substr(second + 1) });
    }
    return items;
}

string ReadBinary(const string& path) {
    ifstream file(path, ios::binary);
    if (!file)
        return "";
    return string(istreambuf_iterator<char>(file), istreambuf_iterator<char>());
}

static int CurrentSeed() {
    int span = 16378 - 100 + 1;
    int minutes = Now() / 60;
    return 100 + ((minutes % span) + span) % span;
}

static string Procedural(int seed) {
    unsigned state = unsigned(seed);
    string hex = "0123456789abcdef";
    string out;
    for (int i = 0; i < 12; ++i) {
        state = state * 1664525u + 1013904223u;
        out += hex[(state >> 24) & 15u];
    }
    return out;
}

string ProceduralFlag() {
    int seed = CurrentSeed();
    return "SSL_CTF{proc-" + to_string(seed) + "-" + Procedural(seed) + "}";
}

}  // namespace coursework::web
