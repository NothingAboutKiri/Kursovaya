#pragma once

#include <string>
#include <string_view>

using namespace std;

namespace coursework {

struct PasswordRecord {
    string salt;
    string hash;
};

string Environment(const char* name);
string OperatorName();
string RequiredSecret(const char* name);
string RandomToken();
string Sha256(string_view value);
string Tripcode(string_view secret);
bool SameSecret(string_view first, string_view second);
PasswordRecord StorePassword(string_view password);
bool VerifyPassword(string_view password, const PasswordRecord& record);

}  // namespace coursework
