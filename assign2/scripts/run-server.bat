@echo off
set PORT=%1
if "%PORT%"=="" set PORT=12345
if not exist certs\server-keystore.p12 (
  echo [setup] TLS server keystore not found. Generating development certificates...
  call scripts\generate-dev-certs.bat
)
gradle runServer -Pport=%PORT%
