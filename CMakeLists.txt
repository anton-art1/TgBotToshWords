cmake_minimum_required(VERSION 3.20)

project(ToshWords LANGUAGES CXX)

set(CMAKE_CXX_STANDART 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(TgBot REQUIRED)
find_package(SQLite3 REQUIRED)

add_executable(ToshWords
    src/main.cpp
    src/keyboards/keyboards.cpp
)

target_link_libraries(ToshWords
    PRIVATE
        SQLite::SQLite3
        TgBot::TgBot
)