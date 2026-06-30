@echo off
cd /d "%~dp0subtitle-bridge"
cargo build --release
if errorlevel 1 exit /b 1
echo.
echo Build xong: subtitle-bridge\target\release\subtitle-bridge.exe
echo.
echo Test TTS:  subtitle-bridge.exe --test-tts "Xin chao ban"
echo Chay game: subtitle-bridge.exe --voice M1 --lang vi
