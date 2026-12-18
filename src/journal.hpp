#pragma once

#include <filesystem>
#include "database.hpp"

using namespace std;

void WriteJournal(const filesystem::path& path, const Vector<Post>& posts);
Vector<Post> ReadJournal(const filesystem::path& path);
