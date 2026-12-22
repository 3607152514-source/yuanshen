@echo off
setlocal
cd /d "%~dp0"
call env.cmd
if errorlevel 1 exit /b 1
set opts=/nologo /std:c++17 /MT /O2 /utf-8 /EHsc /DUNICODE /D_UNICODE /DNOMINMAX /W3
if "%1"=="trial" (
 cl %opts% trial.cpp /Fe:TestWindow.exe /link d3d11.lib dxgi.lib user32.lib gdi32.lib psapi.lib pdh.lib dwmapi.lib
 exit /b
)
if "%1"=="measure" (
 cl %opts% measure.cpp /link d3d11.lib dxgi.lib user32.lib psapi.lib pdh.lib dwmapi.lib
 exit /b
)
call fire.cmd
if errorlevel 1 exit /b 1
for %%s in (vs ps) do (
 fxc /nologo /O3 /T %%s_5_0 /E %%s /Fh %%s.h /Vn code%%s fx.hlsl
 if not errorlevel 0 exit /b 1
 if errorlevel 1 exit /b 1
 fxc /nologo /O3 /T %%s_5_0 /E %%s /Fh extra%%s.h /Vn extracode%%s extra.hlsl
 if not errorlevel 0 exit /b 1
 if errorlevel 1 exit /b 1
)
rc /nologo textures.rc
if not errorlevel 0 exit /b 1
 if errorlevel 1 exit /b 1
set "target=PrismNative.exe"
if "%1"=="publish" (
 if not exist bin mkdir bin
 set "target=bin\PrismNative.exe"
)
cl %opts% main.cpp textures.res /Fe:%target% /link /SUBSYSTEM:WINDOWS d3d11.lib dxgi.lib dcomp.lib dwmapi.lib gdi32.lib user32.lib shell32.lib comctl32.lib ole32.lib
