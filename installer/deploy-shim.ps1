[CmdletBinding()]
param(
    [Parameter(Mandatory = $true, Position = 0)]
    [string]$ExePath,

    [string]$InstallRoot = $PSScriptRoot
)

$ErrorActionPreference = 'Stop'

function Get-PEMachine {
    param([Parameter(Mandatory = $true)][string]$Path)

    $stream = [System.IO.File]::OpenRead($Path)
    try {
        $reader = [System.IO.BinaryReader]::new($stream)
        if ($reader.ReadUInt16() -ne 0x5A4D) {
            throw "Not a PE file: $Path"
        }
        if ($stream.Length -lt 0x40) {
            throw "Truncated PE file: $Path"
        }
        $stream.Position = 0x3C
        $peOffset = [int64]$reader.ReadUInt32()
        if ($peOffset -lt 0 -or $peOffset + 6 -gt $stream.Length) {
            throw "Invalid PE header offset: $Path"
        }
        $stream.Position = $peOffset
        if ($reader.ReadUInt32() -ne 0x00004550) {
            throw "Invalid PE signature: $Path"
        }
        return [int]($reader.ReadUInt16())
    }
    finally {
        $stream.Dispose()
    }
}

function Normalize-FullPath {
    param([Parameter(Mandatory = $true)][string]$Path)
    $fullPath = [System.IO.Path]::GetFullPath($Path)
    return $fullPath.TrimEnd([char[]]@([char]92, [char]47))
}

function Test-SystemDirectory {
    param([Parameter(Mandatory = $true)][string]$Directory)

    $candidate = Normalize-FullPath $Directory
    foreach ($systemDirectory in $systemDirectories) {
        $root = Normalize-FullPath $systemDirectory
        if ([string]::Equals($candidate, $root,
                [System.StringComparison]::OrdinalIgnoreCase) -or
            $candidate.StartsWith($root + [char]92,
                [System.StringComparison]::OrdinalIgnoreCase)) {
            return $true
        }
    }
    return $false
}

$fullExe = (Resolve-Path -LiteralPath $ExePath).ProviderPath
$machine = Get-PEMachine $fullExe
switch ($machine) {
    0x14C { $architecture = 'x86' }
    0x8664 { $architecture = 'x64' }
    default { throw "Unsupported executable architecture 0x$($machine.ToString('X')): $fullExe" }
}

$source = Join-Path $InstallRoot $architecture 'd3d11.dll'
if (-not (Test-Path -LiteralPath $source -PathType Leaf)) {
    throw "Shim not found: $source"
}
if ((Get-PEMachine $source) -ne $machine) {
    throw "The shim architecture does not match $fullExe"
}

$targetDirectory = Split-Path -Parent $fullExe
$target = Join-Path $targetDirectory 'd3d11.dll'
if (Test-Path -LiteralPath $target -PathType Container) {
    throw "Target is a directory, not a DLL: $target"
}
$systemDirectories = @(
    (Join-Path $env:SystemRoot 'System32'),
    (Join-Path $env:SystemRoot 'SysWOW64')
)
if (Test-SystemDirectory $targetDirectory) {
    throw 'Refusing to replace a DLL in or below a Windows system directory.'
}

$sourceFullPath = Normalize-FullPath $source
$targetFullPath = Normalize-FullPath $target
if (-not [string]::Equals($sourceFullPath, $targetFullPath,
        [System.StringComparison]::OrdinalIgnoreCase)) {
    $staged = Join-Path $targetDirectory ("d3d11.dll.dxfix-new-" + [Guid]::NewGuid().ToString('N'))
    try {
        # Finish reading the source before touching an existing target.
        Copy-Item -LiteralPath $source -Destination $staged
        if (Test-Path -LiteralPath $target -PathType Leaf) {
            $backupBase = "$target.dxfix-backup-$(Get-Date -Format 'yyyyMMdd-HHmmss')"
            $backup = $backupBase
            $suffix = 1
            while (Test-Path -LiteralPath $backup) {
                $backup = "$backupBase-$suffix"
                $suffix++
            }
            # Replace and back up in one filesystem operation.  The staged file
            # is on the same volume because it was created beside the target.
            [System.IO.File]::Replace($staged, $target, $backup)
            Write-Host "Previous DLL saved as: $backup"
        }
        else {
            Move-Item -LiteralPath $staged -Destination $target
        }
    }
    finally {
        if (Test-Path -LiteralPath $staged -PathType Leaf) {
            Remove-Item -LiteralPath $staged -Force -ErrorAction SilentlyContinue
        }
    }
}

$iniSource = Join-Path $InstallRoot 'dxfix11.ini'
$iniTarget = Join-Path $targetDirectory 'dxfix11.ini'
if ((Test-Path -LiteralPath $iniSource -PathType Leaf) -and
    (-not (Test-Path -LiteralPath $iniTarget -PathType Leaf))) {
    Copy-Item -LiteralPath $iniSource -Destination $iniTarget
}

Write-Host "Installed $architecture shim next to: $fullExe"
Write-Host "Target DLL: $target"
Write-Host 'Restart the application after deployment.'
