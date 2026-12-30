@echo off
REM ================================================================
REM  Compilation du simulateur -> bin\gestion_processus.exe
REM  gcc (MinGW) doit etre dans le PATH, par exemple celui de
REM  Code::Blocks : C:\Program Files\CodeBlocks\MinGW\bin
REM ================================================================
cd /d "%~dp0"
if not exist bin mkdir bin

gcc -Wall -Wextra -O2 -std=c99 -Iinclude -o bin\gestion_processus.exe ^
    src\main.c src\saisie.c src\processus.c src\memoire.c ^
    src\systeme.c src\ordonnancement.c src\fichier.c

if %errorlevel% neq 0 (
    echo Echec de la compilation.
    pause
    exit /b 1
)
echo Compilation reussie : bin\gestion_processus.exe
