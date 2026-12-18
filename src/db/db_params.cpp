#include "db/db_params.hpp"

using namespace std;


void DbParams::Add(const string& value) {
    values.PushBack(value);
}

void DbParams::Add(int value) {
    values.PushBack(to_string(value));
}

int DbParams::Count() const {
    return int(values.Size());
}

const Vector<string>& DbParams::Values() const {
    return values;
}

