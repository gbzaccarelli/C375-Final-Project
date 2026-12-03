@echo off
rem Usage: build.bat [n_cities] [seed]
g++ -std=c++17 -O2 -Wall -Wextra -o tsp.exe main.cpp
if errorlevel 1 exit /b 1
tsp.exe %*