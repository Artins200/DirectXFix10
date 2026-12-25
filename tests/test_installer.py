#!/usr/bin/env python3
"""Static safety checks for the Inno Setup and PowerShell installer inputs."""

from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
TASK_FLAGS = {
    "checkablealone", "checkedonce", "dontinheritcheck", "exclusive",
    "restart", "unchecked",
}


def require(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


def main() -> int:
    setup_bytes = (ROOT / "installer/dxfix-setup.iss").read_bytes()
    require(setup_bytes.startswith(b"\xef\xbb\xbf"),
            "Inno script must have a UTF-8 BOM for non-ASCII task descriptions")
    setup = setup_bytes.decode("utf-8-sig")
    registry = (ROOT / "installer/fix-directx-registry.ps1").read_text(encoding="utf-8")
    runtime = (ROOT / "installer/install-runtime.ps1").read_text(encoding="utf-8")

    reboot_lines = [line for line in setup.splitlines() if 'Name: "reboot"' in line]
    require(len(reboot_lines) == 1, "expected one reboot task")
    require("restart" in reboot_lines[0], "reboot task must use Inno Setup restart prompt")
    require("unchecked" not in reboot_lines[0], "reboot offer should be selected by default")

    registry_lines = [line for line in setup.splitlines() if 'Name: "fixregistry"' in line]
    require(len(registry_lines) == 1, "expected one registry backup task")
    require("unchecked" in registry_lines[0], "registry task must be opt-in")
    require(".SetValue" not in registry and "reg.exe add" not in registry.lower(),
            "registry backup script must not modify values")
    require("'/q'" in runtime.lower(), "runtime installer must use the documented silent switch")
    require("dxfix-setup" in setup and "OutputBaseFilename" in setup,
            "setup must produce dxfix-setup.exe")

    # Inno tasks are checked by default.  In particular, `checked` is not a
    # valid task flag and makes ISCC reject the whole script.
    in_tasks = False
    for line in setup.splitlines():
        stripped = line.strip()
        if stripped.startswith("[") and stripped.endswith("]"):
            in_tasks = stripped.upper() == "[TASKS]"
            continue
        if in_tasks and "Flags:" in line:
            flags = line.split("Flags:", 1)[1].split(";", 1)[0].split()
            require(set(flags) <= TASK_FLAGS,
                    f"unknown Inno task flag(s): {sorted(set(flags) - TASK_FLAGS)}")

    print("All installer safety checks passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
