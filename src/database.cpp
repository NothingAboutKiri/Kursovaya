#include "coursework/database.hpp"

#include <charconv>
#include <ctime>

using namespace std;

namespace coursework {

PostId ReadId(const string& text, bool allowZero) {
    PostId id;
    from_chars_result result = from_chars(text.data(), text.data() + text.size(), id);
    if (result.ec != errc{} || result.ptr != text.data() + text.size() || id < 0 || (!allowZero && id == 0))
        throw invalid_argument("Неверный ID");
    return id;
}

Timestamp Now() {
    Timestamp now = time(nullptr);
    if (now < 0)
        throw runtime_error("Не удалось прочитать время");
    return now;
}

}  // namespace coursework
