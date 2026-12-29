cmake_minimum_required(VERSION 3.16)
project(ChessCoachPro3D VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CORE_SOURCES
    src/ChessEngine.cpp
    src/CoachAnalyzer.cpp
    src/SearchEngine.cpp
    src/UciClient.cpp
)

# 1. CLI Executable
add_executable(chess_coach
    src/main.cpp
    ${CORE_SOURCES}
)
target_include_directories(chess_coach PRIVATE include)

# 2. Windows 2D/3D GUI Executable
if(WIN32)
    add_executable(chess_coach_2d WIN32
        src/main_gui.cpp
        ${CORE_SOURCES}
    )
    target_include_directories(chess_coach_2d PRIVATE include src)
    target_compile_definitions(chess_coach_2d PRIVATE UNICODE _UNICODE)
    target_link_libraries(chess_coach_2d PRIVATE gdiplus gdi32 user32 comctl32 winmm)
endif()

# 3. Automated Unit, Perft & Benchmark Test Suite
add_executable(chess_tests
    tests/test_chess.cpp
    src/ChessEngine.cpp
    src/CoachAnalyzer.cpp
    src/SearchEngine.cpp
)
target_include_directories(chess_tests PRIVATE include)

if(MSVC)
    foreach(tgt chess_coach chess_tests)
        target_compile_options(${tgt} PRIVATE /W4 /O2 /EHsc /D_CRT_SECURE_NO_WARNINGS)
    endforeach()
    if(TARGET chess_coach_2d)
        target_compile_options(chess_coach_2d PRIVATE /W4 /O2 /EHsc /D_CRT_SECURE_NO_WARNINGS)
    endif()
else()
    foreach(tgt chess_coach chess_tests)
        target_compile_options(${tgt} PRIVATE -Wall -Wextra -O2)
    endforeach()
    if(TARGET chess_coach_2d)
        target_compile_options(chess_coach_2d PRIVATE -Wall -Wextra -O2 -pthread)
    endif()
endif()

enable_testing()
add_test(NAME ChessUnitAndPerftTests COMMAND chess_tests)
