@echo off
rem Builds gen_expected (precise maths) and writes lambda-probe\ebb-check\expected.nitrofrag.
rem Build files go to lambda-tides2\build (git-ignored); nothing is written to C:.
setlocal
set "HERE=%~dp0"
set "EU=%HERE%..\..\third_party\eurorack"
set "OUT=%HERE%..\build\expected"
if not exist "%OUT%" mkdir "%OUT%"
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /EHsc /O2 /std:c++17 /DTEST /fp:precise /I"%EU%" /I"%HERE%." ^
  "%HERE%gen_expected.cc" "%EU%\tides2\resources.cc" /Fo"%OUT%\\" /Fe"%OUT%\gen_expected.exe" >"%OUT%\build.log" 2>&1
if errorlevel 1 ( type "%OUT%\build.log" & exit /b 1 )
"%OUT%\gen_expected.exe" "%HERE%..\..\lambda-probe\ebb-check\expected.nitrofrag"
exit /b %errorlevel%
