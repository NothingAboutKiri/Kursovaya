#include <exception>
#include <iostream>

#include "errors.hpp"

using namespace std;

int RunConsole(int argc, char** argv);

int main(int argc, char** argv) {
    try {
        return RunConsole(argc, argv);
    } catch (const exception& error) {
        Errors().Report(error.what());
        return 1;
    }
}
