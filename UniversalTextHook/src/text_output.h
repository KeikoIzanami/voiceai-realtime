#pragma once

#include <string>

namespace uth {

void InitOutput();
void ShutdownOutput();
void EmitText(const wchar_t* source, const wchar_t* text);

}  // namespace uth
