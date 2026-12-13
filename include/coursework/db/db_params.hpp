#pragma once
#include <string>

#include "coursework/util/vector.h"

using namespace std;

namespace coursework {

class DbParams {
public:
    void Add(const string& value);
    void Add(int value);
    int Count() const;
    const Vector<string>& Values() const;

private:
    Vector<string> values;
};

}  // namespace coursework
