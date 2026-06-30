# voiceai-realtime

Hook subtitle từ game realtime → TTS bằng [Supertonic 3](https://huggingface.co/Supertone/supertonic-3).

## Thành phần

| Thư mục | Mô tả |
|---|---|
| `UniversalTextHook/` | DLL C++ hook GDI + DirectWrite (mọi game Windows) |
| `subtitle-bridge/` | Tool Rust: nhận pipe từ DLL → Supertonic 3 TTS |

## Build local (Windows)

```bat
build_universal.bat
build_bridge.bat
```

## CI

GitHub Actions build tự động khi push lên `main`:
- `UniversalTextHook.dll` + `TextHookInjector.exe` (Windows)
- `subtitle-bridge.exe` (Windows)

Artifacts tải tại tab **Actions** → workflow run → **Artifacts**, hoặc **Releases** (tự động sau mỗi lần push `main`).

## Cách dùng

1. Chạy `subtitle-bridge.exe` (tải model Supertonic 3 lần đầu ~400MB)
2. Inject `UniversalTextHook.dll` vào game: `TextHookInjector.exe YourGame.exe`
3. Subtitle hiện trong terminal + TTS phát loa

```bat
subtitle-bridge.exe --voice M1 --lang vi
TextHookInjector.exe DaveTheDiver.exe
```

Chỉ xem text: `subtitle-bridge.exe --no-tts`

Test TTS: `subtitle-bridge.exe --test-tts "Xin chào"`

## Lưu ý

- Unity IL2CPP / Unreal: DLL universal bắt một phần text; game phức tạp cần hook theo engine
- Chỉ dùng game offline / không anti-cheat
- `subtitle-bridge` pipe server chỉ chạy trên Windows
