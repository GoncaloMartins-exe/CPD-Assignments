@echo off
set HOST=%1
set PORT=%2
if "%HOST%"=="" set HOST=localhost
if "%PORT%"=="" set PORT=12345
if not exist certs\client-truststore.p12 (
  echo [setup] TLS client truststore not found. Generating development certificates...
  call scripts\generate-dev-certs.bat
)
gradle runClient -Phost=%HOST% -Pport=%PORT%
