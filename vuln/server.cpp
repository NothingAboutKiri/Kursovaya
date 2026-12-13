#include <chrono>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>

#include "coursework/credentials.hpp"
#include "coursework/errors.hpp"
#include "coursework/store/board_store.hpp"
#include "site.hpp"

using namespace std;

namespace coursework::web {

const int MaxDatabaseAttempts = 60;

int RunWeb(int argc, char** argv) {
    if (argc % 2 == 0)
        throw invalid_argument("Укажите значения параметров");
    string host = "127.0.0.1";
    unsigned short port = 8080;
    for (int i = 1; i < argc; i += 2) {
        string option = argv[i];
        string value = argv[i + 1];
        if (option == "--host") {
            host = value;
        } else if (option == "--port") {
            PostId parsedPort = ReadId(value, true);
            if (parsedPort > 65535)
                throw invalid_argument("Неверный порт");
            port = parsedPort;
        } else if (option != "--profile" || value != "vuln") {
            throw invalid_argument("Поддерживаются --host, --port и --profile vuln");
        }
    }

    unique_ptr<PgSession> data;
    for (int attempt = 1;; ++attempt) {
        try {
            data = make_unique<PgSession>();
            break;
        } catch (const exception& error) {
            if (attempt >= MaxDatabaseAttempts)
                throw;
            Errors().Report("Postgres недоступен, попытка " + to_string(attempt) + ": " + error.what());
            this_thread::sleep_for(chrono::seconds(1));
        }
    }
    BoardStore(*data).SeedFromFile(Environment("BOARDS_CATALOG"));
    Site site(*data);
    StartServer(site, host, port);
    return 0;
}

}  // namespace coursework::web
