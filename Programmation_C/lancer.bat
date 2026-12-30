@echo off
REM Lance le simulateur ; les fichiers de sauvegarde sont places dans donnees\
cd /d "%~dp0"
if not exist bin\gestion_processus.exe (
    echo Executable introuvable : lancez d'abord build.bat
    pause
    exit /b 1
)
if not exist donnees mkdir donnees
cd donnees
..\bin\gestion_processus.exe
