#include "coursework/accounts.hpp"

#include <stdexcept>

#include "coursework/credentials.hpp"
#include "coursework/store/user_store.hpp"

using namespace std;

namespace coursework {

bool EmailVerifier::Confirm(const string& email) {
    (void)email;
    return true;
}

AccountMediator::AccountMediator(DbSession& database)
    : data(database) {
}

void AccountMediator::Register(const string& login, const string& password, const string& email) {
    if (login.empty() || login.size() > 32)
        throw invalid_argument("Логин: от 1 до 32 символов");
    for (char symbol : login) {
        bool allowed = (symbol >= 'A' && symbol <= 'Z') || (symbol >= 'a' && symbol <= 'z') ||
                       (symbol >= '0' && symbol <= '9') || symbol == '_' || symbol == '-' || symbol == '.';
        if (!allowed)
            throw invalid_argument("Логин: только латиница, цифры и _-.");
    }
    if (password.size() < 6 || password.size() > 1024)
        throw invalid_argument("Пароль: минимум 6 символов");
    if (email.empty() || email.size() > 128)
        throw invalid_argument("Укажите email");
    if (!verifier.Confirm(email))
        throw invalid_argument("Не удалось подтвердить email");
    PasswordRecord record = StorePassword(password);
    UserStore users(data);
    if (!users.Create(login, email, record))
        throw invalid_argument("Логин уже занят");
}

bool AccountMediator::SignIn(const string& login, const string& password) {
    PasswordRecord record;
    UserStore users(data);
    if (!users.Find(login, record))
        return false;
    return VerifyPassword(password, record);
}

}  // namespace coursework
