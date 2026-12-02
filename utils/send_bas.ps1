param(
    [Parameter(Mandatory=$true, Position=0)]
    [string]$Port,

    [Parameter(Mandatory=$true, Position=1)]
    [string]$File,

    [Parameter(Position=2)]
    [double]$CharDelay = 0.03,

    [Parameter(Position=3)]
    [double]$LineDelay = 0.03,

    [switch]$Run
)

if (-not (Test-Path $File)) {
    Write-Error "Error: File '$File' not found."
    exit 1
}

$lines = @(Get-Content -Path $File -Encoding Ascii | Where-Object { $_.Trim() -ne "" })
$total = $lines.Count
$sw = [System.Diagnostics.Stopwatch]::StartNew()

$serial = New-Object System.IO.Ports.SerialPort $Port, 9600, ([System.IO.Ports.Parity]::None), 8, ([System.IO.Ports.StopBits]::One)
$serial.Handshake = [System.IO.Ports.Handshake]::None

try {
    $serial.Open()
} catch {
    Write-Error "Error: Could not open $Port. Check COM port in Device Manager.`nDetails: $_"
    exit 1
}

try {
    Write-Host "Stopping running program and clearing BASIC memory (NEW)..."
    $serial.Write([byte[]]@(0x03), 0, 1)
    Start-Sleep -Milliseconds 250

    $serial.Write([byte[]]@(0x0E), 0, 1)
    Start-Sleep -Milliseconds 450

    $charMs = [int]($CharDelay * 1000)
    $lineMs = [int]($LineDelay * 1000)
    Write-Host "Sending $File ($total lines) at ${charMs}ms/char, ${lineMs}ms/line..."

    $idx = 0
    foreach ($line in $lines) {
        $idx++
        Write-Host "[$idx/$total] $line"
        $bytes = [System.Text.Encoding]::ASCII.GetBytes($line)
        foreach ($b in $bytes) {
            $serial.Write([byte[]]@($b), 0, 1)
            Start-Sleep -Milliseconds $charMs
        }
        $serial.Write([byte[]]@(0x0D), 0, 1)
        Start-Sleep -Milliseconds $lineMs
    }

    if ($Run) {
        Write-Host "Starting program (F2 / RUN)..."
        Start-Sleep -Milliseconds 200
        $serial.Write([byte[]]@(0x12), 0, 1)
    }
} finally {
    $serial.Close()
    $serial.Dispose()
}

$sw.Stop()
$sec = [math]::Round($sw.Elapsed.TotalSeconds, 1)
Write-Host "Done in ${sec}s!"
