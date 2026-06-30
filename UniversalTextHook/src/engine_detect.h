#pragma once

#include <string>

namespace uth {

enum class EngineKind {
    Unknown,
    Unity,
    Unreal,
    Godot,
    RenPy,
};

struct EngineInfo {
    EngineKind kind = EngineKind::Unknown;
    std::wstring detail;
};

EngineInfo DetectEngine();
void LogEngineAdvice(const EngineInfo& info);

}  // namespace uth
