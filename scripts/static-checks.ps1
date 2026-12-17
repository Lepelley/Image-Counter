# ============================================================================
# Verifications statiques du code source ImageCounter
#
# 1. Equilibre des ressources GDI (bug du freeze apres 15 min)
# 2. STM_SETIMAGE : l'ancien bitmap doit etre libere
# 3. Parite des cles de traduction FR / EN
# 4. Presence des cles utilisees via TR("...") dans Localization.cpp
# ============================================================================

param(
    [string]$Root = (Split-Path -Parent $PSScriptRoot)
)

$ErrorActionPreference = "Stop"
$erreurs = 0
$src = Join-Path $Root "src"

function Erreur($msg) {
    Write-Host "  [ERREUR] $msg" -ForegroundColor Red
    $script:erreurs++
}
function Ok($msg) {
    Write-Host "  [OK] $msg" -ForegroundColor Green
}
function Info($msg) {
    Write-Host "  $msg" -ForegroundColor DarkGray
}

# ---------------------------------------------------------------------------
# 1. Equilibre des allocations / liberations GDI
# ---------------------------------------------------------------------------
Write-Host "`n[1/4] Equilibre des ressources GDI"

$paires = @(
    @{ Alloc = "GetDC";                  Free = "ReleaseDC" },
    @{ Alloc = "GetWindowDC";            Free = "ReleaseDC" },
    @{ Alloc = "CreateCompatibleDC";     Free = "DeleteDC" }
)

$fichiers = Get-ChildItem -Path $src -Filter "*.cpp"

foreach ($fichier in $fichiers) {
    $contenu = Get-Content $fichier.FullName -Raw

    # GetDC/GetWindowDC vs ReleaseDC
    $nbGet = ([regex]::Matches($contenu, "\bGet(Window)?DC\s*\(")).Count
    $nbRelease = ([regex]::Matches($contenu, "\bReleaseDC\s*\(")).Count
    if ($nbGet -gt 0 -and $nbRelease -lt $nbGet) {
        Erreur "$($fichier.Name) : $nbGet GetDC/GetWindowDC pour seulement $nbRelease ReleaseDC"
    } elseif ($nbGet -gt 0) {
        Ok "$($fichier.Name) : $nbGet GetDC / $nbRelease ReleaseDC"
    }

    # CreateCompatibleDC vs DeleteDC
    $nbCreateDC = ([regex]::Matches($contenu, "\bCreateCompatibleDC\s*\(")).Count
    $nbDeleteDC = ([regex]::Matches($contenu, "\bDeleteDC\s*\(")).Count
    if ($nbCreateDC -gt 0 -and $nbDeleteDC -lt $nbCreateDC) {
        Erreur "$($fichier.Name) : $nbCreateDC CreateCompatibleDC pour seulement $nbDeleteDC DeleteDC"
    } elseif ($nbCreateDC -gt 0) {
        Ok "$($fichier.Name) : $nbCreateDC CreateCompatibleDC / $nbDeleteDC DeleteDC"
    }

    # Objets GDI (bitmaps, brushes, fonts) vs DeleteObject
    # Avertissement seulement : certains objets (polices, brosses de theme) sont
    # crees une seule fois et volontairement conserves pour la duree de vie du
    # programme. Seule la creation dans une boucle serait une vraie fuite.
    $nbObjets = ([regex]::Matches($contenu,
        "\b(CreateCompatibleBitmap|CreateDIBSection|CreateSolidBrush|CreateFontW?|CreatePen)\s*\(")).Count
    $nbDelete = ([regex]::Matches($contenu, "\bDeleteObject\s*\(")).Count
    if ($nbObjets -gt 0 -and $nbDelete -lt $nbObjets) {
        Write-Host "  [INFO] $($fichier.Name) : $nbObjets objets GDI crees / $nbDelete DeleteObject (verifier qu'il s'agit d'objets a duree de vie longue)" -ForegroundColor Yellow
    } elseif ($nbObjets -gt 0) {
        Ok "$($fichier.Name) : $nbObjets objets GDI / $nbDelete DeleteObject"
    }

    # Vraie fuite : creation d'un bitmap dans une fonction de rafraichissement
    # sans liberation dans la meme fonction.
    foreach ($fn in @("updateCapturePreview", "updatePreviewForTab", "hwndToMat")) {
        $bloc = [regex]::Match($contenu, "$fn\s*\([^)]*\)\s*\{(?:[^{}]|\{(?:[^{}]|\{[^{}]*\})*\})*\}")
        if ($bloc.Success) {
            $corps = $bloc.Value
            $cree = ([regex]::Matches($corps, "\b(CreateCompatibleBitmap|CreateDIBSection|CreateCompatibleDC)\s*\(")).Count
            $libere = ([regex]::Matches($corps, "\b(DeleteObject|DeleteDC)\s*\(")).Count
            if ($cree -gt 0 -and $libere -eq 0) {
                Erreur "$($fichier.Name) : $fn() cree $cree objet(s) GDI sans aucune liberation (fonction appelee en boucle)"
            }
        }
    }
}

# ---------------------------------------------------------------------------
# 2. STM_SETIMAGE doit liberer l'ancien bitmap
# ---------------------------------------------------------------------------
Write-Host "`n[2/4] Liberation des anciens bitmaps (STM_SETIMAGE)"

$stmTotal = 0
$stmFuites = 0
foreach ($fichier in $fichiers) {
    $lignes = Get-Content $fichier.FullName
    for ($i = 0; $i -lt $lignes.Count; $i++) {
        if ($lignes[$i] -match "STM_SETIMAGE") {
            $stmTotal++
            # On cherche un DeleteObject dans les 6 lignes suivantes
            $fin = [Math]::Min($i + 6, $lignes.Count - 1)
            $bloc = $lignes[$i..$fin] -join "`n"
            if (-not ($bloc -match "DeleteObject")) {
                $stmFuites++
                Erreur "$($fichier.Name):$($i+1) : STM_SETIMAGE sans DeleteObject de l'ancien bitmap (fuite GDI)"
            }
        }
    }
}
if ($stmFuites -eq 0) { Ok "$stmTotal STM_SETIMAGE, tous liberent l'ancien bitmap" }

# ---------------------------------------------------------------------------
# 3. Parite des traductions FR / EN
# ---------------------------------------------------------------------------
Write-Host "`n[3/4] Parite des traductions FR / EN"

$locPath = Join-Path $src "Localization.cpp"
$loc = Get-Content $locPath -Raw

$clesFR = [regex]::Matches($loc, 'm_french\[L"([^"]+)"\]') |
          ForEach-Object { $_.Groups[1].Value } | Sort-Object -Unique
$clesEN = [regex]::Matches($loc, 'm_english\[L"([^"]+)"\]') |
          ForEach-Object { $_.Groups[1].Value } | Sort-Object -Unique

Info "$($clesFR.Count) cles FR, $($clesEN.Count) cles EN"

$manquantesEN = $clesFR | Where-Object { $clesEN -notcontains $_ }
$manquantesFR = $clesEN | Where-Object { $clesFR -notcontains $_ }

foreach ($cle in $manquantesEN) { Erreur "cle '$cle' presente en FR mais absente en EN" }
foreach ($cle in $manquantesFR) { Erreur "cle '$cle' presente en EN mais absente en FR" }

if (-not $manquantesEN -and -not $manquantesFR) {
    Ok "Les $($clesFR.Count) cles existent dans les deux langues"
}

# Doublons
$doublonsFR = [regex]::Matches($loc, 'm_french\[L"([^"]+)"\]') |
              ForEach-Object { $_.Groups[1].Value } |
              Group-Object | Where-Object { $_.Count -gt 1 }
foreach ($d in $doublonsFR) { Erreur "cle FR dupliquee : '$($d.Name)'" }

# ---------------------------------------------------------------------------
# 4. Toutes les cles utilisees via TR("...") existent
# ---------------------------------------------------------------------------
Write-Host "`n[4/4] Cles utilisees via TR(...)"

$clesUtilisees = @()
foreach ($fichier in (Get-ChildItem -Path $src -Include "*.cpp","*.h" -Recurse)) {
    $contenu = Get-Content $fichier.FullName -Raw
    $clesUtilisees += [regex]::Matches($contenu, 'TR\("([^"]+)"\)') |
                      ForEach-Object { $_.Groups[1].Value }
}
$clesUtilisees = $clesUtilisees | Sort-Object -Unique
Info "$($clesUtilisees.Count) cles referencees dans le code"

$inconnues = $clesUtilisees | Where-Object { $clesFR -notcontains $_ }
foreach ($cle in $inconnues) { Erreur "TR(`"$cle`") : cle absente de Localization.cpp" }
if (-not $inconnues) { Ok "Toutes les cles utilisees sont definies" }

# Cles definies mais jamais utilisees (avertissement seulement)
$inutilisees = $clesFR | Where-Object { $clesUtilisees -notcontains $_ }
if ($inutilisees) {
    Write-Host "  [INFO] $($inutilisees.Count) cle(s) definie(s) mais non utilisee(s) via TR() : $($inutilisees -join ', ')" -ForegroundColor Yellow
}

# ---------------------------------------------------------------------------
Write-Host ""
if ($erreurs -eq 0) {
    Write-Host "Verifications statiques : OK" -ForegroundColor Green
    exit 0
} else {
    Write-Host "Verifications statiques : $erreurs erreur(s)" -ForegroundColor Red
    exit 1
}
