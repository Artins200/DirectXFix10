param(
    [string]$LogFile = (Join-Path $env:TEMP 'dxfix11-directx.log')
)

$ErrorActionPreference = 'Stop'
$stage = 'initialization'

function Write-Log {
    param([string]$Message)
    $line = '{0} {1}' -f (Get-Date -Format 'yyyy-MM-dd HH:mm:ss'), $Message
    Add-Content -LiteralPath $LogFile -Value $line -Encoding UTF8 -ErrorAction SilentlyContinue
}

function Get-LogState {
    param([string]$Path)
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) { return $null }
    $item = Get-Item -LiteralPath $Path
    return @{ Length = $item.Length; LastWriteTimeUtc = $item.LastWriteTimeUtc }
}

function Read-LogDelta {
    param([string]$Path, [object]$Before)
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) { return '' }
    $after = Get-Item -LiteralPath $Path
    if ($null -ne $Before -and $after.Length -eq $Before.Length -and
        $after.LastWriteTimeUtc -eq $Before.LastWriteTimeUtc) {
        return ''
    }
    $offset = 0
    if ($null -ne $Before -and $after.Length -gt $Before.Length) {
        $offset = [int]$Before.Length
    }
    $stream = [System.IO.File]::Open(
        $Path, [System.IO.FileMode]::Open, [System.IO.FileAccess]::Read,
        [System.IO.FileShare]::ReadWrite)
    try {
        $stream.Position = $offset
        $reader = New-Object System.IO.StreamReader $stream
        try { return $reader.ReadToEnd() }
        finally { $reader.Dispose() }
    }
    finally { $stream.Dispose() }
}

function Write-DirectXDiagnostics {
    $paths = @(
        (Join-Path $env:SystemRoot 'Logs\DXError.log'),
        (Join-Path $env:SystemRoot 'DXError.log'),
        (Join-Path $env:SystemRoot 'Logs\DirectX.log'),
        (Join-Path $env:SystemRoot 'DirectX.log')
    )
    foreach ($path in $paths) {
        if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { continue }
        try {
            Write-Log "--- $path ---"
            $lines = @([System.IO.File]::ReadAllText($path) -split "`r?`n" | Select-Object -Last 20)
            foreach ($line in $lines) { Write-Log $line }
        } catch {
            Write-Log "Unable to read ${path}: $($_.Exception.Message)"
        }
    }
}

# Use Microsoft's offline June 2010 redistributable.  Unlike the web installer,
# this package does not download components while DXSETUP is running.  It only
# installs legacy side-by-side components; it does not replace the Direct3D 11
# runtime built into Windows 10/11.
$uri = 'https://download.microsoft.com/download/8/4/a/84a35bf1-dafe-4ae8-82af-ad2ae20b6b14/directx_Jun2010_redist.exe'
$expectedSha256 = '053F76DCBB28802E23341B6A787E3B0791C0FA5C8D4D011B1044172DBF89C73B'
$id = [Guid]::NewGuid().ToString('N')
# The June 2010 IExpress extractor and DXSETUP are legacy ANSI applications.
# DXSETUP itself calls GetTempFileName(), so its TEMP/TMP must also be ASCII-only.
# Keep the original Unicode TEMP for the PowerShell log, which handles it correctly.
$workRoot = Join-Path $env:SystemRoot 'Temp'
$userTemp = $env:TEMP
$userTmp = $env:TMP
$env:TEMP = $workRoot
$env:TMP = $workRoot
$setup = Join-Path $workRoot ("dxfix11-directx-" + $id + '.exe')
$extract = Join-Path $workRoot ("dxfix11-directx-" + $id)

Write-Log 'DirectX runtime installation started.'

try {
    # PowerShell 5.1 on Windows 10 must explicitly use TLS 1.2.
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

    $stage = 'download'
    $downloaded = $false
    for ($attempt = 1; $attempt -le 3 -and -not $downloaded; $attempt++) {
        try {
            Remove-Item -LiteralPath $setup -Force -ErrorAction SilentlyContinue
            # A stalled connection must not leave PrepareToInstall waiting forever.
            # PowerShell 5.1 supports TimeoutSec; the hash check below still rejects
            # truncated or substituted packages after a completed response.
            Invoke-WebRequest -UseBasicParsing -Uri $uri -OutFile $setup -TimeoutSec 60
            Write-Log "Download attempt $attempt completed."

            # Pin the official Microsoft package so a truncated or substituted
            # download is rejected without a network-dependent signature check.
            $actualSha256 = (Get-FileHash -LiteralPath $setup -Algorithm SHA256).Hash
            Write-Log "Download attempt $attempt SHA-256: $actualSha256"
            if ($actualSha256 -ne $expectedSha256) {
                throw 'The downloaded DirectX package has an unexpected SHA-256 hash.'
            }
            $downloaded = $true
        } catch {
            Write-Log "Download attempt $attempt failed: $($_.Exception.Message)"
            if ($attempt -eq 3) { throw }
            Start-Sleep -Seconds 2
        }
    }

    $stage = 'extraction'
    Write-Log 'Extracting the official DirectX package.'
    New-Item -ItemType Directory -Path $extract -Force | Out-Null
    # Keep literal quotes in the argument: Start-Process does not quote
    # array elements automatically, and TEMP may contain spaces.
    $targetArg = '/T:' + [char]34 + $extract + [char]34
    $extractProcess = Start-Process -FilePath $setup -ArgumentList @('/Q', '/C', $targetArg) -Wait -PassThru
    if ($extractProcess.ExitCode -ne 0) {
        throw "DirectX package extraction returned exit code $($extractProcess.ExitCode)."
    }

    $dxSetup = Join-Path $extract 'DXSETUP.exe'
    if (-not (Test-Path -LiteralPath $dxSetup -PathType Leaf)) {
        throw 'The DirectX package did not contain DXSETUP.exe.'
    }

    # DXSETUP needs the other extracted cabinet files in its working directory.
    # Some legacy versions can return 0 after an internal error, so retain a
    # snapshot and require a new final success result in DirectX.log as well.
    $stage = 'setup'
    $directXLogPaths = @(
        (Join-Path $env:SystemRoot 'Logs\DirectX.log'),
        (Join-Path $env:SystemRoot 'DirectX.log')
    )
    if ($userTemp) { $directXLogPaths += Join-Path $userTemp 'DirectX.log' }
    $directXLogBefore = @{}
    foreach ($path in $directXLogPaths) {
        $directXLogBefore[$path] = Get-LogState $path
    }

    Write-Log "Starting DXSETUP.exe from $extract."
    $process = Start-Process -FilePath $dxSetup -ArgumentList '/silent' -WorkingDirectory $extract -Wait -PassThru
    Write-Log "DXSETUP.exe returned exit code $($process.ExitCode)."
    if ($process.ExitCode -notin @(0, 3010)) {
        Write-Log 'DXSETUP failed; recent DirectX diagnostics follow.'
        Write-DirectXDiagnostics
        throw "DirectX setup returned exit code $($process.ExitCode)."
    }

    $successFound = $false
    $failureFound = $false
    foreach ($path in $directXLogPaths) {
        $before = $directXLogBefore[$path]
        $after = Get-LogState $path
        if ($null -eq $after) { continue }
        if ($null -ne $before -and $after.Length -eq $before.Length -and
            $after.LastWriteTimeUtc -eq $before.LastWriteTimeUtc) {
            continue
        }
        $newLog = Read-LogDelta $path $before
        $results = @($newLog -split "`r?`n" | Where-Object {
            $_ -match 'Installation ended with value'
        })
        foreach ($result in $results) {
            if ($result -match 'Installation ended with value 0 = Installation succeeded') {
                $successFound = $true
            } else {
                $failureFound = $true
            }
        }
    }
    if ($failureFound -or -not $successFound) {
        Write-Log 'DXSETUP did not report a successful final result in DirectX.log.'
        Write-DirectXDiagnostics
        throw 'DXSETUP did not report successful completion; see DirectX.log and DXError.log.'
    }
    Write-Log 'DXSETUP reported Installation succeeded in DirectX.log.'
    Write-Log 'Official offline DirectX End-User Runtime installation completed.'
}
catch {
    $message = "${stage}: $($_.Exception.Message)"
    [Console]::Error.WriteLine($message)
    Write-Log $message
    throw
}
finally {
    Remove-Item -LiteralPath $setup -Force -ErrorAction SilentlyContinue
    if (Test-Path -LiteralPath $extract) {
        Remove-Item -LiteralPath $extract -Recurse -Force -ErrorAction SilentlyContinue
    }
    if ($null -ne $userTemp) { $env:TEMP = $userTemp }
    else { Remove-Item Env:TEMP -ErrorAction SilentlyContinue }
    if ($null -ne $userTmp) { $env:TMP = $userTmp }
    else { Remove-Item Env:TMP -ErrorAction SilentlyContinue }
}
