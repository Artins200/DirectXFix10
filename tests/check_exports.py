#!/usr/bin/env python3
"""Small dependency-free PE export/import checker for the d3d11 proxy."""

from __future__ import annotations

import struct
import sys
from pathlib import Path

EXPECTED = {
    "D3D11CreateDevice",
    "D3D11CreateDeviceAndSwapChain",
    "D3D11CoreCreateDevice",
    "D3D11CoreCreateLayeredDevice",
    "D3D11CoreGetLayeredDeviceSize",
    "D3D11CoreRegisterLayers",
    "D3D11On12CreateDevice",
    "OpenAdapter10",
    "OpenAdapter10_2",
}

# The Windows x86 import libraries use stdcall-decorated names.  The proxy
# publishes both spellings so GetProcAddress and statically linked callers work.
X86_DECORATED = {
    "D3D11CreateDevice": "D3D11CreateDevice@40",
    "D3D11CreateDeviceAndSwapChain": "D3D11CreateDeviceAndSwapChain@48",
    "D3D11CoreCreateDevice": "D3D11CoreCreateDevice@40",
    "D3D11CoreCreateLayeredDevice": "D3D11CoreCreateLayeredDevice@20",
    "D3D11CoreGetLayeredDeviceSize": "D3D11CoreGetLayeredDeviceSize@8",
    "D3D11CoreRegisterLayers": "D3D11CoreRegisterLayers@8",
    "D3D11On12CreateDevice": "D3D11On12CreateDevice@40",
    "OpenAdapter10": "OpenAdapter10@4",
    "OpenAdapter10_2": "OpenAdapter10_2@4",
}


class PEFile:
    def __init__(self, path: Path):
        self.path = path
        self.data = path.read_bytes()
        if len(self.data) < 0x40 or self.u16(0) != 0x5A4D:
            raise ValueError("not a DOS/PE file")
        self.pe = self.u32(0x3C)
        if self.u32(self.pe) != 0x00004550:
            raise ValueError("invalid PE signature")
        self.machine = self.u16(self.pe + 4)
        self.sections = self.u16(self.pe + 6)
        optional_size = self.u16(self.pe + 20)
        self.optional = self.pe + 24
        magic = self.u16(self.optional)
        if magic == 0x10B:
            expected_machine = 0x14C  # PE32 / x86
            self.directory_count_offset = self.optional + 92
            self.directories = self.optional + 96
        elif magic == 0x20B:
            expected_machine = 0x8664  # PE32+ / x64
            self.directory_count_offset = self.optional + 108
            self.directories = self.optional + 112
        else:
            raise ValueError("unknown optional-header format")
        if self.machine != expected_machine:
            raise ValueError(
                f"PE machine 0x{self.machine:x} does not match optional-header magic 0x{magic:x}"
            )
        if self.u32(self.directory_count_offset) < 2:
            raise ValueError("PE has no export/import data directories")
        self.section_table = self.optional + optional_size
        self.section_data = []
        for index in range(self.sections):
            offset = self.section_table + index * 40
            virtual_size = self.u32(offset + 8)
            virtual_address = self.u32(offset + 12)
            raw_size = self.u32(offset + 16)
            raw_address = self.u32(offset + 20)
            self.section_data.append(
                (virtual_address, max(virtual_size, raw_size), raw_address)
            )

    def u16(self, offset: int) -> int:
        return struct.unpack_from("<H", self.data, offset)[0]

    def u32(self, offset: int) -> int:
        return struct.unpack_from("<I", self.data, offset)[0]

    def rva_offset(self, rva: int) -> int:
        for virtual_address, size, raw_address in self.section_data:
            if virtual_address <= rva < virtual_address + size:
                return raw_address + rva - virtual_address
        # RVAs in the PE headers are also valid file offsets.
        if rva < len(self.data):
            return rva
        raise ValueError(f"RVA 0x{rva:x} is not mapped")

    def c_string(self, rva: int) -> str:
        offset = self.rva_offset(rva)
        end = self.data.find(b"\0", offset)
        if end < 0:
            raise ValueError("unterminated PE string")
        return self.data[offset:end].decode("ascii", errors="replace")

    def directory_rva(self, index: int) -> int:
        return self.u32(self.directories + index * 8)

    def export_addresses(self) -> dict[str, int]:
        directory = self.rva_offset(self.directory_rva(0))
        function_count = self.u32(directory + 20)
        name_count = self.u32(directory + 24)
        functions_rva = self.u32(directory + 28)
        names_rva = self.u32(directory + 32)
        ordinals_rva = self.u32(directory + 36)
        functions = self.rva_offset(functions_rva)
        names = self.rva_offset(names_rva)
        ordinals = self.rva_offset(ordinals_rva)
        result = {}
        for index in range(name_count):
            name = self.c_string(self.u32(names + index * 4))
            ordinal = self.u16(ordinals + index * 2)
            if ordinal >= function_count:
                raise ValueError(f"export ordinal {ordinal} is out of range for {name}")
            result[name] = self.u32(functions + ordinal * 4)
        return result

    def exports(self) -> set[str]:
        return set(self.export_addresses())

    def imports(self) -> set[str]:
        directory_rva = self.directory_rva(1)
        if directory_rva == 0:
            return set()
        directory = self.rva_offset(directory_rva)
        result = set()
        for index in range(4096):
            descriptor = directory + index * 20
            if self.u32(descriptor) == 0 and self.u32(descriptor + 12) == 0:
                break
            name_rva = self.u32(descriptor + 12)
            if name_rva:
                result.add(self.c_string(name_rva).lower())
        return result


def check(path: Path) -> None:
    pe = PEFile(path)
    addresses = pe.export_addresses()
    exports = set(addresses)
    if pe.machine == 0x14C:
        required = EXPECTED | set(X86_DECORATED.values())
        allowed = required
    else:
        required = EXPECTED
        allowed = EXPECTED
    missing = required - exports
    extra = exports - allowed
    if missing or extra:
        raise ValueError(f"export mismatch; missing={sorted(missing)}, extra={sorted(extra)}")
    if pe.machine == 0x14C:
        for canonical, decorated in X86_DECORATED.items():
            if addresses[canonical] != addresses[decorated]:
                raise ValueError(f"x86 alias {decorated} does not target {canonical}")
    imports = pe.imports()
    if "d3d11.dll" in imports:
        raise ValueError("proxy unexpectedly imports d3d11.dll")
    suffix = " plus x86 stdcall aliases" if pe.machine == 0x14C else ""
    print(f"OK {path}: {len(EXPECTED)} canonical exports{suffix}; no d3d11.dll import")


def main(argv: list[str]) -> int:
    if not argv:
        print(f"usage: {Path(sys.argv[0]).name} <d3d11.dll> [...]", file=sys.stderr)
        return 2
    try:
        for name in argv:
            check(Path(name))
    except (OSError, ValueError, struct.error) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
