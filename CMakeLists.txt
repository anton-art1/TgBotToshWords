cmake_minimum_required(VERSION 3.20)

project(ToshWords LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(CTest)

find_package(TgBot REQUIRED)
find_package(SQLite3 REQUIRED)

add_executable(ToshWords
    src/main.cpp
    src/handlers/start.cpp
    src/handlers/callbackQuery.cpp
    src/handlers/callbackLogic.cpp
    src/keyboards/keyboards.cpp
    src/misc/level.cpp
    src/misc/sendMessage.cpp
    src/database/database.cpp
    src/repositories/userRepository.cpp
)

target_link_libraries(ToshWords
    PRIVATE
        SQLite::SQLite3
        TgBot::TgBot
)

if(BUILD_TESTING)
    find_package(Boost REQUIRED)

    add_executable(level_tests
        tests/level_test.cpp
        src/misc/level.cpp
    )

    target_include_directories(level_tests PRIVATE src)
    target_link_libraries(level_tests PRIVATE Boost::headers)

    add_test(NAME level_tests COMMAND level_tests)

    add_executable(callback_logic_tests
        tests/callback_logic_test.cpp
        src/handlers/callbackLogic.cpp
        src/misc/level.cpp
    )

    target_include_directories(callback_logic_tests PRIVATE src)
    target_link_libraries(callback_logic_tests PRIVATE Boost::headers)

    add_test(NAME callback_logic_tests COMMAND callback_logic_tests)
endif()