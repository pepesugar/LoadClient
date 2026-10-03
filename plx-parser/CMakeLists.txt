cmake_minimum_required(VERSION 3.16)

project(plx-parser LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Sql)

add_library(plx_parser STATIC
    plxparser.cpp
    plxparser.h
    ../src/db_connector/sqliteconnector.cpp
    ../src/db_connector/sqliteconnector.h
)

target_link_libraries(plx_parser PUBLIC Qt6::Core Qt6::Sql)
target_include_directories(plx_parser PUBLIC . ../src/db_connector)
