cmake_minimum_required(VERSION 3.16)
project(Lab5 CXX C)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# бібліотека FLTK для вікон: завантажується і збирається сама під час першого відкриття
include(FetchContent)
set(FLTK_BUILD_TEST OFF CACHE BOOL "" FORCE)
set(FLTK_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(FLTK_BUILD_FLUID OFF CACHE BOOL "" FORCE)
set(FLTK_BUILD_FLTK_OPTIONS OFF CACHE BOOL "" FORCE)
set(FLTK_BUILD_GL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(fltk URL https://github.com/fltk/fltk/releases/download/release-1.4.1/fltk-1.4.1-source.tar.gz)
FetchContent_MakeAvailable(fltk)

# WIN32 - програма з вікном, без чорної консолі
add_executable(Lab5 WIN32 main.cpp)
target_link_libraries(Lab5 PRIVATE fltk::fltk)

if (MINGW)
    target_link_options(Lab5 PRIVATE -static)
elseif (MSVC)
    target_compile_options(Lab5 PRIVATE /utf-8)
endif ()
