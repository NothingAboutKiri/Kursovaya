#pragma once

#include <filesystem>
#include "coursework/database.hpp"

using namespace std;

namespace coursework {
void WriteJournal(const filesystem::path& path, const Vector<Post>& posts);
Vector<Post> ReadJournal(const filesystem::path& path);
}  // namespace coursework
