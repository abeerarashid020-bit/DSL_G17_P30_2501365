@echo off
REM Builds the program and the dataset generator with g++ (C++17).
g++ -std=c++17 -Wall src\*.cpp -o warehouse.exe
if errorlevel 1 goto failed
g++ -std=c++17 -Wall data\generator.cpp -o data\generator.exe
if errorlevel 1 goto failed
echo Build finished. Run: warehouse.exe
goto end
:failed
echo Build FAILED.
:end
