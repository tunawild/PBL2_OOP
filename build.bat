@echo off
taskkill /F /IM EVC_System.exe >nul 2>&1
set CXX=g++
set CXXFLAGS=-Wall -std=c++11 -O2 -finput-charset=UTF-8 -fexec-charset=UTF-8
set INCLUDES=-I. -I"C:\raylib\raylib\src" -I"EVC_System\data\h" -I"EVC_System\business\h" -I"EVC_System\ui\h"
set LIBS=-L"C:\raylib\raylib\src" -lraylib -lopengl32 -lgdi32 -lwinmm

echo Compiling 3-Tier EV Charging System (CSV)...
%CXX% %CXXFLAGS% %INCLUDES% main.cpp ^
    "EVC_System\data\cpp\Models.cpp" "EVC_System\data\cpp\CsvStorage.cpp" ^
    "EVC_System\business\cpp\MapService.cpp" "EVC_System\business\cpp\UserManager.cpp" ^
    "EVC_System\business\cpp\StationManager.cpp" "EVC_System\business\cpp\SessionManager.cpp" ^
    "EVC_System\business\cpp\DataManager.cpp" ^
    "EVC_System\ui\cpp\Theme.cpp" "EVC_System\ui\cpp\UIComponents.cpp" ^
    "EVC_System\ui\cpp\UI.cpp" "EVC_System\ui\cpp\UIAdmin.cpp" "EVC_System\ui\cpp\UICustomer.cpp" "EVC_System\ui\cpp\UIMap.cpp" ^
    -o EVC_System.exe %LIBS%
if %ERRORLEVEL% equ 0 (
    echo Build Successful! Starting EVC_System.exe...
    start EVC_System.exe
) else (
    echo Build Failed!
    pause
)
