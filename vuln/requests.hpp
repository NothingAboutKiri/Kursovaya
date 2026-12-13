#pragma once

#include <string>
#include <string_view>

#include "coursework/util/map.h"
#include "coursework/util/vector.h"
#include "pages.hpp"
#include "site.hpp"

using namespace std;

namespace coursework::web {

using Fields = Map<string, string>;

Fields ReadFields(string_view text);
string Field(const Fields& fields, const string& name);
Fields Form(const Request& request);
string CookieValue(const Request& request, string_view name);
string BearerToken(const Request& request);
Vector<ShopItem> ShopCatalog();
string ReadBinary(const string& path);
string ThreadsJson(const Vector<string>& refs);
string ProceduralFlag();

}  // namespace coursework::web
