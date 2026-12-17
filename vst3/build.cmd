@echo off
setlocal
pushd "%~dp0Source" || exit /b 1
where x86_64-w64-mingw32-g++ >nul 2>nul || goto missing
where x86_64-w64-mingw32-windres >nul 2>nul || goto missing
set "OUT=..\Phasenwerk3.vst3\Contents\x86_64-win"
if not exist "%OUT%" mkdir "%OUT%"
if not exist "%OUT%" goto fail
x86_64-w64-mingw32-windres -i icon.rc -o icon.o || goto fail
x86_64-w64-mingw32-g++ -static -shared -O3 -std=c++17 -Wno-c++11-narrowing -Wno-pragma-pack -I. -DNOMINMAX -DUNICODE -D_UNICODE plugin.cpp editor.cpp engine/sysex.cpp icon.o -lgdiplus -lcomdlg32 -lole32 -lgdi32 -luser32 -luuid -Wl,--no-insert-timestamp -s -o "%OUT%\Phasenwerk3.vst3" || goto fail
del icon.o
echo Fertig. Der Ordner Phasenwerk3.vst3 liegt neben build.cmd.
popd
exit /b 0
:missing
echo LLVM-MinGW UCRT x64 fehlt. Bitte dessen bin-Ordner zum PATH hinzufuegen.
:fail
popd
exit /b 1
