#pragma once

#include <boost/beast/http.hpp>

#include "coursework/database.hpp"
#include "coursework/db/db_session.hpp"

using namespace std;

namespace coursework::web {

namespace http = boost::beast::http;
using Request = http::request<http::string_body>;
using Response = http::response<http::string_body>;

class Site {
public:
    Site(DbSession& data);
    Response Handle(const Request& request);

private:
    Response Route(const Request& request);
    DbSession& data;
    PasswordRecord operatorPassword;
    string operatorName;
    string session;
    bool secureCookie;
    string botToken;
};

Response MakeResponse(http::status status, string body,
                      const char* contentType = "text/html; charset=utf-8");
void StartServer(Site& site, const string& host, unsigned short port);
int RunWeb(int argc, char** argv);

}  // namespace coursework::web
