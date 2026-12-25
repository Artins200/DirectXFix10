// DirectXFix10 — dxfix11: configuration and feature-level helpers.
// This header is intentionally free of Windows headers so that the logic
// can be unit-tested natively on any host.
#pragma once

#include <cstdint>
#include <map>
#include <string>

namespace dxfix {

// Raw D3D_FEATURE_LEVEL values (mirror of the Windows SDK enum, kept as plain
// ints so no windows.h is required here).
inline constexpr int FL_9_1  = 0x9100;
inline constexpr int FL_9_2  = 0x9200;
inline constexpr int FL_9_3  = 0x9300;
inline constexpr int FL_10_0 = 0xa000;
inline constexpr int FL_10_1 = 0xa100;
inline constexpr int FL_11_0 = 0xb000;
inline constexpr int FL_11_1 = 0xb100;
inline constexpr int FL_12_0 = 0xc000;
inline constexpr int FL_12_1 = 0xc100;

// Parses "11.0", "10.1", "9.3", "11" (=> 11.0) or "0xb000" style strings.
// Returns 0 when the string cannot be interpreted.
int ParseFeatureLevel(const std::string& text);

// Human-readable name for logs, e.g. 0xb000 -> "11.0". Unknown values are
// rendered as "0x....".
std::string FeatureLevelName(int fl);

// Highest (most capable) level in a list; 0 for an empty/absent list.
template <class T>
int MaxFeatureLevel(const T* levels, int count) {
    int max_level = 0;
    if (levels == nullptr) return 0;
    for (int i = 0; i < count; ++i) {
        int v = static_cast<int>(levels[i]);
        if (v > max_level) max_level = v;
    }
    return max_level;
}

enum class Mode {
    Auto,   // use the real system d3d11.dll when present, otherwise emulate
    Proxy,  // strictly forward to the real system d3d11.dll
    Emu,    // never load the real d3d11.dll, answer with the stub device
};

struct Config {
    Mode mode = Mode::Auto;
    // When true and the created device reports a lower feature level than the
    // application asked for, wrap the device and report the requested level.
    bool spoof_feature_level = false;
    // When non-zero, always report at least this feature level (e.g. 0xb000
    // for "11.0"), regardless of what the application requested.
    int require_feature_level = 0;
    bool log = true;
};

// Parses the INI text. Unknown keys and malformed values are ignored
// (defaults are kept). Recognised section: [dxfix].
Config ParseIni(const std::string& text);

// Applies environment overrides on top of an already parsed config.
// Recognised variables: DXFIX_MODE, DXFIX_SPOOF_FL, DXFIX_REQUIRE_FL,
// DXFIX_LOG. Empty/unknown values are ignored.
void ApplyEnv(Config& cfg, const std::map<std::string, std::string>& env);

// Convenience: read the INI file (missing file => defaults), then apply env
// overrides obtained from `env`.
Config LoadConfig(const std::string& ini_path,
                  const std::map<std::string, std::string>& env);

std::string ModeName(Mode m);

}  // namespace dxfix
