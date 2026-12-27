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
    require('directx_Jun2010_redist.exe' in runtime,
            "runtime installer must use Microsoft's offline package")
    require('053f76dcbb28802e23341b6a787e3b0791c0fa5c8d4d011b1044172dbf89c73b'
            in runtime.lower(), "runtime installer must pin the official package hash")
    require('dxwebsetup.exe' not in runtime.lower(),
            "runtime installer must not use the web installer")
    require('DXSETUP.exe' in runtime and '/silent' in runtime.lower(),
            "runtime installer must extract and run DXSETUP silently")
    require("'/q'" in runtime.lower(), "runtime installer must use the documented extraction switch")
    require('-TimeoutSec' in runtime,
            "runtime downloads must time out so a stalled connection cannot hang setup")
    require("Join-Path $env:SystemRoot 'Temp'" in runtime and
            '$env:TEMP = $workRoot' in runtime and '$env:TMP = $workRoot' in runtime,
            "legacy extractor and DXSETUP must both use an ASCII-only TEMP/TMP")
    require('Installation ended with value 0 = Installation succeeded' in runtime,
            "DXSETUP exit code alone must not be treated as proof of success")
    require("Join-Path $env:SystemRoot 'Logs\\DirectX.log'" in runtime,
            "runtime verification must inspect the Windows Logs DirectX.log")
    require('Source: "install-runtime.ps1"; DestDir: "{tmp}"; '
            'Flags: dontcopy noencryption' in setup,
            "runtime script must be available to PrepareToInstall")
    require('function PrepareToInstall' in setup and
            "ExtractTemporaryFile('install-runtime.ps1')" in setup and
            'Exec(PowerShellPath' in setup and
            '-LogFile' in setup and 'LoadStringFromFile' in setup,
            "DirectX setup must run from PrepareToInstall and report detailed errors")
    require('Write-Log' in runtime and 'catch' in runtime,
            "runtime installer must record the failing stage")
    run_lines = [line for line in setup.splitlines()
                 if 'Filename:' in line and 'install-runtime.ps1' in line]
    require(not run_lines,
            "a postinstall [Run] entry would hide DirectX failures")
    registry_run_lines = [line for line in setup.splitlines()
                          if 'Filename:' in line and 'fix-directx-registry.ps1' in line]
    require(len(registry_run_lines) == 1 and
            'runascurrentuser' in registry_run_lines[0],
            "registry backup must use the elevated setup credentials")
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
