@echo off
setlocal enabledelayedexpansion

set "USE_MSVC=0"
set "VCVARS="
where g++ >nul 2>&1
if not errorlevel 1 goto :build_gcc

if exist "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars64.bat" (
    set "VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
    set "USE_MSVC=1"
    goto :build_msvc
)
if exist "C:\Program Files\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" (
    set "VCVARS=C:\Program Files\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
    set "USE_MSVC=1"
    goto :build_msvc
)
if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" (
    set "VCVARS=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
    set "USE_MSVC=1"
    goto :build_msvc
)

echo [ERROR] Neither g++ nor Visual Studio BuildTools found.
exit /b 1

:build_msvc
set "CORE_SRCS=src\ChessEngine.cpp src\CoachAnalyzer.cpp src\UciClient.cpp"
if exist "src\SearchEngine.cpp" set "CORE_SRCS=!CORE_SRCS! src\SearchEngine.cpp"

echo [Toolchain] Using MSVC: !VCVARS!
call "!VCVARS!" >nul
if errorlevel 1 (
    echo [ERROR] Failed to initialize Visual Studio environment.
    exit /b 1
)

echo [1/2] Building CLI (chess_coach.exe)...
cl /nologo /std:c++17 /O2 /EHsc /W4 /D_CRT_SECURE_NO_WARNINGS /Iinclude ^
    src\main.cpp !CORE_SRCS! ^
    /Fe:chess_coach.exe
if errorlevel 1 (
    echo [ERROR] CLI build failed!
    exit /b 1
)

echo [2/2] Building GUI (chess_coach_2d.exe)...
cl /nologo /std:c++17 /O2 /EHsc /W4 /DUNICODE /D_UNICODE /D_CRT_SECURE_NO_WARNINGS /Iinclude /Isrc ^
    src\main_gui.cpp !CORE_SRCS! ^
    /link /SUBSYSTEM:WINDOWS gdiplus.lib gdi32.lib user32.lib comctl32.lib winmm.lib ^
    /OUT:chess_coach_2d.exe
if errorlevel 1 (
    echo [ERROR] GUI build failed!
    exit /b 1
)
del /q *.obj >nul 2>&1
echo.
echo [OK] Both chess_coach.exe and chess_coach_2d.exe built successfully!
exit /b 0

:build_gcc
set "CORE_SRCS=src/ChessEngine.cpp src/CoachAnalyzer.cpp src/UciClient.cpp"
if exist "src\SearchEngine.cpp" set "CORE_SRCS=!CORE_SRCS! src/SearchEngine.cpp"

echo [Toolchain] Using g++
echo [1/2] Building CLI (chess_coach.exe)...
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude ^
    src/main.cpp !CORE_SRCS! ^
    -o chess_coach.exe
if errorlevel 1 exit /b 1

echo [2/2] Building GUI (chess_coach_2d.exe)...
g++ -std=c++17 -O2 -Wall -Wextra -DUNICODE -D_UNICODE -Iinclude -Isrc ^
    src/main_gui.cpp !CORE_SRCS! ^
    -mwindows -pthread -lgdiplus -lgdi32 -luser32 -lcomctl32 -lwinmm ^
    -o chess_coach_2d.exe
if errorlevel 1 exit /b 1

echo.
echo [OK] Both chess_coach.exe and chess_coach_2d.exe built successfully!
exit /b 0
