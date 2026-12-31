@echo off
cd /d "%~dp0"
windres collecte.rc -O coff -o carte.o
if errorlevel 1 goto erreur
gcc -DCARTE -std=c11 -O2 -Wall -Wextra serveur.c the_functions_of_the_project.c carte.o -o Collecte.exe -lws2_32 -lbcrypt -lshell32 -luser32
if errorlevel 1 goto erreur
del carte.o
echo Compilation reussie.
start "" "%~dp0Collecte.exe"
exit /b 0
:erreur
echo Fermez Collecte et verifiez que gcc et windres sont dans le PATH.
pause
exit /b 1
