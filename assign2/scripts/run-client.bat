@echo off
set HOST=%1
set PORT=%2
if "%HOST%"=="" set HOST=localhost
if "%PORT%"=="" set PORT=12345
gradle runClient -Phost=%HOST% -Pport=%PORT%
