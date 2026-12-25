#include "log.h"

#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <ctime>
#include <mutex>
#include <string>

namespace dxfix {
namespace {

std::mutex g_mutex;
FILE* g_file = nullptr;
bool g_enabled = false;

}  // namespace

void LogInit(bool enabled) {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_enabled = enabled;
    if (!enabled || g_file != nullptr) return;

    wchar_t temp[MAX_PATH] = {};
    const DWORD n = GetTempPathW(MAX_PATH, temp);
    if (n == 0 || n >= MAX_PATH) return;
    std::wstring path(temp, n);
    if (path.empty() || path.back() != L'\\') path.push_back(L'\\');
    path += L"dxfix11.log";

    g_file = _wfopen(path.c_str(), L"a");
}

bool LogEnabled() { return g_enabled; }

void Logf(const char* fmt, ...) {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (!g_enabled || g_file == nullptr) return;

    SYSTEMTIME st;
    GetLocalTime(&st);
    std::fprintf(g_file, "[%04u-%02u-%02u %02u:%02u:%02u.%03u] ",
                 st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute,
                 st.wSecond, st.wMilliseconds);

    va_list ap;
    va_start(ap, fmt);
    std::vfprintf(g_file, fmt, ap);
    va_end(ap);

    std::fputc('\n', g_file);
    std::fflush(g_file);
}

}  // namespace dxfix
