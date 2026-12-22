@echo off
if /i "%VSCMD_ARG_TGT_ARCH%"=="x64" goto validate
set "PRISMVC="
set "PRISMWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%PRISMWHERE%" for /f "usebackq tokens=*" %%i in (`"%PRISMWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "PRISMVC=%%i\VC\Auxiliary\Build\vcvars64.bat"
if not defined PRISMVC set "PRISMVC=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if not exist "%PRISMVC%" goto missing
call "%PRISMVC%" >nul
if errorlevel 1 exit /b 1
:validate
for %%i in (cl.exe fxc.exe rc.exe) do where %%i >nul 2>nul || goto missing
exit /b 0
:missing
echo Please install MSVC x64 and the Windows SDK, or use the x64 Native Tools prompt.
exit /b 1
