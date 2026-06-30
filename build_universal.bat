@echo off
setlocal
cd /d "%~dp0UniversalTextHook"

if not exist build mkdir build
cd build

cmake .. -A x64
if errorlevel 1 exit /b 1

cmake --build . --config Release
if errorlevel 1 exit /b 1

echo.
echo Build xong:
echo   build\Release\UniversalTextHook.dll
echo   build\Release\TextHookInjector.exe
echo.
echo Inject: TextHookInjector.exe YourGame.exe
echo Doc text + TTS (Rust): cargo run --release -p subtitle-bridge --manifest-path ..\subtitle-bridge\Cargo.toml
