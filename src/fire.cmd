@echo off
setlocal
cd /d "%~dp0"
for %%s in (vs ps) do (
 fxc /nologo /O3 /Ges /T %%s_5_0 /E %%s /Fh burn_%%s.h /Vn burn_%%s incinerate.hlsl
 if not errorlevel 0 exit /b 1
 if errorlevel 1 exit /b 1
 fxc /nologo /O3 /Ges /T %%s_5_0 /E bake_%%s /Fh bake_%%s.h /Vn bake_%%s incinerate.hlsl
 if not errorlevel 0 exit /b 1
 if errorlevel 1 exit /b 1
)
fxc /nologo /O3 /Ges /T ps_5_0 /E ps /Fh peel_ps.h /Vn peel_ps peel.hlsl
if not errorlevel 0 exit /b 1
if errorlevel 1 exit /b 1
for %%s in (vs ps) do (
 fxc /nologo /O3 /Ges /T %%s_5_0 /E %%s /Fh daily_%%s.h /Vn daily_%%s daily.hlsl
 if not errorlevel 0 exit /b 1
 if errorlevel 1 exit /b 1
)
for %%s in (vs ps) do (
 fxc /nologo /O3 /Ges /T %%s_5_0 /E %%s /Fh fusion_%%s.h /Vn fusion_%%s fusion.hlsl
 if not errorlevel 0 exit /b 1
 if errorlevel 1 exit /b 1
 fxc /nologo /O3 /Ges /T %%s_5_0 /E %%s /Fh paper_%%s.h /Vn paper_%%s paper.hlsl
 if errorlevel 1 exit /b 1
 fxc /nologo /O3 /Ges /T %%s_5_0 /E %%s /Fh flow_%%s.h /Vn flow_%%s flow.hlsl
 if errorlevel 1 exit /b 1
)
exit /b 0
