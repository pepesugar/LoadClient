cmake_minimum_required(VERSION 3.16)

project(plx-parser-tool LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core)

add_executable(plx-parser-tool
    main.cpp
    plxparser.cpp
    plxparser.h
    ../sqliteconnector.cpp
    ../sqliteconnector.h
)

target_link_libraries(plx-parser-tool PRIVATE Qt6::Core sqlite3)
target_include_directories(plx-parser-tool PRIVATE ..)
