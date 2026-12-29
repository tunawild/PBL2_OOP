@echo off
taskkill /F /IM EVC_System.exe >nul 2>&1
set CXX=g++
set CXXFLAGS=-Wall -std=c++11 -O2 -finput-charset=UTF-8 -fexec-charset=UTF-8
set INCLUDES=-I. -I"C:\raylib\raylib\src" -I"EVC_System\data" -I"EVC_System\business" -I"EVC_System\ui"
set LIBS=-L"C:\raylib\raylib\src" -lraylib -lopengl32 -lgdi32 -lwinmm

echo Compiling 3-Tier EV Charging System (CSV)...
%CXX% %CXXFLAGS% %INCLUDES% main.cpp ^
    "EVC_System\data\Models.cpp" "EVC_System\data\CsvStorage.cpp" ^
    "EVC_System\business\MapService.cpp" "EVC_System\business\UserManager.cpp" ^
    "EVC_System\business\StationManager.cpp" "EVC_System\business\SessionManager.cpp" ^
    "EVC_System\business\DataManager.cpp" ^
    "EVC_System\ui\Theme.cpp" "EVC_System\ui\UIComponents.cpp" ^
    "EVC_System\ui\UI.cpp" "EVC_System\ui\UIAdmin.cpp" "EVC_System\ui\UICustomer.cpp" "EVC_System\ui\UIMap.cpp" ^
    -o EVC_System.exe %LIBS%
if %ERRORLEVEL% equ 0 (
    echo Build Successful! Starting EVC_System.exe...
    start EVC_System.exe
) else (
    echo Build Failed!
    pause
)
