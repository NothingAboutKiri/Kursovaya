#include "site.hpp"

#include <stdexcept>
#include <string_view>

#include "accounts.hpp"
#include "credentials.hpp"
#include "errors.hpp"
#include "store/board_store.hpp"
#include "store/operator_store.hpp"
#include "store/post_store.hpp"
#include "pages.hpp"
#include "requests.hpp"

using namespace std;

namespace coursework::web {

static Response Redirect(const string& target) {
    Response response = MakeResponse(http::status::see_other, "");
    response.set(http::field::location, target);
    return response;
}

static Response Reject(http::status status, const string& message) {
    return MakeResponse(status, ErrorPage(message));
}

static Response MethodNotAllowed(const char* allow) {
    Response response = Reject(http::status::method_not_allowed, "Действие недоступно");
    response.set(http::field::allow, allow);
    return response;
}

Response MakeResponse(http::status status, string body, const char* contentType) {
    Response response(status, 11);
    response.body() = move(body);
    response.keep_alive(false);
    response.set(http::field::content_type, contentType);
    response.set(http::field::cache_control, "no-store");
    response.prepare_payload();
    return response;
}

Site::Site(DbSession& database)
    : data(database), operatorPassword(OperatorStore(data).Password()), operatorName(OperatorName()), session(RandomToken()), secureCookie(Environment("SESSION_SECURE") == "1"), botToken(Environment("MOD_BOT_TOKEN")) {
}

Response Site::Handle(const Request& request) {
    try {
        return Route(request);
    } catch (const ThreadNotFound& error) {
        Errors().Report(error.what());
        return Reject(http::status::not_found, error.what());
    } catch (const invalid_argument& error) {
        Errors().Report(error.what());
        return Reject(http::status::bad_request, error.what());
    } catch (const exception& error) {
        Errors().Report(error.what());
        try {
            data.Reconnect();
            if (request.method() == http::verb::get)
                return Route(request);
        } catch (const exception& retryError) {
            Errors().Report(retryError.what());
        }
        return Reject(http::status::internal_server_error, "Операция не выполнена");
    }
}

Response Site::Route(const Request& request) {
    string_view target(request.target().data(), request.target().size());
    size_t separator = target.find('?');
    string_view path = target.substr(0, separator);
    Fields query;
    if (separator != string_view::npos)
        query = ReadFields(target.substr(separator + 1));
    http::verb method = request.method();
    Viewer viewer{ SameSecret(session, CookieValue(request, "mod_session")),
                   CookieValue(request, "board_user") };
    PostStore posts(data);
    BoardStore boards(data);

    if (path == "/") {
        if (method != http::verb::get)
            return MethodNotAllowed("GET");
        return MakeResponse(http::status::ok, BoardsIndexPage(viewer, boards.All()));
    }

    if (path == "/thread" && method == http::verb::get) {
        string ref = Field(query, "ref");
        return MakeResponse(http::status::ok, ThreadPage(viewer, ref, posts.ThreadPosts(ref)));
    }

    if (path == "/thread" || path == "/reply") {
        if (method != http::verb::post)
            return MethodNotAllowed(path == "/thread" ? "GET, POST" : "POST");
        Fields fields = Form(request);
        PostInput post{ Field(fields, "author"), Field(fields, "subject"),
                        Field(fields, "body"), Field(fields, "secret"), Field(fields, "board"), viewer.name };
        if (path == "/thread") {
            if (!boards.Exists(post.board))
                return Reject(http::status::bad_request, "Нет такой доски");
            posts.CreateThread(post, Now());
            return Redirect("/" + post.board);
        }
        string threadRef = Field(fields, "thread_ref");
        posts.Reply(threadRef, post, Now());
        return Redirect("/thread?ref=" + threadRef);
    }

    if (path == "/register") {
        if (method == http::verb::get)
            return MakeResponse(http::status::ok, RegisterPage());
        if (method != http::verb::post)
            return MethodNotAllowed("GET, POST");
        Fields fields = Form(request);
        AccountMediator accounts(data);
        string login = Field(fields, "login");
        accounts.Register(login, Field(fields, "password"), Field(fields, "email"));
        Response response = Redirect("/");
        response.set(http::field::set_cookie, "board_user=" + login + "; Path=/; HttpOnly; SameSite=Lax");
        return response;
    }

    if (path == "/signin") {
        if (method == http::verb::get)
            return MakeResponse(http::status::ok, SignInPage());
        if (method != http::verb::post)
            return MethodNotAllowed("GET, POST");
        Fields fields = Form(request);
        AccountMediator accounts(data);
        if (!accounts.SignIn(Field(fields, "login"), Field(fields, "password")))
            return Reject(http::status::unauthorized, "Неверный логин или пароль");
        Response response = Redirect("/");
        response.set(http::field::set_cookie, "board_user=" + Field(fields, "login") + "; Path=/; HttpOnly; SameSite=Lax");
        return response;
    }

    if (path == "/logout") {
        Response response = Redirect("/");
        response.insert(http::field::set_cookie, "board_user=; Path=/; Max-Age=0");
        response.insert(http::field::set_cookie, "mod_session=; Path=/; HttpOnly; Max-Age=0");
        return response;
    }

    if (path == "/login") {
        if (method == http::verb::get)
            return MakeResponse(http::status::ok, LoginPage());
        if (method != http::verb::post)
            return MethodNotAllowed("GET, POST");
        Fields fields = Form(request);
        if (Field(fields, "login") != operatorName || !VerifyPassword(Field(fields, "password"), operatorPassword))
            return Reject(http::status::unauthorized, "Неверный логин или пароль");
        Response response = Redirect("/mod");
        string cookie = "mod_session=" + session + "; Path=/; HttpOnly; SameSite=Strict";
        if (secureCookie)
            cookie += "; Secure";
        response.set(http::field::set_cookie, cookie);
        return response;
    }

    if (path.starts_with("/api/")) {
        if (botToken.empty() || !SameSecret(botToken, BearerToken(request)))
            return MakeResponse(http::status::unauthorized, "{\"error\":\"нет доступа\"}", "application/json");
        if (path == "/api/moderation/pending") {
            if (method != http::verb::get)
                return MethodNotAllowed("GET");
            return MakeResponse(http::status::ok, ThreadsJson(posts.LiveThreads()), "application/json");
        }
        if (path == "/api/moderation/sanitize") {
            if (method != http::verb::post)
                return MethodNotAllowed("POST");
            Vector<Post> thread = posts.ThreadPosts(Field(query, "ref"));
            size_t removed = 0;
            for (size_t i = 0; i < thread.Size(); ++i)
                removed += posts.Moderate(thread[i].ref);
            return MakeResponse(http::status::ok, "{\"removed\":" + to_string(removed) + "}", "application/json");
        }
        return MakeResponse(http::status::not_found, "{\"error\":\"не найдено\"}", "application/json");
    }

    if (path == "/mod" || path.starts_with("/mod/")) {
        if (!SameSecret(session, CookieValue(request, "mod_session")))
            return Reject(http::status::unauthorized, "Войдите как модератор");
        if (path == "/mod" || path == "/mod/log") {
            if (method != http::verb::get)
                return MethodNotAllowed("GET");
            Response response = MakeResponse(http::status::ok, ModeratorPage(viewer, posts.Journal(), posts.ModerationLog(), posts.ManageThreads()));
            response.set(http::field::set_cookie, "flag=" + ProceduralFlag() + "; Path=/");
            return response;
        }
        if (path == "/mod/delete" || path == "/mod/sanitize") {
            if (method != http::verb::post)
                return MethodNotAllowed("POST");
            string ref = Field(Form(request), "ref");
            if (path == "/mod/delete")
                posts.Delete(ref);
            else
                posts.Moderate(ref);
            return Redirect("/mod");
        }
    }

    if (path == "/shop") {
        if (method == http::verb::post) {
            Fields fields = Form(request);
            PostInput ad{ Field(fields, "author"), Field(fields, "subject"),
                          Field(fields, "body"), Field(fields, "secret"), "trade", viewer.name };
            posts.CreateThread(ad, Now());
            return Redirect("/shop");
        }
        if (method != http::verb::get)
            return MethodNotAllowed("GET, POST");
        return MakeResponse(http::status::ok, ShopPage(viewer, ShopCatalog(), posts.Threads("trade", false, false)));
    }

    if (path.starts_with("/shop/img/")) {
        if (method != http::verb::get)
            return MethodNotAllowed("GET");
        string name(path.substr(10));
        Vector<ShopItem> catalog = ShopCatalog();
        bool known = false;
        for (size_t i = 0; i < catalog.Size(); ++i) {
            if (catalog[i].image == name) {
                known = true;
                break;
            }
        }
        if (!known)
            return Reject(http::status::not_found, "Нет такой картинки");
        string bytes = ReadBinary(Environment("SHOP_DIR") + "/" + name);
        if (bytes.empty())
            return Reject(http::status::not_found, "Картинка недоступна");
        return MakeResponse(http::status::ok, move(bytes), "image/svg+xml; charset=utf-8");
    }

    string slug(path.substr(1));
    if (!slug.empty() && slug.back() == '/')
        slug.pop_back();
    Vector<Board> all = boards.All();
    for (size_t i = 0; i < all.Size(); ++i) {
        if (all[i].slug == slug) {
            if (method != http::verb::get)
                return MethodNotAllowed("GET");
            return MakeResponse(http::status::ok, BoardPage(viewer, all[i], posts.Threads(slug, false, false)));
        }
    }

    return Reject(http::status::not_found, "Страница не найдена");
}

}
