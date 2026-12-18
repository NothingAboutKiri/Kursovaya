#include "pages.hpp"

#include <string_view>

using namespace std;

namespace coursework::web {

static string EscapeTitle(string_view text) {
    string escaped;
    for (char c : text) {
        switch (c) {
            case '<':
                escaped += "&lt;";
                break;
            case '>':
                escaped += "&gt;";
                break;
            default:
                escaped += c;
        }
    }
    return escaped;
}

static const char* const Dice = R"svg(<svg width="40" height="40" viewBox="0 0 100 100" aria-hidden="true" style="vertical-align:middle">
<polygon points="50,5 90,28 90,72 50,95 10,72 10,28" fill="#7a2a12" stroke="#E6B450" stroke-width="5"/>
<polygon points="50,24 72,66 28,66" fill="none" stroke="#E6B450" stroke-width="3"/>
<text x="50" y="59" text-anchor="middle" font-size="26" font-weight="700" fill="#F5ECD7">1</text>
<text x="50" y="20" text-anchor="middle" font-size="11" fill="#E6B450">1</text>
<text x="24" y="52" text-anchor="middle" font-size="11" fill="#E6B450">1</text>
<text x="76" y="52" text-anchor="middle" font-size="11" fill="#E6B450">1</text>
</svg>)svg";

static const char* const Styles = R"css(<style>
body{margin:0;background:#E9DFC6;color:#3b2a17;font-family:Verdana,Tahoma,Arial,sans-serif;font-size:12px}
a{color:#922610;text-decoration:none}
a:hover{color:#E69A28;text-decoration:underline}
.head{background:#58180D;color:#F5ECD7;padding:8px 14px;display:flex;align-items:center;justify-content:space-between;gap:10px;flex-wrap:wrap;border-bottom:3px solid #E69A28}
.head .brand{display:flex;align-items:center;gap:10px;color:#F5ECD7;font-family:Georgia,"Times New Roman",serif;font-size:21px;font-weight:bold}
.head .brand small{display:block;font-size:11px;color:#E0C79A;font-weight:normal;font-family:Verdana,sans-serif}
.head .nav a{color:#F0D9A8;margin-left:12px}
.head .nav a:hover{color:#fff}
.head .who{color:#F0D9A8;margin-left:12px}
.head .regbtn{border:1px solid #E69A28;background:#7a2a12;color:#F5ECD7;padding:2px 8px;margin-left:12px}
.head .regbtn:hover{background:#8f3418;text-decoration:none;color:#fff}
.wrap{max-width:960px;margin:12px auto;padding:0 10px 50px}
.forum{width:100%;border-collapse:collapse;border:1px solid #7a5a37;background:#F5ECD7;margin-bottom:14px}
.forum caption{text-align:left;background:#D8C79E;color:#58180D;font-weight:bold;padding:6px 10px;border:1px solid #7a5a37;border-bottom:none;font-family:Georgia,serif;font-size:14px}
.forum th{background:#58180D;color:#F5ECD7;text-align:left;padding:5px 10px;font-size:12px}
.forum th.num,.forum td.num{text-align:center;width:90px;white-space:nowrap}
.forum td{padding:7px 10px;border-top:1px solid #D9C7A0;vertical-align:top}
.forum tr:nth-child(even) td{background:#EFE4C8}
.forum td.num{color:#7a5a37}
.topic{color:#58180D;font-weight:bold;font-size:13px}
.post{border:1px solid #7a5a37;background:#F5ECD7;margin:10px 0}
.post .bar{background:#D8C79E;color:#58180D;padding:4px 10px;border-bottom:1px solid #b79a5e;font-size:12px;overflow:hidden}
.post .bar .name{color:#3f7d2f;font-weight:bold}
.post .bar .trip{color:#6b7a2e}
.post .bar .num{color:#7a5a37;float:right}
.post .bar .tag{color:#922610;font-weight:bold}
.post .bar .subject{color:#58180D;font-weight:bold}
.post .body{padding:9px 11px;white-space:pre-wrap;overflow-wrap:anywhere;color:#1d1206}
.box{border:1px solid #7a5a37;background:#F5ECD7;margin:12px 0}
.box .bar{background:#D8C79E;color:#58180D;font-weight:bold;padding:5px 10px;border-bottom:1px solid #b79a5e;font-family:Georgia,serif}
.box .in{padding:10px}
.pf td{padding:3px 6px;vertical-align:top;color:#6b4e2e}
input[type=text],input[type=password],input[type=email],textarea{border:1px solid #b09a6a;background:#FBF6E7;color:#000;font-family:inherit;font-size:12px;padding:3px 5px}
.pf input[type=text],.pf input[type=password],.pf input[type=email]{width:260px}
textarea{width:100%;max-width:520px;height:90px}
.btn{border:1px solid #7a5a37;background:#D8C79E;color:#2b1d0e;font-family:inherit;font-size:12px;font-weight:bold;padding:3px 14px;cursor:pointer}
.btn:hover{background:#cdb98a}
.empty{color:#8a7350;padding:10px}
.newlink{margin:0 0 10px}
.shop{display:grid;grid-template-columns:repeat(auto-fill,minmax(220px,1fr));gap:12px;margin:12px 0}
.lot{border:1px solid #7a5a37;background:#F5ECD7;display:flex;flex-direction:column}
.lotimg{width:100%;height:180px;object-fit:cover;border-bottom:1px solid #b79a5e;display:block}
.lotbody{padding:8px 10px}
.lottitle{color:#58180D;font-weight:bold;margin-bottom:4px}
.lotdesc{color:#3b2a17}
.lotbuy{margin-top:8px;color:#6b4e2e;border-top:1px dotted #c9ad6a;padding-top:6px}
.board{color:#58180D;font-weight:bold;font-size:13px}
.bdesc{color:#6b533a}
.crumb{margin:0 0 10px;color:#6b4e2e}
</style>)css";

class PageBuilder {
public:
    PageBuilder(string_view title, const Viewer& viewer = {})
        : content(string("<!doctype html><html lang=\"ru\"><meta charset=\"utf-8\">"
                         "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\"><title>") +
                  EscapeTitle(title) + "</title>" + Styles +
                  "<body><div class=\"head\"><a class=\"brand\" href=\"/\">" + Dice +
                  "<span>Таверна приключенцев<small>доска искателей приключений</small></span></a>"
                  "<div class=\"nav\"><a href=\"/\">Доска</a><a href=\"/shop\">Лавка</a>" +
                  Account(viewer) +
                  "</div></div><div class=\"wrap\">") {
    }

    PageBuilder& Add(string_view html) {
        content += html;
        return *this;
    }

    PageBuilder& Text(string_view text) {
        content += text;
        return *this;
    }

    string Build() {
        return content + "</div></body></html>";
    }

private:
    static string Account(const Viewer& viewer) {
        if (viewer.moderator) {
            return "<a href=\"/mod\">Модерация</a><a href=\"/logout\">Выход</a>";
        }
        if (!viewer.name.empty()) {
            return "<span class=\"who\">\xE2\x9A\x94 " + EscapeTitle(viewer.name) +
                   "</span><a href=\"/logout\">Выход</a>";
        }
        return "<a href=\"/signin\">Вход</a><a class=\"regbtn\" href=\"/register\">Регистрация</a>";
    }

    string content;
};

static PageBuilder& AddPosts(PageBuilder& page, const Vector<Post>& posts) {
    for (size_t i = 0; i < posts.Size(); ++i) {
        const Post& post = posts[i];
        page.Add("<div class=\"post\"><div class=\"bar\"><span class=\"num\">№" + to_string(i + 1) + "</span>");
        if (!post.subject.empty())
            page.Add("<span class=\"subject\">").Text(post.subject).Add("</span> ");
        page.Add("<span class=\"name\">").Text(post.author).Add("</span>");
        if (!post.tripcode.empty())
            page.Add(" <span class=\"trip\">!").Text(post.tripcode).Add("</span>");
        if (post.flagged)
            page.Add(" <span class=\"tag\">[помечено]</span>");
        if (post.deleted)
            page.Add(" <span class=\"tag\">[удалено]</span>");
        page.Add("</div><div class=\"body\">").Text(post.body).Add("</div></div>");
    }
    return page;
}

static PageBuilder& AddPostFields(PageBuilder& page) {
    return page.Add(R"html(
        <tr><td>Имя</td><td><input type="text" name="author" maxlength="32" placeholder="Аноним"></td></tr>
        <tr><td>Трип</td><td><input type="password" name="secret" placeholder="секрет -> печать-хеш"></td></tr>
        <tr><td>Текст</td><td><textarea name="body" required></textarea></td></tr>
    )html");
}

string BoardsIndexPage(const Viewer& viewer, const Vector<Board>& boards) {
    PageBuilder page("Таверна приключенцев — доски", viewer);
    string section;
    bool open = false;
    for (size_t i = 0; i < boards.Size(); ++i) {
        const Board& board = boards[i];
        if (board.section != section) {
            if (open)
                page.Add("</table>");
            section = board.section;
            page.Add("<table class=\"forum\"><caption>").Text(section).Add("</caption><tr><th>Доска</th><th>Описание</th></tr>");
            open = true;
        }
        page.Add("<tr><td><a class=\"board\" href=\"/").Text(board.slug).Add("\">/").Text(board.slug).Add("/ &mdash; ")
            .Text(board.title).Add("</a></td><td class=\"bdesc\">").Text(board.desc).Add("</td></tr>");
    }
    if (open)
        page.Add("</table>");
    if (boards.Size() == 0)
        page.Add("<p class=\"empty\">Досок нет.</p>");
    return page.Build();
}

string BoardPage(const Viewer& viewer, const Board& board, const Vector<Thread>& threads) {
    PageBuilder page("/" + board.slug + "/ — " + board.title, viewer);
    page.Add("<p class=\"crumb\"><a href=\"/\">&larr; все доски</a></p>");
    page.Add("<p class=\"newlink\"><a href=\"#new\">+ Открыть новую тему</a></p>"
             "<table class=\"forum\"><caption>/")
        .Text(board.slug)
        .Add("/ &mdash; ")
        .Text(board.title)
        .Add("</caption><tr><th>Тема</th><th class=\"num\">Ответов</th></tr>");
    if (threads.Size() == 0)
        page.Add("<tr><td colspan=\"2\" class=\"empty\">Пока пусто — открой первую тему ниже.</td></tr>");
    for (size_t i = 0; i < threads.Size(); ++i) {
        const Thread& thread = threads[i];
        page.Add("<tr><td><a class=\"topic\" href=\"/thread?ref=").Text(thread.ref).Add("\">")
            .Text(thread.subject.empty() ? "Тема №" + to_string(i + 1) : thread.subject)
            .Add("</a></td><td class=\"num\">" + to_string(thread.replies) + "</td></tr>");
    }
    page.Add("</table><div class=\"box\" id=\"new\"><div class=\"bar\">Новая тема</div><div class=\"in\">"
             "<form action=\"/thread\" method=\"post\"><input type=\"hidden\" name=\"board\" value=\"")
        .Text(board.slug)
        .Add("\"><table class=\"pf\">"
             "<tr><td>Тема</td><td><input type=\"text\" name=\"subject\" maxlength=\"64\" placeholder=\"пусто -> по первым словам\"></td></tr>");
    AddPostFields(page);
    page.Add("</table><button class=\"btn\">Создать тему</button></form></div></div>");
    return page.Build();
}

string ThreadPage(const Viewer& viewer, const string& threadRef, const Vector<Post>& posts) {
    string title = posts.Size() > 0 && !posts[0].subject.empty() ? posts[0].subject : "Тема";
    string board = posts.Size() > 0 ? posts[0].board : "";
    PageBuilder page(title, viewer);
    page.Add("<p class=\"crumb\"><a href=\"/\">&larr; все доски</a>");
    if (!board.empty())
        page.Add(" &middot; <a href=\"/").Text(board).Add("\">/").Text(board).Add("/</a>");
    page.Add("</p>");
    AddPosts(page, posts);
    page.Add(
        "<div class=\"box\"><div class=\"bar\">Ответить</div><div class=\"in\">"
        "<form action=\"/reply\" method=\"post\"><input type=\"hidden\" name=\"thread_ref\" value=\"" +
        threadRef + "\"><table class=\"pf\">");
    AddPostFields(page);
    page.Add("</table><button class=\"btn\">Ответить</button></form></div></div>");
    return page.Build();
}

string LoginPage() {
    PageBuilder page("Вход модератора");
    page.Add(R"html(<div class="box"><div class="bar">Вход модератора</div><div class="in">
        <form action="/login" method="post"><table class="pf">
        <tr><td>Логин</td><td><input type="text" name="login" required></td></tr>
        <tr><td>Пароль</td><td><input type="password" name="password" required></td></tr>
        </table><button class="btn">Войти</button></form></div></div>)html");
    return page.Build();
}

string RegisterPage() {
    PageBuilder page("Регистрация");
    page.Add(R"html(<div class="box"><div class="bar">Регистрация</div><div class="in">
        <p>Заведи имя в таверне — или пиши анонимно.</p>
        <form action="/register" method="post"><table class="pf">
        <tr><td>Логин</td><td><input type="text" name="login" maxlength="32" required></td></tr>
        <tr><td>Email</td><td><input type="email" name="email" maxlength="128" required></td></tr>
        <tr><td>Пароль</td><td><input type="password" name="password" minlength="6" required></td></tr>
        </table><button class="btn">Зарегистрироваться</button></form></div></div>)html");
    return page.Build();
}

string SignInPage() {
    PageBuilder page("Вход");
    page.Add(R"html(<div class="box"><div class="bar">Вход</div><div class="in">
        <form action="/signin" method="post"><table class="pf">
        <tr><td>Логин</td><td><input type="text" name="login" maxlength="32" required></td></tr>
        <tr><td>Пароль</td><td><input type="password" name="password" required></td></tr>
        </table><button class="btn">Войти</button></form></div></div>)html");
    return page.Build();
}

string ModeratorPage(const Viewer& viewer, const Vector<Post>& posts, const Vector<LogEntry>& log, const Vector<Thread>& threads) {
    PageBuilder page("Журнал модерации", viewer);
    page.Add("<table class=\"forum\"><caption>Управление тредами</caption><tr><th>Тред</th><th>Действия</th></tr>");
    if (threads.Size() == 0)
        page.Add("<tr><td colspan=\"2\" class=\"empty\">Живых тредов нет.</td></tr>");
    for (size_t i = 0; i < threads.Size(); ++i) {
        const Thread& thread = threads[i];
        page.Add("<tr><td><a href=\"/thread?ref=").Text(thread.ref).Add("\">")
            .Text(thread.subject.empty() ? "тред" : thread.subject).Add("</a></td><td>")
            .Add("<form method=\"post\" action=\"/mod/sanitize\" style=\"display:inline\"><input type=\"hidden\" name=\"ref\" value=\"").Text(thread.ref)
            .Add("\"><button>Чистка</button></form> ")
            .Add("<form method=\"post\" action=\"/mod/delete\" style=\"display:inline\"><input type=\"hidden\" name=\"ref\" value=\"").Text(thread.ref)
            .Add("\"><button>Удалить</button></form></td></tr>");
    }
    page.Add("</table>");
    page.Add("<table class=\"forum\"><caption>Действия модерации (оператор &rarr; пост)</caption>"
             "<tr><th>Действие</th><th>Оператор</th><th>Пост</th></tr>");
    if (log.Size() == 0)
        page.Add("<tr><td colspan=\"3\" class=\"empty\">Действий пока нет.</td></tr>");
    for (size_t i = 0; i < log.Size(); ++i) {
        const LogEntry& entry = log[i];
        page.Add("<tr><td>").Text(entry.action).Add("</td><td>").Text(entry.operatorName)
            .Add("</td><td><a href=\"/thread?ref=").Text(entry.threadRef).Add("\">")
            .Text(entry.subject.empty() ? "пост" : entry.subject).Add("</a></td></tr>");
    }
    page.Add("</table>");
    page.Add("<table class=\"forum\"><caption>Помеченные и удалённые записи</caption></table>");
    if (posts.Size() == 0)
        page.Add("<p class=\"empty\">Записей пока нет.</p>");
    AddPosts(page, posts);
    return page.Build();
}

string ShopPage(const Viewer& viewer, const Vector<ShopItem>& items, const Vector<Thread>& sellers) {
    PageBuilder page("Лавка диковин", viewer);
    page.Add("<table class=\"forum\"><caption>Лавка диковин — барахолка из проклятого треда</caption></table>");
    page.Add("<p class=\"newlink\"><a href=\"#new\">+ Разместить объявление</a></p>");
    if (items.Size() == 0)
        page.Add("<p class=\"empty\">Прилавок пуст.</p>");
    page.Add("<div class=\"shop\">");
    for (size_t i = 0; i < items.Size(); ++i) {
        const ShopItem& item = items[i];
        page.Add("<div class=\"lot\"><img class=\"lotimg\" loading=\"lazy\" alt=\"\" src=\"/shop/img/").Text(item.image).Add("\">");
        page.Add("<div class=\"lotbody\"><div class=\"lottitle\">").Text(item.title).Add("</div>");
        page.Add("<div class=\"lotdesc\">").Text(item.desc).Add("</div>");
        if (sellers.Size() > 0) {
            const Thread& seller = sellers[i % sellers.Size()];
            page.Add("<div class=\"lotbuy\">купить — писать продавцу в <a href=\"/thread?ref=").Text(seller.ref).Add("\">")
                .Text(seller.subject.empty() ? "тред" : seller.subject)
                .Add("</a></div>");
        }
        page.Add("</div></div>");
    }
    page.Add("</div>");
    page.Add("<table class=\"forum\"><caption>Объявления посетителей</caption><tr><th>Объявление</th><th class=\"num\">Ответов</th></tr>");
    if (sellers.Size() == 0)
        page.Add("<tr><td colspan=\"2\" class=\"empty\">Пока никто ничего не выставил — будь первым ниже.</td></tr>");
    for (size_t i = 0; i < sellers.Size(); ++i) {
        const Thread& ad = sellers[i];
        page.Add("<tr><td><a class=\"topic\" href=\"/thread?ref=").Text(ad.ref).Add("\">")
            .Text(ad.subject.empty() ? "Объявление №" + to_string(i + 1) : ad.subject)
            .Add("</a></td><td class=\"num\">" + to_string(ad.replies) + "</td></tr>");
    }
    page.Add("</table>");
    page.Add("<div class=\"box\" id=\"new\"><div class=\"bar\">Разместить объявление</div><div class=\"in\">"
             "<form action=\"/shop\" method=\"post\"><table class=\"pf\">"
             "<tr><td>Товар</td><td><input type=\"text\" name=\"subject\" maxlength=\"64\" placeholder=\"пусто -> по первым словам\"></td></tr>");
    AddPostFields(page);
    page.Add("</table><button class=\"btn\">Разместить</button></form></div></div>");
    return page.Build();
}

string ErrorPage(string_view text) {
    PageBuilder page("Ошибка");
    page.Add("<div class=\"box\"><div class=\"bar\">Ошибка</div><div class=\"in\">").Add(EscapeTitle(text)).Add("</div></div>");
    return page.Build();
}

}
