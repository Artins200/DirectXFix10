DirectXFix10 compatibility shim
===============================

Place the architecture-matching d3d11.dll next to the application executable,
or in a directory already searched by that application. The matching INI file
is optional; defaults are used when it is absent.

x64 applications require the x64 DLL. 32-bit applications require the x86 DLL.
Do not copy both DLLs into the same directory under the same filename, and do
not copy the shim into System32 or SysWOW64.

From an elevated terminal, the installed deployment helper can be used:

  deploy-shim.cmd "C:\\Games\\Example\\game.exe"

The helper reads the executable's PE architecture, verifies the selected DLL,
stages the new file before replacing the target, backs up an existing target
DLL, and installs dxfix11.ini only when it is absent.

Configuration is read from dxfix11.ini beside this DLL. Environment variables
DXFIX_MODE, DXFIX_SPOOF_FL, DXFIX_REQUIRE_FL and DXFIX_LOG override INI values.
Diagnostics are written to %TEMP%\\dxfix11.log when logging is enabled.

The emu mode is a detection/no-op fallback, not a software renderer. It cannot
create real textures, shaders, swap chains, or display frames. For rendering,
use proxy/auto mode with a genuine Windows Direct3D 11 runtime.

The installer provides dxfix-setup.exe. Its optional reboot task uses the
native Inno Setup restart prompt and is selected by default; clear it if a
restart is not wanted. The optional DirectX End-User Runtime task installs
legacy components from Microsoft's offline June 2010 package, not the
Direct3D 11 runtime built into Windows 10/11. The package is hash-checked and
installed with DXSETUP.exe /silent, without downloading components during setup.
It runs with setup's elevated credentials before file copying, and a DirectX
failure stops setup instead of reporting a successful installation.
The optional registry task only creates .reg backups; it does
not change DirectX Version or InstalledVersion values.

Canonical exports are listed in src/dxfix11/dxfix11.def. The x86 build also
provides stdcall-decorated aliases for existing import libraries. Applications
that directly require other d3d11 exports may not work. Feature-level spoofing
changes reported metadata only; it does not add hardware capabilities.
