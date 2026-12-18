@echo off
rem Builds the native reference renderer with the Visual Studio C++ tools. All output goes to
rem lambda-tides2\build (git-ignored); nothing is written to C:.
setlocal
set "HERE=%~dp0"
set "ROOT=%HERE%..\.."
set "OUT=%HERE%..\build"
if not exist "%OUT%" mkdir "%OUT%"
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
set "EU=%ROOT%\third_party\eurorack"
cl /nologo /EHsc /O2 /std:c++17 /DTEST /I"%EU%" ^
  "%HERE%reference_render.cc" "%EU%\tides2\poly_slope_generator.cc" "%EU%\tides2\resources.cc" ^
  "%EU%\stmlib\dsp\units.cc" ^
  /Fo"%OUT%\\" /Fe"%OUT%\reference_render.exe"
exit /b %errorlevel%
