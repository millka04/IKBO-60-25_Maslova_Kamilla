cmake_minimum_required(VERSION 3.16)
project(config_translator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -pedantic-errors)
endif()


set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# PEGTL is the parsing library. CMake downloads it during the first build.
include(FetchContent)
FetchContent_Declare(
        pegtl
        GIT_REPOSITORY https://github.com/taocpp/PEGTL.git
        GIT_TAG 3.2.7
)
set(PEGTL_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(PEGTL_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(PEGTL_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(pegtl)

add_library(config_lib STATIC src/parser.cpp src/toml_writer.cpp)
target_include_directories(config_lib PUBLIC src)
target_link_libraries(config_lib PUBLIC taocpp::pegtl)
target_compile_options(config_lib PRIVATE -Wall -Wextra -Wpedantic)

add_executable(config2toml src/main.cpp)
target_link_libraries(config2toml PRIVATE config_lib)

add_executable(run_tests tests/test_main.cpp)
target_link_libraries(run_tests PRIVATE config_lib)