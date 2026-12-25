// Minimal file logger (Windows only). Enabled after config is loaded.
#pragma once

namespace dxfix {

// Opens %TEMP%\dxfix11.log for appending when enabled=true.
void LogInit(bool enabled);
bool LogEnabled();

// printf-style, one line per call, flushed. Safe for concurrent use.
void Logf(const char* fmt, ...);

}  // namespace dxfix
