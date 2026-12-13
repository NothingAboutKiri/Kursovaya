#pragma once

#include <string>
#include <string_view>

#include "coursework/database.hpp"
#include "coursework/util/vector.h"

using namespace std;

namespace coursework::web {

struct Viewer {
    bool moderator = false;
    string name;
};

struct ShopItem {
    string image;
    string title;
    string desc;
};

string BoardsIndexPage(const Viewer& viewer, const Vector<Board>& boards);
string BoardPage(const Viewer& viewer, const Board& board, const Vector<Thread>& threads);
string ThreadPage(const Viewer& viewer, const string& threadRef, const Vector<Post>& posts);
string LoginPage();
string RegisterPage();
string SignInPage();
string ModeratorPage(const Viewer& viewer, const Vector<Post>& posts, const Vector<LogEntry>& log);
string ShopPage(const Viewer& viewer, const Vector<ShopItem>& items, const Vector<Thread>& sellers);
string ErrorPage(string_view text);

}  // namespace coursework::web
