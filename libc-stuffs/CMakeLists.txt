cmake_minimum_required(VERSION 3.20)
project(libc_stuffs VERSION 0.1 LANGUAGES C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_C_STANDARD 11)

add_executable(libc_stuffs main.c)
target_compile_options(libc_stuffs PRIVATE -Wall -Wextra)
