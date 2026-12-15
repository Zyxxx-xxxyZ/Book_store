cmake_minimum_required(VERSION 3.16)

project(Bookstore LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(code
    src/main.cpp
    src/parser.cpp
    src/account.cpp
    src/book.cpp
    src/log.cpp
    src/system.cpp
)

target_include_directories(code PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(code PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall -Wextra>
)