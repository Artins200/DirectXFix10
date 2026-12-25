#include "config.h"

#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace dxfix {
namespace {

std::string Trim(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

std::string Lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

bool ParseBool(const std::string& v, bool fallback) {
    const std::string s = Lower(Trim(v));
    if (s == "1" || s == "true" || s == "yes" || s == "on") return true;
    if (s == "0" || s == "false" || s == "no" || s == "off") return false;
    return fallback;
}

bool ParseMode(const std::string& v, Mode* out) {
    const std::string s = Lower(Trim(v));
    if (s == "auto") { *out = Mode::Auto; return true; }
    if (s == "proxy") { *out = Mode::Proxy; return true; }
    if (s == "emu" || s == "emulator") { *out = Mode::Emu; return true; }
    return false;
}

}  // namespace

int ParseFeatureLevel(const std::string& text) {
    const std::string s = Lower(Trim(text));
    if (s.empty()) return 0;

    // Hex form: 0xb000 or b000h.  Require the whole string to be digits;
    // std::stoul alone would silently accept a valid prefix such as 0xb000junk.
    const bool hex_prefix = s.rfind("0x", 0) == 0;
    const bool hex_suffix = s.size() > 1 && s.back() == 'h';
    if (hex_prefix || hex_suffix) {
        const std::string digits = hex_prefix ? s.substr(2) : s.substr(0, s.size() - 1);
        if (digits.empty()) return 0;
        for (unsigned char c : digits) {
            if (!std::isxdigit(c)) return 0;
        }
        try {
            size_t consumed = 0;
            const unsigned long value = std::stoul(digits, &consumed, 16);
            if (consumed != digits.size() || value > 0x7fffffffUL) return 0;
            return static_cast<int>(value);
        } catch (...) {
            return 0;
        }
    }

    // Decimal form: "11.0", "10.1", "9.3", or a bare major "11" => 11.0.
    const size_t dot = s.find('.');
    if (dot != std::string::npos && s.find('.', dot + 1) != std::string::npos) return 0;
    const std::string major_text = s.substr(0, dot);
    const std::string minor_text = dot == std::string::npos ? "0" : s.substr(dot + 1);
    if (major_text.empty() || minor_text.empty()) return 0;
    for (unsigned char c : major_text) {
        if (!std::isdigit(c)) return 0;
    }
    for (unsigned char c : minor_text) {
        if (!std::isdigit(c)) return 0;
    }

    try {
        size_t major_consumed = 0, minor_consumed = 0;
        const unsigned long major = std::stoul(major_text, &major_consumed, 10);
        const unsigned long minor = std::stoul(minor_text, &minor_consumed, 10);
        if (major_consumed != major_text.size() || minor_consumed != minor_text.size() ||
            major > 100 || minor > 100) return 0;
        if (major == 9 && minor >= 1 && minor <= 3) return FL_9_1 + (minor - 1) * 0x100;
        if (major == 10 && (minor == 0 || minor == 1)) return minor == 0 ? FL_10_0 : FL_10_1;
        if (major == 11 && (minor == 0 || minor == 1)) return minor == 0 ? FL_11_0 : FL_11_1;
        if (major == 12 && (minor == 0 || minor == 1)) return minor == 0 ? FL_12_0 : FL_12_1;
    } catch (...) {
        return 0;
    }
    return 0;
}

std::string FeatureLevelName(int fl) {
    switch (fl) {
        case FL_9_1:  return "9.1";
        case FL_9_2:  return "9.2";
        case FL_9_3:  return "9.3";
        case FL_10_0: return "10.0";
        case FL_10_1: return "10.1";
        case FL_11_0: return "11.0";
        case FL_11_1: return "11.1";
        case FL_12_0: return "12.0";
        case FL_12_1: return "12.1";
        default: break;
    }
    char buf[16];
    std::snprintf(buf, sizeof(buf), "0x%04x", static_cast<unsigned>(fl));
    return buf;
}

std::string ModeName(Mode m) {
    switch (m) {
        case Mode::Auto:  return "auto";
        case Mode::Proxy: return "proxy";
        case Mode::Emu:   return "emu";
    }
    return "?";
}

Config ParseIni(const std::string& text) {
    Config cfg;
    std::istringstream is(text);
    std::string line;
    bool in_dxfix = false;
    while (std::getline(is, line)) {
        // Strip comments.
        const size_t hash = line.find_first_of(";#");
        if (hash != std::string::npos) line = line.substr(0, hash);
        line = Trim(line);
        if (line.empty()) continue;

        if (line.front() == '[' && line.back() == ']') {
            in_dxfix = (Lower(Trim(line.substr(1, line.size() - 2))) == "dxfix");
            continue;
        }
        if (!in_dxfix) continue;

        const size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = Lower(Trim(line.substr(0, eq)));
        const std::string val = Trim(line.substr(eq + 1));

        if (key == "mode") {
            Mode m;
            if (ParseMode(val, &m)) cfg.mode = m;
        } else if (key == "spoof_feature_level" || key == "spoof") {
            cfg.spoof_feature_level = ParseBool(val, cfg.spoof_feature_level);
        } else if (key == "require_feature_level" || key == "require") {
            const int fl = ParseFeatureLevel(val);
            const std::string normalized = Lower(Trim(val));
            if (fl != 0 || normalized == "0" || normalized == "0.0" ||
                normalized == "0x0" || normalized == "0h") {
                cfg.require_feature_level = fl;
            }
        } else if (key == "log") {
            cfg.log = ParseBool(val, cfg.log);
        }
    }
    return cfg;
}

void ApplyEnv(Config& cfg, const std::map<std::string, std::string>& env) {
    auto get = [&](const char* key) -> const std::string* {
        auto it = env.find(key);
        return it == env.end() ? nullptr : &it->second;
    };
    if (const std::string* v = get("DXFIX_MODE")) {
        Mode m;
        if (ParseMode(*v, &m)) cfg.mode = m;
    }
    if (const std::string* v = get("DXFIX_SPOOF_FL")) {
        cfg.spoof_feature_level = ParseBool(*v, cfg.spoof_feature_level);
    }
    if (const std::string* v = get("DXFIX_REQUIRE_FL")) {
        const int fl = ParseFeatureLevel(*v);
        const std::string normalized = Lower(Trim(*v));
        if (fl != 0 || normalized == "0" || normalized == "0.0" ||
            normalized == "0x0" || normalized == "0h") {
            cfg.require_feature_level = fl;
        }
    }
    if (const std::string* v = get("DXFIX_LOG")) {
        cfg.log = ParseBool(*v, cfg.log);
    }
}

Config LoadConfig(const std::string& ini_path,
                  const std::map<std::string, std::string>& env) {
    std::string text;
    // u8path preserves non-ASCII DLL directories on Windows; a narrow
    // ifstream path would otherwise be interpreted using the ANSI code page.
    std::ifstream f(std::filesystem::u8path(ini_path), std::ios::binary);
    if (f) {
        std::ostringstream ss;
        ss << f.rdbuf();
        text = ss.str();
    }
    Config cfg = ParseIni(text);
    ApplyEnv(cfg, env);
    return cfg;
}

}  // namespace dxfix
