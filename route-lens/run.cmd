@echo off
setlocal
set "ROUTE_ROOT=%~dp0sample"
if not "%~1"=="" set "ROUTE_ROOT=%~f1"
set "ROUTE_ORIGIN=%~2"
pushd "%~dp0out" || exit /b 1
RouteLens.exe
popd

