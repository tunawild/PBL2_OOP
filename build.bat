@echo off
taskkill /F /IM EVC_System.exe >nul 2>&1
set CXX=g++
set CXXFLAGS=-Wall -std=c++11 -O2 -finput-charset=UTF-8 -fexec-charset=UTF-8
set INCLUDES=-I. -I"C:\raylib\raylib\src" -I"EVC_System\Header Files"
set LIBS=-L"C:\raylib\raylib\src" -lraylib -lopengl32 -lgdi32 -lwinmm -lodbc32 -lwinhttp

echo Compiling...
%CXX% %CXXFLAGS% %INCLUDES% main.cpp "EVC_System\Source Files\Models.cpp" "EVC_System\Source Files\Database.cpp" "EVC_System\Source Files\MapService.cpp" "EVC_System\Source Files\Managers.cpp" "EVC_System\Source Files\Theme.cpp" "EVC_System\Source Files\UIComponents.cpp" "EVC_System\Source Files\UI.cpp" -o EVC_System.exe %LIBS%
if %ERRORLEVEL% equ 0 (
    echo Build Successful! Starting EVC_System.exe...
    start EVC_System.exe
) else (
    echo Build Failed!
    pause
)
