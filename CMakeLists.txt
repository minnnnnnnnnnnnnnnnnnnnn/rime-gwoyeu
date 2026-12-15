cmake_minimum_required(VERSION 4.4)
project(rime_gwoyeu)

set(CMAKE_CXX_STANDARD 26)

add_executable(rime_gwoyeu main.cpp)

file(COPY src DESTINATION ${CMAKE_BINARY_DIR})
