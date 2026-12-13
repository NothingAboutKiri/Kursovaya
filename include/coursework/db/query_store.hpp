#pragma once
#include <string>

#include "coursework/util/map.h"

using namespace std;

namespace coursework {

class QueryStore {
public:
    QueryStore(const string& directory);
    const string& Get(const string& name) const;
    int Count() const;

private:
    Map<string, string> queries;
};

}  // namespace coursework
