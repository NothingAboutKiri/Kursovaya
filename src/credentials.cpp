#include "coursework/credentials.hpp"

#include <charconv>
#include <cstdlib>
#include <stdexcept>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

using namespace std;

namespace coursework {

static string Hex(const unsigned char* bytes, size_t count) {
    string digits = "0123456789abcdef";
    string result;
    for (size_t i = 0; i < count; ++i) {
        result += digits[bytes[i] / 16];
        result += digits[bytes[i] % 16];
    }
    return result;
}

static string DerivePassword(string_view password, const string& saltText) {
    unsigned char salt[16];
    if (saltText.size() != sizeof(salt) * 2)
        throw runtime_error("Неверная соль пароля");
    for (size_t i = 0; i < sizeof(salt); ++i) {
        const char* begin = saltText.data() + i * 2;
        from_chars_result result = from_chars(begin, begin + 2, salt[i], 16);
        if (result.ec != errc{} || result.ptr != begin + 2)
            throw runtime_error("Неверная соль пароля");
    }
    int length = password.size();
    unsigned char key[32];
    if (PKCS5_PBKDF2_HMAC(password.data(), length, salt, sizeof(salt), 600000,
                          EVP_sha256(), sizeof(key), key) != 1) {
        throw runtime_error("Не удалось вычислить хеш пароля");
    }
    return Hex(key, sizeof(key));
}

string Environment(const char* name) {
    const char* value = getenv(name);
    if (value)
        return value;
    return "";
}

string OperatorName() {
    string name = Environment("MOD_USERNAME");
    return name.empty() ? "moderator" : name;
}

string RequiredSecret(const char* name) {
    string value = Environment(name);
    if (value.empty() || value.size() > 1024)
        throw runtime_error(string("Задайте ") + name);
    return value;
}

string RandomToken() {
    unsigned char bytes[32];
    if (RAND_bytes(bytes, sizeof(bytes)) != 1) {
        throw runtime_error("Не удалось создать токен");
    }
    return Hex(bytes, sizeof(bytes));
}

string Sha256(string_view value) {
    unsigned char bytes[32];
    unsigned int length = 0;
    if (EVP_Digest(value.data(), value.size(), bytes, &length, EVP_sha256(), nullptr) != 1) {
        throw runtime_error("Не удалось вычислить SHA-256");
    }
    return Hex(bytes, length);
}

string Tripcode(string_view secret) {
    if (secret.empty())
        return "";
    return Sha256(secret).substr(0, 32);
}

bool SameSecret(string_view first, string_view second) {
    return first.size() == second.size() &&
           CRYPTO_memcmp(first.data(), second.data(), first.size()) == 0;
}

PasswordRecord StorePassword(string_view password) {
    if (password.empty() || password.size() > 1024)
        throw invalid_argument("Неверная длина пароля");
    string salt = RandomToken().substr(0, 32);
    return PasswordRecord{ salt, DerivePassword(password, salt) };
}

bool VerifyPassword(string_view password, const PasswordRecord& record) {
    return !password.empty() && password.size() <= 1024 &&
           SameSecret(DerivePassword(password, record.salt), record.hash);
}

}  // namespace coursework
