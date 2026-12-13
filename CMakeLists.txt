cmake_minimum_required(VERSION 3.20)
project(Coursework LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_compile_options(-Wall -Wextra -Wpedantic)

find_package(Threads REQUIRED)
find_package(OpenSSL 3 REQUIRED COMPONENTS Crypto)
find_package(Boost 1.74 REQUIRED)
find_path(PQXX_INCLUDE_DIR pqxx/pqxx REQUIRED)
find_library(PQXX_LIBRARY pqxx REQUIRED)

add_library(coursework_core
    src/accounts.cpp
    src/credentials.cpp
    src/database.cpp
    src/db/db_params.cpp
    src/db/db_result.cpp
    src/db/db_session.cpp
    src/db/query_store.cpp
    src/errors.cpp
    src/journal.cpp
    src/store/board_store.cpp
    src/store/operator_store.cpp
    src/store/post_moderation.cpp
    src/store/post_store.cpp
    src/store/user_store.cpp
    src/words.cpp
)
set_target_properties(coursework_core PROPERTIES CXX_STANDARD 17)
target_include_directories(coursework_core PUBLIC include)
target_include_directories(coursework_core SYSTEM PUBLIC "${PQXX_INCLUDE_DIR}")
target_include_directories(coursework_core PRIVATE библиотеки)
target_link_libraries(coursework_core PUBLIC "${PQXX_LIBRARY}" PRIVATE OpenSSL::Crypto)

add_executable(coursework src/cli_main.cpp src/console.cpp)
target_link_libraries(coursework PRIVATE coursework_core)

add_executable(board-web-vuln vuln/main.cpp vuln/server.cpp vuln/connection.cpp vuln/site.cpp vuln/requests.cpp vuln/pages.cpp)
target_compile_definitions(board-web-vuln PRIVATE BOOST_ERROR_CODE_HEADER_ONLY)
target_include_directories(board-web-vuln PRIVATE библиотеки)
target_include_directories(board-web-vuln SYSTEM PRIVATE "${Boost_INCLUDE_DIRS}")
target_link_libraries(board-web-vuln PRIVATE coursework_core Threads::Threads)

include(CTest)
