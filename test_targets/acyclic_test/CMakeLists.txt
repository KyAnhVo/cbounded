cmake_minimum_required(VERSION 3.20)
project(acyclic_test LANGUAGES C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_C_STANDARD 11)

add_executable(acyclic_test main.c)
