@echo off
setlocal enabledelayedexpansion

where g++ >nul 2>&1
if not errorlevel 1 goto :test_gcc

if exist "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars64.bat" (
    set "VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
    goto :test_msvc
)
if exist "C:\Program Files\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" (
    set "VCVARS=C:\Program Files\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
    goto :test_msvc
)
echo [ERROR] No C++ compiler found.
exit /b 1

:test_msvc
set "CORE_SRCS=src\ChessEngine.cpp src\CoachAnalyzer.cpp"
if exist "src\SearchEngine.cpp" set "CORE_SRCS=!CORE_SRCS! src\SearchEngine.cpp"
call "!VCVARS!" >nul
cl /nologo /std:c++17 /O2 /EHsc /W4 /D_CRT_SECURE_NO_WARNINGS /Iinclude ^
    tests\test_chess.cpp !CORE_SRCS! ^
    /Fe:chess_tests.exe
if errorlevel 1 exit /b 1
del /q *.obj >nul 2>&1
goto :run_tests

:test_gcc
set "CORE_SRCS=src/ChessEngine.cpp src/CoachAnalyzer.cpp"
if exist "src\SearchEngine.cpp" set "CORE_SRCS=!CORE_SRCS! src/SearchEngine.cpp"
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude ^
    tests/test_chess.cpp !CORE_SRCS! ^
    -o chess_tests.exe
if errorlevel 1 exit /b 1

:run_tests
echo [RUN] Running chess_tests.exe...
chess_tests.exe
exit /b %errorlevel%
