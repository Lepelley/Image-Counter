# ============================================================================
# Compile et execute la suite de tests ImageCounter
#
#   .\scripts\run-tests.ps1                    # tout
#   .\scripts\run-tests.ps1 -Filter detection  # un sous-ensemble
#   .\scripts\run-tests.ps1 -SkipGui           # sans les tests graphiques
#   .\scripts\run-tests.ps1 -Static            # checks statiques uniquement
# ============================================================================

param(
    [string]$Filter = "",
    [string]$BuildDir = "build-tests",
    [string]$Config = "Release",
    [string]$OpenCVDir = $env:OpenCV_DIR,
    [switch]$SkipGui,
    [switch]$Static,
    [switch]$Clean
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot

function Section($text) {
    Write-Host ""
    Write-Host "=== $text ===" -ForegroundColor Cyan
}

# --- Checks statiques -------------------------------------------------------
Section "Verifications statiques"
& "$PSScriptRoot\static-checks.ps1" -Root $root
if ($LASTEXITCODE -ne 0) {
    Write-Host "Verifications statiques en echec." -ForegroundColor Red
    exit 1
}

if ($Static) {
    Write-Host "Mode -Static : arret apres les verifications." -ForegroundColor Yellow
    exit 0
}

# --- Recherche de CMake -----------------------------------------------------
# Si cmake n'est pas dans le PATH (terminal PowerShell classique), on le cherche
# dans Visual Studio (via vswhere) puis dans les emplacements habituels.
function Find-CMake {
    $cmd = Get-Command cmake -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }

    $candidats = @()
    $vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path $vswhere) {
        $candidats += & $vswhere -products * -find "Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" 2>$null
    }
    $candidats += Join-Path $env:ProgramFiles "CMake\bin\cmake.exe"
    $candidats += Join-Path ${env:ProgramFiles(x86)} "CMake\bin\cmake.exe"

    return $candidats | Where-Object { $_ -and (Test-Path $_) } | Select-Object -First 1
}

$cmakeExe = Find-CMake
if (-not $cmakeExe) {
    Write-Host "CMake introuvable. Installe CMake (cmake.org) ou ouvre 'Developer PowerShell for VS'." -ForegroundColor Red
    exit 1
}
Write-Host "CMake : $cmakeExe" -ForegroundColor DarkGray

# --- Configuration CMake ----------------------------------------------------
Section "Configuration CMake"
$buildPath = Join-Path $root $BuildDir

if ($Clean -and (Test-Path $buildPath)) {
    Remove-Item -Recurse -Force $buildPath
}

$cmakeArgs = @("-S", $root, "-B", $buildPath, "-DBUILD_TESTS=ON")
if ($OpenCVDir) {
    $cmakeArgs += "-DOpenCV_DIR=$OpenCVDir"
}

& $cmakeExe @cmakeArgs
if ($LASTEXITCODE -ne 0) { exit 1 }

# --- Compilation ------------------------------------------------------------
Section "Compilation"
& $cmakeExe --build $buildPath --config $Config --target ImageCounterTests
if ($LASTEXITCODE -ne 0) { exit 1 }

# --- Execution --------------------------------------------------------------
Section "Execution des tests"

if ($SkipGui) {
    $env:IMAGECOUNTER_SKIP_GUI_TESTS = "1"
    Write-Host "Tests graphiques desactives." -ForegroundColor Yellow
}

$exe = Get-ChildItem -Path $buildPath -Filter "ImageCounterTests.exe" -Recurse |
       Select-Object -First 1

if (-not $exe) {
    Write-Host "Executable de test introuvable." -ForegroundColor Red
    exit 1
}

if ($Filter) {
    & $exe.FullName "--filter=$Filter"
} else {
    & $exe.FullName
}

$code = $LASTEXITCODE

if ($code -eq 0) {
    Write-Host "`nTous les tests sont passes." -ForegroundColor Green
} else {
    Write-Host "`nDes tests ont echoue." -ForegroundColor Red
}

exit $code
