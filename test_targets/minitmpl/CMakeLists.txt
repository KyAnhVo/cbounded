cmake_minimum_required(VERSION 3.20)
project(minitmpl VERSION 0.1 LANGUAGES C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_C_STANDARD 11)

add_executable(minitmpl
  src/main.c
  src/filters.c
  src/strbuf.c
  src/template.c
  src/util.c
  src/vars.c
)
target_include_directories(minitmpl PRIVATE include)
target_compile_options(minitmpl PRIVATE -Wall -Wextra)
