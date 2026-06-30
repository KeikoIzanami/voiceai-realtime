#include "text_filter.h"

#include <Windows.h>

#include <cwctype>
#include <string>

namespace uth {

namespace {

std::wstring g_lastText;
DWORD g_lastTick = 0;
constexpr DWORD kDebounceMs = 1500;
constexpr size_t kMinLength = 2;

bool IsMostlyNumeric(const std::wstring& text) {
    size_t meaningful = 0;
    size_t digits = 0;
    for (wchar_t ch : text) {
        if (iswspace(ch)) {
            continue;
        }
        ++meaningful;
        if (iswdigit(ch) || ch == L'.' || ch == L',' || ch == L'%' || ch == L'$' || ch == L'-' || ch == L'+') {
            ++digits;
        }
    }
    return meaningful > 0 && digits == meaningful;
}

bool IsNoiseLabel(const std::wstring& text) {
    static const wchar_t* kNoise[] = {
        L"FPS", L"HP", L"MP", L"OK", L"ON", L"OFF", L"NEW", L"MAX", L"MIN", L"LV", L"XP",
    };
    if (text.size() <= 4) {
        for (const wchar_t* noise : kNoise) {
            if (_wcsicmp(text.c_str(), noise) == 0) {
                return true;
            }
        }
    }
    return false;
}

}  // namespace

void ResetFilter() {
    g_lastText.clear();
    g_lastTick = 0;
}

bool ShouldEmit(const wchar_t* text) {
    if (!text || !*text) {
        return false;
    }

    std::wstring value(text);
    if (value.size() < kMinLength) {
        return false;
    }

    if (IsMostlyNumeric(value) || IsNoiseLabel(value)) {
        return false;
    }

    const DWORD now = GetTickCount();
    if (value == g_lastText && now - g_lastTick < kDebounceMs) {
        return false;
    }

    g_lastText = value;
    g_lastTick = now;
    return true;
}

}  // namespace uth
