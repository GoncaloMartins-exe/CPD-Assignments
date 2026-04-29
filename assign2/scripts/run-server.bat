@echo off
set PORT=%1
if "%PORT%"=="" set PORT=12345
gradle runServer -Pport=%PORT%
