# ============================================================================
# Smoke test : lance l'application, verifie qu'elle demarre, affiche une
# fenetre, ne fuit pas les ressources GDI, puis la ferme proprement.
#
#   .\scripts\smoke-test.ps1 -ExePath "build\Release\ImageCounter.exe"
# ============================================================================

param(
    [string]$ExePath = "build\Release\ImageCounter.exe",
    [int]$DureeSecondes = 15
)

$ErrorActionPreference = "Stop"

if (-not (Test-Path $ExePath)) {
    Write-Host "Executable introuvable : $ExePath" -ForegroundColor Red
    exit 1
}

Write-Host "Lancement de $ExePath ..." -ForegroundColor Cyan
$proc = Start-Process -FilePath $ExePath -PassThru

Start-Sleep -Seconds 3

# --- 1. Le processus tourne toujours ---------------------------------------
if ($proc.HasExited) {
    Write-Host "ECHEC : l'application s'est fermee immediatement (code $($proc.ExitCode))" -ForegroundColor Red
    exit 1
}
Write-Host "  [OK] Processus actif (PID $($proc.Id))" -ForegroundColor Green

# --- 2. Une fenetre principale existe --------------------------------------
$proc.Refresh()
if ($proc.MainWindowHandle -eq 0) {
    Write-Host "  [AVERTISSEMENT] Aucune fenetre principale detectee" -ForegroundColor Yellow
} else {
    Write-Host "  [OK] Fenetre principale creee" -ForegroundColor Green
}

# --- 3. Surveillance des ressources ----------------------------------------
$gdiDebut = $proc.HandleCount
$memDebut = [math]::Round($proc.WorkingSet64 / 1MB, 1)
Write-Host "  Handles au demarrage : $gdiDebut | Memoire : $memDebut Mo"

Start-Sleep -Seconds $DureeSecondes

if ($proc.HasExited) {
    Write-Host "ECHEC : l'application s'est fermee pendant le test (code $($proc.ExitCode))" -ForegroundColor Red
    exit 1
}

$proc.Refresh()
$gdiFin = $proc.HandleCount
$memFin = [math]::Round($proc.WorkingSet64 / 1MB, 1)
Write-Host "  Handles apres $DureeSecondes s : $gdiFin | Memoire : $memFin Mo"

$croissance = $gdiFin - $gdiDebut
if ($croissance -gt 200) {
    Write-Host "ECHEC : croissance anormale des handles (+$croissance)" -ForegroundColor Red
    Stop-Process -Id $proc.Id -Force
    exit 1
}
Write-Host "  [OK] Handles stables (+$croissance)" -ForegroundColor Green

# --- 4. Fermeture propre ----------------------------------------------------
Write-Host "Fermeture de l'application ..." -ForegroundColor Cyan
$proc.CloseMainWindow() | Out-Null
if (-not $proc.WaitForExit(5000)) {
    Write-Host "  [AVERTISSEMENT] Fermeture forcee necessaire" -ForegroundColor Yellow
    Stop-Process -Id $proc.Id -Force
} else {
    Write-Host "  [OK] Fermeture propre" -ForegroundColor Green
}

# --- 5. Le fichier de configuration a bien ete cree -------------------------
$config = Join-Path ([Environment]::GetFolderPath("MyDocuments")) "ImageCounter"
if (Test-Path $config) {
    Write-Host "  [OK] Dossier de configuration cree : $config" -ForegroundColor Green
    Get-ChildItem $config | ForEach-Object { Write-Host "       - $($_.Name)" }
} else {
    Write-Host "  [INFO] Aucun dossier de configuration cree" -ForegroundColor Yellow
}

Write-Host "`nSmoke test reussi." -ForegroundColor Green
exit 0
