#include "text_output.h"

#include <Windows.h>

#include <fstream>
#include <mutex>
#include <string>

namespace uth {

namespace {

constexpr wchar_t kPipeName[] = L"\\\\.\\pipe\\universal_text_hook";
constexpr wchar_t kLogFileName[] = L"UniversalTextHook.log";

std::mutex g_mutex;
std::wstring g_logPath;
HANDLE g_pipe = INVALID_HANDLE_VALUE;

std::string WideToUtf8(const std::wstring& wide) {
    if (wide.empty()) {
        return {};
    }
    const int size = WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (size <= 1) {
        return {};
    }
    std::string utf8(size - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), -1, utf8.data(), size, nullptr, nullptr);
    return utf8;
}

std::string EscapeJson(const std::string& value) {
    std::string out;
    out.reserve(value.size() + 8);
    for (unsigned char ch : value) {
        switch (ch) {
            case '\\':
                out += "\\\\";
                break;
            case '"':
                out += "\\\"";
                break;
            case '\n':
                out += "\\n";
                break;
            case '\r':
                out += "\\r";
                break;
            case '\t':
                out += "\\t";
                break;
            default:
                if (ch < 0x20) {
                    char buf[8]{};
                    sprintf_s(buf, "\\u%04x", ch);
                    out += buf;
                } else {
                    out += static_cast<char>(ch);
                }
                break;
        }
    }
    return out;
}

void WriteLogLine(const std::string& line) {
    std::lock_guard lock(g_mutex);
    std::ofstream file(g_logPath, std::ios::app);
    if (file) {
        file << line << '\n';
    }
}

bool EnsurePipe() {
    if (g_pipe != INVALID_HANDLE_VALUE) {
        return true;
    }
    g_pipe = CreateFileW(kPipeName, GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    return g_pipe != INVALID_HANDLE_VALUE;
}

void TryPipeWrite(const std::string& line) {
    if (!EnsurePipe()) {
        return;
    }
    const std::string payload = line + "\n";
    DWORD written = 0;
    if (!WriteFile(g_pipe, payload.data(), static_cast<DWORD>(payload.size()), &written, nullptr)) {
        CloseHandle(g_pipe);
        g_pipe = INVALID_HANDLE_VALUE;
    }
}

}  // namespace

void InitOutput() {
    wchar_t modulePath[MAX_PATH]{};
    GetModuleFileNameW(GetModuleHandleW(nullptr), modulePath, MAX_PATH);
    g_logPath = modulePath;
    const auto pos = g_logPath.find_last_of(L"\\/");
    if (pos != std::wstring::npos) {
        g_logPath = g_logPath.substr(0, pos + 1);
    }
    g_logPath += kLogFileName;
}

void ShutdownOutput() {
    if (g_pipe != INVALID_HANDLE_VALUE) {
        CloseHandle(g_pipe);
        g_pipe = INVALID_HANDLE_VALUE;
    }
}

void EmitText(const wchar_t* source, const wchar_t* text) {
    if (!source || !text || !*text) {
        return;
    }

    SYSTEMTIME st{};
    GetLocalTime(&st);

    char timestamp[32]{};
    sprintf_s(
        timestamp,
        "%04u-%02u-%02uT%02u:%02u:%02u",
        st.wYear,
        st.wMonth,
        st.wDay,
        st.wHour,
        st.wMinute,
        st.wSecond);

    const std::string json = std::string(R"({"source":")") + EscapeJson(WideToUtf8(source)) + R"(","text":")" +
                             EscapeJson(WideToUtf8(text)) + R"(","timestamp":")" + timestamp + "\"}";

    WriteLogLine(json);
    TryPipeWrite(json);
}

}  // namespace uth
