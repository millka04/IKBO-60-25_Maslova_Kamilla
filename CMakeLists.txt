cmake_minimum_required(VERSION 4.2)
project(config_man)

set(CMAKE_CXX_STANDARD 20)

add_executable(config_man main.cpp
        src/value.h
        src/grammar.h)
