@echo off
rem Cift tiklayarak Docker ortamini baslatir. Tekrar calistirilirsa yeni bir terminal (2., 3., ...) acar.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0baslat.ps1" %*
if errorlevel 1 pause
