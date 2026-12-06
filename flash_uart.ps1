param (
    [Parameter(Mandatory = $true)]
    [ValidateSet("EPS", "ABS", "Airbag")]
    [string]$Node,

    [string]$Port = "",

    [int]$Baud = 38400
)

$ErrorActionPreference = "Stop"

$CLI_PATH = "C:\Program Files\STMicroelectronics\STM32Cube\STM32CubeProgrammer\bin\STM32_Programmer_CLI.exe"
if (-not (Test-Path $CLI_PATH)) {
    $cltCli = Get-ChildItem -Path "C:\ST" -Recurse -Filter "STM32_Programmer_CLI.exe" -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty FullName
    if ($cltCli) {
        $CLI_PATH = $cltCli
    } else {
        Write-Host "Khong tim thay STM32_Programmer_CLI.exe. Vui long cai STM32CubeProgrammer hoac STM32CubeCLT." -ForegroundColor Red
        exit 1
    }
}

$BASE_DIR = $PSScriptRoot -replace '\\', '/'

function Find-ObjCopy {
    $cmd = Get-Command "arm-none-eabi-objcopy" -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    $gnuObj = "C:\Program Files (x86)\GNU Arm Embedded Toolchain\10 2021.10\bin\arm-none-eabi-objcopy.exe"
    if (Test-Path $gnuObj) { return $gnuObj }
    $cltObj = Get-ChildItem -Path "C:\ST" -Recurse -Filter "arm-none-eabi-objcopy.exe" -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty FullName
    return $cltObj
}

function Find-Binary {
    param([string]$BasePath, [string]$Name)
    $elfCandidates = @(
        "$BasePath/build/$Name.elf",
        "$BasePath/build/Debug/$Name.elf",
        "$BasePath/build/Release/$Name.elf"
    )
    foreach ($e in $elfCandidates) {
        if (Test-Path $e) {
            $outBin = $e -replace '\.elf$', '.bin'
            $needConvert = (-not (Test-Path $outBin)) -or ((Get-Item $e).LastWriteTime -gt (Get-Item $outBin).LastWriteTime)
            if ($needConvert) {
                $objCopy = Find-ObjCopy
                if (-not $objCopy) {
                    Write-Host "Tim thay $e nhung khong co arm-none-eabi-objcopy de convert sang .bin." -ForegroundColor Red
                    return ""
                }
                Write-Host "Converting $e -> $outBin ..." -ForegroundColor Cyan
                & $objCopy -O binary $e $outBin
            }
            if (Test-Path $outBin) { return $outBin }
        }
    }

    $candidates = @(
        "$BasePath/build/$Name.bin",
        "$BasePath/build/Debug/$Name.bin",
        "$BasePath/build/Release/$Name.bin"
    )
    foreach ($c in $candidates) {
        if (Test-Path $c) { return $c }
    }
    return ""
}

$availablePorts = @([System.IO.Ports.SerialPort]::GetPortNames() | Sort-Object)
if ([string]::IsNullOrWhiteSpace($Port)) {
    if ($availablePorts.Count -eq 0) {
        Write-Host "Khong tim thay cong COM nao! Hay cam USB-UART TTL va kiem tra Device Manager." -ForegroundColor Red
        exit 1
    } elseif ($availablePorts.Count -eq 1) {
        $Port = $availablePorts[0]
        Write-Host "Tu dong chon cong COM duy nhat: $Port" -ForegroundColor Cyan
    } else {
        Write-Host "Cac cong COM tim thay:" -ForegroundColor Cyan
        for ($i = 0; $i -lt $availablePorts.Count; $i++) {
            Write-Host "  [$i] $($availablePorts[$i])"
        }
        $choice = Read-Host "Nhap so thu tu cong COM (mac dinh 0)"
        if ([string]::IsNullOrWhiteSpace($choice)) { $choice = "0" }
        $Port = $availablePorts[[int]$choice]
    }
}

$AppBin = Find-Binary "$BASE_DIR/$Node" $Node
if (-not $AppBin) {
    Write-Host "Khong tim thay $Node.bin/elf! Hay build $Node truoc." -ForegroundColor Red
    exit 1
}

$argsList = @("-c", "port=$Port", "br=$Baud", "p=even", "-w", $AppBin, "0x08000000", "-v", "-s")

Write-Host ""
Write-Host "=== HUONG DAN DAU DAY & BOOT0 (USB-UART TTL) ===" -ForegroundColor Yellow
Write-Host "  USB-UART TX  --->  STM32 PA10 (USART1_RX)"
Write-Host "  USB-UART RX  --->  STM32 PA9  (USART1_TX)"
Write-Host "  USB-UART GND --->  STM32 GND"
Write-Host "  1) Keo jumper BOOT0 = 1, BOOT1 = 0"
Write-Host "  2) Bam nut RESET tren Bluepill"
Write-Host "================================================" -ForegroundColor Yellow
Read-Host "Nhan Enter khi da san sang nap $Node qua $Port"

& $CLI_PATH @argsList
if ($LASTEXITCODE -eq 0) {
    Write-Host "`nNAP $Node THANH CONG QUA $Port (0x08000000)!" -ForegroundColor Green
    Write-Host "Nho keo jumper BOOT0 ve 0 va bam RESET de chay chuong trinh." -ForegroundColor Cyan
} else {
    Write-Host "`nNAP CODE THAT BAI (ExitCode=$LASTEXITCODE)." -ForegroundColor Red
    Write-Host "Kiem tra lai: dao day TX/RX, BOOT0=1, da bam RESET truoc khi nap, va dung cong $Port." -ForegroundColor Yellow
    exit $LASTEXITCODE
}
