cmake_minimum_required(VERSION 3.16)

project(MissingNo
    VERSION 0.1.0
    LANGUAGES C
)

add_library(MissingNo STATIC
    src/MissingNo.c
    src/emulator.c
    src/memory.c
    src/startup.c
    src/mbc.c
    src/inputs.c
    src/ppu.c
    src/timer.c
    src/state.c
)

add_library(MissingNo::MissingNo ALIAS MissingNo)

target_include_directories(MissingNo
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/src/internal
)

target_compile_features(MissingNo PUBLIC c_std_99)

# Only when this repository is built by itself, not as part of a frontend.
if (CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    enable_testing()
    add_executable(ppu_test tests/ppu_test.c)
    target_include_directories(ppu_test PRIVATE src src/internal)
    target_link_libraries(ppu_test PRIVATE MissingNo)
    add_test(NAME ppu COMMAND ppu_test)
endif()
