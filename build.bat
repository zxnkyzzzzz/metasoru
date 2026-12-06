@echo off
REM Builds MetaSoru.exe with Visual Studio (run from "x64 Native Tools Command Prompt for VS")
REM Requires json.hpp (nlohmann/json single header) in this folder:
REM   https://github.com/nlohmann/json/releases/latest/download/json.hpp
if not exist json.hpp (
  echo json.hpp not found. Downloading...
  powershell -Command "Invoke-WebRequest https://github.com/nlohmann/json/releases/latest/download/json.hpp -OutFile json.hpp"
)
rc /nologo yeatryu.rc
cl /nologo /std:c++17 /O2 /EHsc /MT /DNDEBUG RobloxOptimizacion.cpp yeatryu.res /Fe:MetaSoru.exe /link /SUBSYSTEM:WINDOWS /MANIFEST:EMBED /MANIFESTUAC:"level='requireAdministrator' uiAccess='false'"
if exist MetaSoru.exe (echo Built MetaSoru.exe) else (echo Build failed)
