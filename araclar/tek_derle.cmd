@echo off
rem Tek bir C dosyasini yalnizca derler (baglamaz): araclar\tek_derle.cmd src\oyun\p1_cizim.c
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0.."
cl /nologo /c /W3 /utf-8 /std:c11 /D_CRT_SECURE_NO_WARNINGS /I src\plat /I src\oyun /I ucuncu\sdl3\include /Fo"%TEMP%\\" %1
