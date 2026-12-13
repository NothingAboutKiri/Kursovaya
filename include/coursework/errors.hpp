#pragma once
#include <string>

#include "coursework/util/vector.h"

using namespace std;

namespace coursework {

class ErrorObserver {
public:
    virtual ~ErrorObserver() {}
    virtual void OnError(const string& message) = 0;
};

class ErrorHub {
public:
    void Subscribe(ErrorObserver* observer);
    void Report(const string& message);

private:
    Vector<ErrorObserver*> observers;
};

ErrorHub& Errors();

}  // namespace coursework
