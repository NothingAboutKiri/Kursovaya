#include <exception>
#include <iostream>
#include "errors.hpp"
#include "site.hpp"

using namespace std;

int main(int argc, char** argv) {
    try {
        return coursework::web::RunWeb(argc, argv);
    } catch (const exception& error) {
        Errors().Report(error.what());
        return 1;
    }
}
