$ErrorActionPreference = 'Stop'

# Official Microsoft DirectX End-User Runtime web installer.  This installs
# legacy side-by-side components; it does not replace the Direct3D 11 runtime
# built into Windows 10/11.  The shim does not redistribute this executable.
$uri = 'https://download.microsoft.com/download/1/7/1/1718CCC4-6315-4D8E-9543-8E28A4E18C4C/dxwebsetup.exe'
$setup = Join-Path $env:TEMP ("dxfix11-dxwebsetup-" + [Guid]::NewGuid().ToString('N') + '.exe')

try {
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
    Invoke-WebRequest -UseBasicParsing -Uri $uri -OutFile $setup

    $signature = Get-AuthenticodeSignature $setup
    if ($signature.Status -ne 'Valid' -or $null -eq $signature.SignerCertificate -or
        $signature.SignerCertificate.Subject -notmatch 'Microsoft') {
        throw 'The downloaded DirectX installer did not have a valid Microsoft signature.'
    }

    # dxwebsetup documents /Q for silent installation.  Do not invent an
    # unsupported /norestart switch: the outer Inno Setup reboot task provides
    # the explicit now/later prompt after this process finishes.
    $process = Start-Process -FilePath $setup -ArgumentList '/Q' -Wait -PassThru
    if ($process.ExitCode -notin @(0, 3010)) {
        throw "DirectX installer returned exit code $($process.ExitCode)."
    }
    Write-Host 'Official DirectX End-User Runtime installation completed.'
}
finally {
    Remove-Item -LiteralPath $setup -Force -ErrorAction SilentlyContinue
}
