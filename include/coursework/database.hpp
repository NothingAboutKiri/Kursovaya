#pragma once

#include <stdexcept>
#include <string>

#include "coursework/credentials.hpp"
#include "coursework/util/vector.h"

using namespace std;

namespace coursework {

using PostId = int;
using Timestamp = int;

struct PostInput {
    string author;
    string subject;
    string body;
    string secret;
    string board;
    string authorLogin;
};

struct Board {
    string section;
    string slug;
    string title;
    string desc;
};

struct Post {
    string ref;
    string threadRef;
    Timestamp created;
    bool deleted;
    bool flagged;
    bool hidden;
    string author;
    string subject;
    string body;
    string tripcode;
    string board;
};

struct Thread {
    string ref;
    Timestamp activity;
    int replies;
    string subject;
};

struct LogEntry {
    Timestamp at;
    string action;
    string operatorName;
    string threadRef;
    string subject;
};

struct Search {
    string ref;
    string threadRef;
    bool flagged = false;
    string tripcode;
    string text;
};

class ThreadNotFound : public runtime_error {
public:
    using runtime_error::runtime_error;
};

PostId ReadId(const string& text, bool allowZero = false);
Timestamp Now();

}  // namespace coursework
