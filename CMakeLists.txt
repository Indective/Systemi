cmake_minimum_required(VERSION 4.0...4.5)

project(systemi VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

include(FetchContent)

FetchContent_Declare(
    cJSON
    GIT_REPOSITORY https://github.com/DaveGamble/cJSON.git
    GIT_TAG a29814f285cc531c00223743ad3c55cd38c0dc56
)

FetchContent_MakeAvailable(cJSON)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

add_executable(systemi ${SOURCES})

target_include_directories(systemi PRIVATE
    ${cjson_SOURCE_DIR}
)

target_link_libraries(systemi PRIVATE cjson)

target_include_directories(systemi
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_compile_options(systemi
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
)
target_compile_definitions(systemi PRIVATE _POSIX_C_SOURCE=200809L)
