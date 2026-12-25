#include "config.h"

#include <cstdlib>
#include <iostream>
#include <map>
#include <string>

namespace {

int failures = 0;

void Check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

void TestFeatureLevels() {
    using namespace dxfix;
    Check(ParseFeatureLevel("11.0") == FL_11_0, "parse 11.0");
    Check(ParseFeatureLevel("11") == FL_11_0, "parse bare 11");
    Check(ParseFeatureLevel("10.1") == FL_10_1, "parse 10.1");
    Check(ParseFeatureLevel("9.3") == FL_9_3, "parse 9.3");
    Check(ParseFeatureLevel("0xb000") == FL_11_0, "parse hexadecimal");
    Check(ParseFeatureLevel("b000h") == FL_11_0, "parse hexadecimal suffix");
    Check(ParseFeatureLevel(" 11.0 ") == FL_11_0, "trim feature level");
    Check(ParseFeatureLevel("nonsense") == 0, "reject nonsense");
    Check(ParseFeatureLevel("0xb000junk") == 0, "reject hexadecimal suffix garbage");
    Check(ParseFeatureLevel("11.0junk") == 0, "reject decimal suffix garbage");
    Check(ParseFeatureLevel("11.") == 0, "reject missing minor version");
    Check(ParseFeatureLevel("11.0.0") == 0, "reject repeated decimal point");
    Check(ParseFeatureLevel("-1") == 0, "reject negative version");
    Check(FeatureLevelName(FL_11_0) == "11.0", "feature level name");

}

void TestIni() {
    using namespace dxfix;
    const Config cfg = ParseIni(
        "; comment\n"
        "[other]\n"
        "mode=emu\n"
        "[dxfix]\n"
        "mode=proxy\n"
        "spoof_feature_level=true\n"
        "require_feature_level=11.0\n"
        "log=off\n");
    Check(cfg.mode == Mode::Proxy, "INI mode");
    Check(cfg.spoof_feature_level, "INI spoof");
    Check(cfg.require_feature_level == FL_11_0, "INI required level");
    Check(!cfg.log, "INI log");

    const Config zero_cfg = ParseIni("[dxfix]\nrequire_feature_level=0x0\n");
    Check(zero_cfg.require_feature_level == 0, "INI hexadecimal zero clears requirement");
}

void TestEnvironment() {
    using namespace dxfix;
    Config cfg = ParseIni("[dxfix]\nmode=auto\nspoof=true\n");
    const std::map<std::string, std::string> env = {
        {"DXFIX_MODE", "emu"},
        {"DXFIX_SPOOF_FL", "false"},
        {"DXFIX_REQUIRE_FL", "10.1"},
        {"DXFIX_LOG", "0"},
    };
    ApplyEnv(cfg, env);
    Check(cfg.mode == Mode::Emu, "environment mode overrides INI");
    Check(!cfg.spoof_feature_level, "environment spoof overrides INI");
    Check(cfg.require_feature_level == FL_10_1, "environment required level");
    Check(!cfg.log, "environment log");

    ApplyEnv(cfg, {{"DXFIX_REQUIRE_FL", "11.0junk"}, {"DXFIX_MODE", "invalid"}});
    Check(cfg.require_feature_level == FL_10_1, "invalid environment level is ignored");
    Check(cfg.mode == Mode::Emu, "invalid environment mode is ignored");
    ApplyEnv(cfg, {{"DXFIX_REQUIRE_FL", "0.0"}});
    Check(cfg.require_feature_level == 0, "zero environment level clears requirement");
}

}  // namespace

int main() {
    TestFeatureLevels();
    TestIni();
    TestEnvironment();
    if (failures != 0) {
        std::cerr << failures << " test(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "All configuration tests passed\n";
    return EXIT_SUCCESS;
}
