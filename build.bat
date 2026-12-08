@echo off
set CCBIN="C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207\bin\Hostx64\x64"

nvcc -O3 -std=c++20 -arch=native -ccbin %CCBIN% -Xcompiler "/arch:AVX2 /O2" -c main.cpp -o main.obj
if errorlevel 1 goto :error

nvcc -O3 -std=c++20 -arch=native -ccbin %CCBIN% -c GPU\brute_force_gpu.cu -o brute_force_gpu.obj
if errorlevel 1 goto :error

nvcc -arch=native -ccbin %CCBIN% main.obj brute_force_gpu.obj -o cracker.exe
if errorlevel 1 goto :error

echo Build OK.
goto :eof

:error
echo Build zakonczony bledem.