param (
    [Parameter(Mandatory=$true)]
    [ValidateSet("EPS", "ABS", "Airbag", "Bootloader")]
    [string]$Node
)

$CLI_PATH = "C:\Program Files\STMicroelectronics\STM32Cube\STM32CubeProgrammer\bin\STM32_Programmer_CLI.exe"
if (-not (Test-Path $CLI_PATH)) {
    Write-Host "Khong tim thay STM32CubeProgrammer tai $CLI_PATH. Vui long cai dat STM32CubeProgrammer." -ForegroundColor Red
    exit 1
}

$BASE_DIR = $PSScriptRoot -replace '\\', '/'

function Find-Binary {
    param([string]$BasePath, [string]$Name)
    $Candidates = @(
        "$BasePath/build/$Name.bin",
        "$BasePath/build/Debug/$Name.bin",
        "$BasePath/build/Release/$Name.bin"
    )
    foreach ($c in $Candidates) { if (Test-Path $c) { return $c } }
    
    $ElfCandidates = @("$BasePath/build/$Name.elf", "$BasePath/build/Debug/$Name.elf", "$BasePath/build/Release/$Name.elf")
    foreach ($e in $ElfCandidates) {
        if (Test-Path $e) {
            $OutBin = $e -replace '\.elf$', '.bin'
            Write-Host "Phat hien file .elf, dang tao file .bin..." -ForegroundColor Cyan
            Invoke-Expression "arm-none-eabi-objcopy -O binary `"$e`" `"$OutBin`""
            if (Test-Path $OutBin) { return $OutBin }
        }
    }
    return ""
}

# 1. Tim cac file nhi phan
$BootloaderBin = Find-Binary "$BASE_DIR/common/bootloader" "bootloader"
if ($Node -eq "Bootloader") {
    $AppBin = ""
    if (-not $BootloaderBin) {
        Write-Host "Khong tim thay file bootloader.bin/elf! Vui long Build Bootloader truoc." -ForegroundColor Red
        exit 1
    }
} else {
    $AppBin = Find-Binary "$BASE_DIR/$Node" $Node
    if (-not $AppBin) {
        Write-Host "Khong tim thay file $Node.bin/elf! Vui long Build App truoc." -ForegroundColor Red
        exit 1
    }
}

# 2. Xay dung lenh Download
$DownloadCmd = ""
if ($BootloaderBin) { $DownloadCmd += "-w `"$BootloaderBin`" 0x08000000 " }
if ($AppBin) { $DownloadCmd += "-w `"$AppBin`" 0x08004000 " }
$DownloadCmd += "-v -rst"

function Try-Flash {
    param([string]$Port)
    Write-Host "Dang thu ket noi qua: $Port..." -ForegroundColor Yellow
    $FullCmd = "`"$CLI_PATH`" -c port=$Port $DownloadCmd"
    
    # Hide output to keep console clean, only show if we want
    $process = Start-Process -FilePath $CLI_PATH -ArgumentList "-c port=$Port $DownloadCmd" -NoNewWindow -Wait -PassThru
    return $process.ExitCode
}

# 3. Thu ST-Link truoc
Write-Host "Dang tu dong nhan dien mach nap..." -ForegroundColor Cyan
$exitCode = Try-Flash "SWD"
if ($exitCode -eq 0) {
    Write-Host "`nNap code THANH CONG qua ST-Link!" -ForegroundColor Green
    exit 0
}

# 4. Neu ST-Link that bai hoac khong co, thu UART qua tat ca cac cong COM
Write-Host "`nST-Link khong hoat dong hoac chua cam. Tu dong chuyen sang quet cac cong COM (UART/ESP32)..." -ForegroundColor Cyan
$Ports = [System.IO.Ports.SerialPort]::GetPortNames()

if ($Ports.Count -eq 0) {
    Write-Host "Khong tim thay bat ky cong COM (UART) nao tren may!" -ForegroundColor Red
    exit 1
}

foreach ($Port in $Ports) {
    $exitCode = Try-Flash $Port
    if ($exitCode -eq 0) {
        Write-Host "`nNap code THANH CONG qua $Port (UART)!" -ForegroundColor Green
        exit 0
    }
}

Write-Host "`nNap code THAT BAI. Khong the nap qua ST-Link, cung nhu khong co mach UART/ESP32 nao phan hoi." -ForegroundColor Red
Write-Host "Luu y neu dung ESP32/UART: Nho cam day TX/RX cheo nhau va keo Jumper BOOT0 cua STM32 len 1, bam RESET truoc khi chay script." -ForegroundColor Yellow
exit 1
