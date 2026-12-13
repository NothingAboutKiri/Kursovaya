#include <exception>
#include <iostream>

#include "coursework/errors.hpp"

using namespace std;

namespace coursework {
int RunConsole(int argc, char** argv);
}

int main(int argc, char** argv) {
    try {
        return coursework::RunConsole(argc, argv);
    } catch (const exception& error) {
        coursework::Errors().Report(error.what());
        return 1;
    }
}
