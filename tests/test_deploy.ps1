[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$X86Dll,
    [Parameter(Mandatory = $true)][string]$X64Dll
)

$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot
$deploy = Join-Path $repoRoot 'installer/deploy-shim.ps1'
$temp = Join-Path ([System.IO.Path]::GetTempPath()) ("dxfix-deploy-test-" + [Guid]::NewGuid().ToString('N'))

function Assert-True {
    param([bool]$Condition, [string]$Message)
    if (-not $Condition) { throw $Message }
}

function Assert-Throws {
    param([scriptblock]$Action, [string]$Message)
    $threw = $false
    try { & $Action } catch { $threw = $true }
    if (-not $threw) { throw $Message }
}

function New-FakePE {
    param([Parameter(Mandatory = $true)][string]$Path, [Parameter(Mandatory = $true)][uint16]$Machine)
    $bytes = [byte[]]::new(0x100)
    [BitConverter]::GetBytes([uint16]0x5A4D).CopyTo($bytes, 0)
    [BitConverter]::GetBytes([uint32]0x80).CopyTo($bytes, 0x3C)
    [BitConverter]::GetBytes([uint32]0x00004550).CopyTo($bytes, 0x80)
    [BitConverter]::GetBytes($Machine).CopyTo($bytes, 0x84)
    [System.IO.File]::WriteAllBytes($Path, $bytes)
}

function New-Directory {
    param([Parameter(Mandatory = $true)][string]$Path)
    New-Item -ItemType Directory -Force -Path $Path | Out-Null
}

function Get-FileHashValue {
    param([Parameter(Mandatory = $true)][string]$Path)
    return (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash
}

try {
    $installRoot = Join-Path $temp 'install'
    New-Directory (Join-Path $installRoot 'x86')
    New-Directory (Join-Path $installRoot 'x64')
    Copy-Item -LiteralPath $X86Dll -Destination (Join-Path $installRoot 'x86/d3d11.dll')
    Copy-Item -LiteralPath $X64Dll -Destination (Join-Path $installRoot 'x64/d3d11.dll')
    Copy-Item -LiteralPath (Join-Path $repoRoot 'installer/dxfix11.ini') -Destination (Join-Path $installRoot 'dxfix11.ini')

    $gameDir = Join-Path $temp 'game'
    New-Directory $gameDir
    $game64 = Join-Path $gameDir 'game64.exe'
    New-FakePE $game64 0x8664
    & $deploy -ExePath $game64 -InstallRoot $installRoot
    $target = Join-Path $gameDir 'd3d11.dll'
    Assert-True (Test-Path -LiteralPath $target -PathType Leaf) 'x64 shim was not deployed'
    Assert-True ((Get-FileHashValue $target) -eq (Get-FileHashValue $X64Dll)) 'x64 shim content differs'
    Assert-True (Test-Path -LiteralPath (Join-Path $gameDir 'dxfix11.ini') -PathType Leaf) 'default INI was not deployed'

    # An existing target is backed up, and an existing INI is never overwritten.
    $oldBytes = [byte[]](1, 2, 3, 4, 5)
    [System.IO.File]::WriteAllBytes($target, $oldBytes)
    [System.IO.File]::WriteAllText((Join-Path $gameDir 'dxfix11.ini'), 'custom-setting')
    & $deploy -ExePath $game64 -InstallRoot $installRoot
    $backups = @(Get-ChildItem -LiteralPath $gameDir -Filter 'd3d11.dll.dxfix-backup-*' -File)
    Assert-True ($backups.Count -ge 1) 'existing target was not backed up'
    Assert-True (([Convert]::ToBase64String([System.IO.File]::ReadAllBytes($backups[0].FullName))) -eq ([Convert]::ToBase64String($oldBytes))) 'backup content differs'
    Assert-True ((Get-FileHashValue $target) -eq (Get-FileHashValue $X64Dll)) 'replacement target content differs'
    Assert-True (([System.IO.File]::ReadAllText((Join-Path $gameDir 'dxfix11.ini'))) -eq 'custom-setting') 'existing INI was overwritten'

    # A DLL with the wrong machine type must be rejected.
    $mismatchRoot = Join-Path $temp 'mismatch'
    New-Directory (Join-Path $mismatchRoot 'x86')
    Copy-Item -LiteralPath $X64Dll -Destination (Join-Path $mismatchRoot 'x86/d3d11.dll')
    $game86 = Join-Path $temp 'game86.exe'
    New-FakePE $game86 0x14C
    Assert-Throws { & $deploy -ExePath $game86 -InstallRoot $mismatchRoot } 'architecture mismatch was accepted'
    & $deploy -ExePath $game86 -InstallRoot $installRoot
    $target86 = Join-Path $temp 'd3d11.dll'
    Assert-True ((Get-FileHashValue $target86) -eq (Get-FileHashValue $X86Dll)) 'x86 shim content differs'

    # Use a fake Windows root so the system-directory guard is tested safely.
    $fakeWindows = Join-Path $temp 'fake-windows'
    $nestedSystem = Join-Path $fakeWindows 'System32/nested'
    New-Directory $nestedSystem
    $systemExe = Join-Path $nestedSystem 'game.exe'
    New-FakePE $systemExe 0x8664
    $oldSystemRoot = $env:SystemRoot
    try {
        $env:SystemRoot = $fakeWindows
        Assert-Throws { & $deploy -ExePath $systemExe -InstallRoot $installRoot } 'nested System32 deployment was accepted'
        Assert-True (-not (Test-Path -LiteralPath (Join-Path $nestedSystem 'd3d11.dll'))) 'system-directory target was created'
    }
    finally {
        $env:SystemRoot = $oldSystemRoot
    }

    Write-Host 'All deployment tests passed'
}
finally {
    Remove-Item -LiteralPath $temp -Recurse -Force -ErrorAction SilentlyContinue
}
