@echo off
cd /d "%~dp0"
windres collecte.rc -O coff -o collecte.o
if errorlevel 1 goto erreur
gcc -std=c11 -Wall -Wextra -O2 -DINTERFACE -finput-charset=UTF-8 -fexec-charset=CP1252 interface.c the_functions_of_the_project.c collecte.o -o Classique.exe -mwindows -lcomctl32 -lgdi32 -luser32
if errorlevel 1 goto erreur
del collecte.o
echo Compilation reussie.
start "" "%~dp0Classique.exe"
exit /b 0
:erreur
echo Fermez Collecte et verifiez que GCC et windres sont disponibles.
pause
exit /b 1
