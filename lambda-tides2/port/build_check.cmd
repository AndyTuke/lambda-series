@echo off
rem Builds and runs the side-by-side check of the port against the upstream code, twice:
rem precise maths (the port must match exactly) and fast-math (as Bitwig compiles Nitro).
rem All output goes to lambda-tides2\build (git-ignored); nothing is written to C:.
setlocal
set "HERE=%~dp0"
set "EU=%HERE%..\..\third_party\eurorack"
set "OUT=%HERE%..\build\check"
if not exist "%OUT%" mkdir "%OUT%"
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
for %%M in (precise fast) do (
  cl /nologo /EHsc /O2 /std:c++17 /DTEST /fp:%%M /I"%EU%" /I"%HERE%." ^
    "%HERE%check_port.cc" "%EU%\tides2\resources.cc" "%EU%\tides2\poly_slope_generator.cc" /Fo"%OUT%\\" /Fe"%OUT%\check_port_%%M.exe" >"%OUT%\build_%%M.log" 2>&1
  if errorlevel 1 ( type "%OUT%\build_%%M.log" & exit /b 1 )
  echo == /fp:%%M
  "%OUT%\check_port_%%M.exe"
)
exit /b 0
