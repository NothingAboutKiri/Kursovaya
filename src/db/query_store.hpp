#pragma once
#include <string>

#include "util/map.h"

using namespace std;


class QueryStore {
public:
    QueryStore(const string& directory);
    const string& Get(const string& name) const;
    int Count() const;

private:
    Map<string, string> queries;
};

