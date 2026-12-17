$ErrorActionPreference = 'Stop'

# Install the official Silicon Labs CP210x Universal Windows Driver.
# This script requires administrator approval and downloads directly from Silicon Labs.

$principal = New-Object Security.Principal.WindowsPrincipal([Security.Principal.WindowsIdentity]::GetCurrent())
$isAdmin = $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)

if (-not $isAdmin) {
    Write-Host 'Windows will ask for administrator permission to install the USB driver.'
    $argsList = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', ('"' + $PSCommandPath + '"'))
    Start-Process -FilePath 'powershell.exe' -ArgumentList $argsList -Verb RunAs
    exit
}

try {
    $downloadUrl = 'https://www.silabs.com/documents/public/software/CP210x_Universal_Windows_Driver.zip'
    $workDir = Join-Path $env:TEMP 'MiniRefrigerator-CP210x-Driver'
    $zipPath = Join-Path $workDir 'CP210x_Universal_Windows_Driver.zip'
    $extractDir = Join-Path $workDir 'driver'

    New-Item -ItemType Directory -Path $workDir -Force | Out-Null
    Write-Host 'Downloading the official Silicon Labs driver...'
    Invoke-WebRequest -Uri $downloadUrl -OutFile $zipPath -UseBasicParsing

    if (Test-Path $extractDir) { Remove-Item $extractDir -Recurse -Force }
    Expand-Archive -LiteralPath $zipPath -DestinationPath $extractDir -Force

    $inf = Get-ChildItem -Path $extractDir -Filter 'silabser.inf' -Recurse | Select-Object -First 1
    if (-not $inf) { throw 'The downloaded package did not contain silabser.inf. No driver was installed.' }

    Write-Host 'Installing the driver through Windows PnPUtil...'
    & pnputil.exe /add-driver $inf.FullName /install
    if ($LASTEXITCODE -ne 0) { throw "PnPUtil returned exit code $LASTEXITCODE." }

    Write-Host ''
    Write-Host 'Driver package submitted to Windows successfully.' -ForegroundColor Green
    Write-Host 'Reconnect the board, then check Device Manager > Ports (COM & LPT).'
}
catch {
    Write-Host ''
    Write-Host "Driver installation failed: $($_.Exception.Message)" -ForegroundColor Red
}
finally {
    Write-Host ''
    Read-Host 'Press Enter to close'
}
