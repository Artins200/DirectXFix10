[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'

# This script is intentionally backup-only.  The legacy DirectX Version and
# InstalledVersion values are not a supported way to install or repair the
# Direct3D 11 runtime built into Windows 10/11.  Changing them can make apps
# report a runtime which is not present, so this script never writes them.
#
# The Inno Setup task which invokes this script is opt-in.  Both registry views
# are exported before any user is asked to rely on the backup.
$subkey = 'SOFTWARE\Microsoft\DirectX'
$backupRoot = Join-Path $env:ProgramData 'DirectXFix10\registry-backups'
New-Item -ItemType Directory -Path $backupRoot -Force | Out-Null
$timestamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$backupId = [Guid]::NewGuid().ToString('N')
$backupFiles = @()

$views = @(
    @{ Name = '32'; Flag = '/reg:32'; View = [Microsoft.Win32.RegistryView]::Registry32 }
)
if ([Environment]::Is64BitOperatingSystem) {
    $views += @{ Name = '64'; Flag = '/reg:64'; View = [Microsoft.Win32.RegistryView]::Registry64 }
}

foreach ($view in $views) {
    $key = $null
    $base = [Microsoft.Win32.Registry]::OpenBaseKey(
        [Microsoft.Win32.RegistryHive]::LocalMachine, $view.View)
    try {
        $key = $base.OpenSubKey($subkey, $false)
        if ($null -eq $key) {
            Write-Warning "DirectX registry key is absent in the $($view.Name)-bit view; skipping it."
            continue
        }
        $key.Close()

        $backup = Join-Path $backupRoot "directx-$timestamp-$backupId-$($view.Name)-bit.reg"
        & reg.exe export "HKLM\$subkey" $backup /y $view.Flag
        if ($LASTEXITCODE -ne 0) {
            throw "Could not create registry backup: $backup"
        }
        $backupFiles += $backup
        Write-Host "Saved $($view.Name)-bit registry backup: $backup"
    }
    finally {
        if ($null -ne $key) { $key.Close() }
        $base.Close()
    }
}

if ($backupFiles.Count -eq 0) {
    Write-Warning 'No DirectX registry key was found; no registry values were changed.'
}
else {
    $backupFiles | Set-Content -Path (Join-Path $backupRoot 'latest-backups.txt') -Encoding UTF8
    Write-Host 'No registry values were changed. Use the .reg files above to restore a backup.'
}
