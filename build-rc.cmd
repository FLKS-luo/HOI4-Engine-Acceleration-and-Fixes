@echo off
setlocal
cd /d "%~dp0"
if "%~1"=="" exit /b 2
set "p=%CD%\src\general"
set "l=%p%\sdk\engine_core\src\loader"
cmake -S "%p%" -B build\core -G Ninja -DCMAKE_BUILD_TYPE=Release -DHEAF_PLAYER_FULL=ON || exit /b 1
cmake --build build\core -j 3 --target hoi4_perf_accel test_hoi4_offline || exit /b 1
"%p%\src\build\test_hoi4_offline.exe" "%~f1" || exit /b 1
for %%f in (audit_pe_imports audit_simd_alignment) do python -B "%p%\tools\%%f.py" "%p%\src\build\hoi4_perf_accel.dll" || exit /b 1
ml64 /nologo /c /Fobuild\thunks.obj "%l%\version_thunks.asm" || exit /b 1
cl /nologo /LD /MT /EHsc /std:c++20 /O2 /utf-8 /DENG_PROXY_TARGET_EXE=L\"hoi4.exe\" /Fobuild\proxy.obj "%l%\version_proxy.cpp" build\thunks.obj /link /DEF:"%l%\version_proxy.def" /OUT:build\version.dll /IMPLIB:build\version.lib || exit /b 1
python -B installer\package.py
exit /b %errorlevel%
