@echo off
rem Builds the comparison of the port with the reference renders and runs it against the
rem block-1 and block-8 renders in lambda-tides2\build (make them first with
rem reference\build_reference.cmd and reference_render.exe). Precise maths, as the renders.
rem All output goes to lambda-tides2\build (git-ignored); nothing is written to C:.
setlocal
set "HERE=%~dp0"
set "EU=%HERE%..\..\third_party\eurorack"
set "BUILD=%HERE%..\build"
set "OUT=%BUILD%\compare"
if not exist "%OUT%" mkdir "%OUT%"
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /EHsc /O2 /std:c++17 /DTEST /fp:precise /I"%EU%" /I"%HERE%." ^
  "%HERE%compare_reference.cc" "%EU%\tides2\resources.cc" "%EU%\stmlib\dsp\units.cc" ^
  /Fo"%OUT%\\" /Fe"%OUT%\compare_reference.exe" >"%OUT%\build.log" 2>&1
if errorlevel 1 ( type "%OUT%\build.log" & exit /b 1 )
echo == block 1
"%OUT%\compare_reference.exe" "%BUILD%\ref_b1" 1
echo == block 8
"%OUT%\compare_reference.exe" "%BUILD%\ref_b8" 8
exit /b 0
