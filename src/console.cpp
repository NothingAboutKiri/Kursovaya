#include <filesystem>
#include <iostream>
#include <string>

#include "coursework/credentials.hpp"
#include "coursework/db/db_session.hpp"
#include "coursework/errors.hpp"
#include "coursework/journal.hpp"
#include "coursework/store/board_store.hpp"
#include "coursework/store/operator_store.hpp"
#include "coursework/store/post_store.hpp"

using namespace std;

namespace coursework {

static string Ask(const string& label) {
    cout << label << flush;
    string answer;
    if (!getline(cin, answer))
        throw runtime_error("Ввод завершён");
    return answer;
}

static void ShowPost(const Post& post) {
    cout << post.ref << " тред=" << post.threadRef
         << (post.deleted ? " [удалён]" : "") << (post.flagged ? " [помечен]" : "")
         << " " << post.author << " " << post.tripcode << " " << post.subject << '\n'
         << post.body << '\n';
}

static void ShowPosts(const Vector<Post>& posts) {
    if (posts.Size() == 0)
        cout << "Записи не найдены\n";
    for (size_t i = 0; i < posts.Size(); ++i) ShowPost(posts[i]);
}

static PostInput InputPost(bool thread) {
    PostInput post;
    post.author = Ask("Автор: ");
    if (thread)
        post.subject = Ask("Тема: ");
    post.body = Ask("Текст: ");
    post.secret = Ask("Секрет трипкода: ");
    post.board = "tavern";
    return post;
}

static Search ReadSearch() {
    Search search;
    string field = Ask("Ключ (ref, thread, trip, text): ");
    string value = Ask("Значение: ");
    if (field == "ref")
        search.ref = value;
    else if (field == "thread")
        search.threadRef = value;
    else if (field == "trip")
        search.tripcode = value;
    else if (field == "text")
        search.text = value;
    else
        throw invalid_argument("Неизвестный ключ");
    return search;
}

static Search ReadFilter() {
    Search search;
    string filter = Ask("Фильтр (flagged, text): ");
    if (filter == "flagged")
        search.flagged = true;
    else if (filter == "text")
        search.text = Ask("Подстрока: ");
    else
        throw invalid_argument("Неизвестный фильтр");
    return search;
}

static void ChangePost(PostStore& data, bool edit) {
    Search search;
    search.ref = Ask("Ссылка (ref) сообщения: ");
    Vector<Post> posts = data.Find(search);
    if (posts.Size() == 0)
        throw runtime_error("Запись не найдена");
    ShowPost(posts[0]);
    string body;
    if (edit)
        body = Ask("Новый текст: ");
    if (Ask("Подтвердить (да): ") != "да")
        return;
    bool changed = edit ? data.Edit(search.ref, body) : data.Delete(search.ref);
    if (!changed)
        throw runtime_error("Запись больше недоступна");
    cout << "Изменение сохранено\n";
}

static void ShowThreads(PostStore& data) {
    string field = Ask("Поле (bump, replies): ");
    string direction = Ask("Порядок (asc, desc): ");
    if ((field != "bump" && field != "replies") || (direction != "asc" && direction != "desc")) {
        throw invalid_argument("Неверные параметры сортировки");
    }
    Vector<Thread> threads = data.Threads("tavern", field == "replies", direction == "asc");
    for (size_t i = 0; i < threads.Size(); ++i) {
        const Thread& thread = threads[i];
        cout << thread.ref << " " << thread.subject << " ответов=" << thread.replies << '\n';
    }
}

static void RunCommand(PostStore& data, const string& command, const filesystem::path& journal) {
    if (command == "1") {
        ShowPosts(data.Find(Search{}));
    } else if (command == "2") {
        string ref = data.CreateThread(InputPost(true), Now());
        cout << "Тред " << ref << " сохранён\n";
    } else if (command == "3") {
        string parent = Ask("Ссылка (ref) треда: ");
        data.Reply(parent, InputPost(false), Now());
        cout << "Ответ сохранён\n";
    } else if (command == "4" || command == "5") {
        ChangePost(data, command == "4");
    } else if (command == "6") {
        ShowPosts(data.Find(ReadSearch()));
    } else if (command == "7") {
        ShowThreads(data);
    } else if (command == "8") {
        ShowPosts(data.Find(ReadFilter()));
    } else if (command == "9") {
        Vector<Post> posts = data.Journal();
        WriteJournal(journal, posts);
        cout << "В журнале записей: " << posts.Size() << '\n';
    } else if (command == "10") {
        ShowPosts(ReadJournal(journal));
    } else if (command == "11") {
        size_t removed = data.Moderate(Ask("Ссылка (ref) сообщения: "));
        cout << "Удалено слов: " << removed << '\n';
    } else {
        throw invalid_argument("Неизвестная команда");
    }
}

int RunConsole(int argc, char** argv) {
    if (argc > 2 || (argc == 2 && string_view(argv[1]).starts_with("--"))) {
        throw invalid_argument("Использование: coursework [каталог журнала]");
    }
    string supplied = Ask("Пароль оператора: ");
    PgSession session;
    OperatorStore operators(session);
    if (!VerifyPassword(supplied, operators.Password()))
        throw runtime_error("Неверный пароль");

    BoardStore(session).SeedFromFile(Environment("BOARDS_CATALOG"));
    PostStore data(session);
    filesystem::path directory = argc == 2 ? argv[1] : ".";
    filesystem::create_directories(directory);
    filesystem::path journal = directory / "moderation.json";
    while (cin) {
        cout << "1 Просмотр\n2 Тред\n3 Ответ\n4 Правка\n5 Удаление\n6 Поиск\n"
             << "7 Сортировка\n8 Фильтр\n9 Записать журнал\n10 Прочитать журнал\n11 Модерация\n0 Выход\n"
             << "Команда: " << flush;
        string command;
        if (!getline(cin, command) || command == "0")
            break;
        try {
            RunCommand(data, command, journal);
        } catch (const exception& error) {
            Errors().Report(error.what());
        }
    }
    return 0;
}

}  // namespace coursework
