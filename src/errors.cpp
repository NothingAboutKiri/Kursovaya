#include "coursework/errors.hpp"

#include <iostream>

using namespace std;

namespace coursework {

void ErrorHub::Subscribe(ErrorObserver* observer) {
    observers.PushBack(observer);
}

void ErrorHub::Report(const string& message) {
    for (size_t i = 0; i < observers.Size(); ++i)
        observers[i]->OnError(message);
}

class ConsoleErrorObserver : public ErrorObserver {
public:
    void OnError(const string& message) override {
        cerr << "[ошибка] " << message << '\n';
    }
};

ErrorHub& Errors() {
    static ConsoleErrorObserver console;
    static ErrorHub hub;
    static bool subscribed = (hub.Subscribe(&console), true);
    (void)subscribed;
    return hub;
}

}  // namespace coursework
