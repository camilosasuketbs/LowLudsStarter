@echo off
setlocal
pushd "%~dp0out" || exit /b 1
GhostRun.exe
popd
