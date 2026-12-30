[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [ValidateSet('Check', 'Build', 'Flash', 'Monitor')]
    [string]$Action,

    [ValidateSet('board', 'lcd', 'snake')]
    [string]$Stage,

    [string]$Port,

    [switch]$PromptForPort
)

$ErrorActionPreference = 'Stop'
$python = Join-Path $PSScriptRoot '.venv\Scripts\python.exe'
$coreDir = Join-Path $PSScriptRoot '.platformio'

function Get-SerialPorts {
    $json = & $python -m platformio device list --serial --json-output
    if ($LASTEXITCODE -ne 0) {
        throw 'Could not list serial ports.'
    }
    $decodedPorts = ($json -join "`n") | ConvertFrom-Json
    foreach ($serialPort in $decodedPorts) {
        $serialPort
    }
}

function Show-SerialPorts {
    param([object[]]$SerialPorts)

    if ($SerialPorts.Count -eq 0) {
        Write-Host 'No serial ports found.'
        return
    }

    foreach ($serialPort in $SerialPorts) {
        Write-Host ("  {0}: {1}" -f $serialPort.port, $serialPort.description)
    }
}

function Show-StLinkDevices {
    Write-Host 'Windows USB device check:'
    try {
        $devices = @(Get-PnpDevice -PresentOnly -ErrorAction Stop | Where-Object {
            $_.FriendlyName -match 'ST[- ]?LINK|STMicroelectronics' -or
            $_.InstanceId -match '^USB\\VID_0483&PID_'
        })
    } catch {
        Write-Host 'Windows PnP details are unavailable. Check Device Manager if needed.'
        return
    }

    if ($devices.Count -eq 0) {
        Write-Host 'No ST USB device found. This is expected while the board is unplugged.'
        return
    }

    foreach ($device in $devices) {
        $deviceName = $device.FriendlyName
        if (-not $deviceName) { $deviceName = $device.InstanceId }
        Write-Host ("  [{0}] {1}" -f $device.Status, $deviceName)
    }
}

if ($Action -in 'Build', 'Flash' -and -not $Stage) {
    Write-Host 'Specify -Stage board, -Stage lcd, or -Stage snake.' -ForegroundColor Red
    exit 1
}

if (-not (Test-Path -LiteralPath $python -PathType Leaf)) {
    Write-Host 'The project-local PlatformIO environment is missing.' -ForegroundColor Red
    Write-Host 'From the PocketF4 directory, recreate it with Python 3.10 or later:'
    Write-Host '  python -m venv .venv'
    Write-Host '  & .\.venv\Scripts\python.exe -m pip install platformio==6.1.19'
    Write-Host 'Then use Check and Build to verify the tools.'
    exit 1
}

$previousCoreDir = $env:PLATFORMIO_CORE_DIR
$env:PLATFORMIO_CORE_DIR = $coreDir
Push-Location -LiteralPath $PSScriptRoot
try {
    switch ($Action) {
        'Check' {
            Write-Host ("Project folder: {0}" -f $PSScriptRoot)
            & $python -m platformio --version
            if ($LASTEXITCODE -ne 0) {
                Write-Host 'Reinstall PlatformIO: & .\.venv\Scripts\python.exe -m pip install platformio==6.1.19'
                exit $LASTEXITCODE
            }

            $openOcd = Join-Path $coreDir 'packages\tool-openocd\bin\openocd.exe'
            if (Test-Path -LiteralPath $openOcd -PathType Leaf) {
                & $openOcd --version
                if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
            } else {
                Write-Host 'OpenOCD is not installed yet. Build a stage to install it.'
            }

            Show-StLinkDevices
            Write-Host 'Serial ports:'
            Show-SerialPorts -SerialPorts @(Get-SerialPorts)
        }

        'Build' {
            $Stage = $Stage.ToLowerInvariant()
            & $python -m platformio run -e $Stage
            if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
            Write-Host ("Firmware: .pio\build\{0}\firmware.bin" -f $Stage)
        }

        'Flash' {
            $Stage = $Stage.ToLowerInvariant()
            Write-Host ("Building and flashing the {0} firmware through ST-LINK..." -f $Stage)
            & $python -m platformio run -e $Stage -t upload
            if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
        }

        'Monitor' {
            $ports = @(Get-SerialPorts)
            if (-not $Port) {
                $stLinkPorts = @($ports | Where-Object {
                    $_.description -match 'ST[- ]?LINK|STMicroelectronics.+Virtual COM Port' -or
                    $_.hwid -match 'VID:PID=0483:(374B|3752)(\s|$)'
                })

                if ($stLinkPorts.Count -eq 1) {
                    $Port = $stLinkPorts[0].port
                } else {
                    Write-Host 'Could not select a single ST-LINK virtual COM port.'
                    Show-SerialPorts -SerialPorts $ports
                    if ($ports.Count -eq 0) {
                        throw 'Connect the bare Nucleo board with a USB data cable, then check again.'
                    }
                    if (-not $PromptForPort) {
                        throw 'Run Monitor again with -Port followed by the COM number, for example -Port COM7.'
                    }
                    $Port = Read-Host 'Enter the ST-LINK COM port, for example COM7 (Enter to cancel)'
                    if (-not $Port) { exit 0 }
                }
            }

            $Port = $Port.Trim().ToUpperInvariant()
            if ($Port -notmatch '^COM[1-9][0-9]*$' -or $Port -notin $ports.port) {
                Show-SerialPorts -SerialPorts $ports
                throw "Serial port $Port is unavailable. Select a listed COM port."
            }

            Write-Host ("Opening {0} at 115200 baud. Press Ctrl+C to close the monitor." -f $Port)
            & $python -m platformio device monitor --port $Port --baud 115200
            if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
        }
    }
} catch {
    Write-Host $_.Exception.Message -ForegroundColor Red
    exit 1
} finally {
    Pop-Location
    $env:PLATFORMIO_CORE_DIR = $previousCoreDir
}
