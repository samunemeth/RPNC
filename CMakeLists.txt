cmake_minimum_required(VERSION 3.15)
project(MyAddin)

include(GenerateG1A)
include(Fxconv)
find_package(Gint 2.1 REQUIRED)

set(SOURCES src/main.c)

add_executable(myaddin ${SOURCES})
target_compile_options(myaddin PRIVATE -Wall -Wextra -Os)
target_link_libraries(myaddin Gint::Gint)

generate_g1a(TARGET myaddin OUTPUT "RPNC.g1a" NAME "RPN" ICON assets/icon.png)
