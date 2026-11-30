# Builds the mod and copies it into the game on this PC, with dev.txt (development
# mode: dev server, hot reload). While the game runs it copies only the data files and
# then the core (<Mod>Core.dll): the loader in the game sees the new core and swaps it
# in (hot reload, core\src\modlife.h); the loader, dinput8.dll, prism and the Flash
# agent wait for the next deploy with the game closed.
# Game folder changes are listed in games\<game>\NOTEBOOK.md. Testers use the
# installer instead (make_release.ps1).
# Usage: .\deploy.ps1 -Game dao|da2|all
param([string]$Game = 'all')
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
. "$root\tools\games.ps1"

# The games' bin_ship folders on the player's PC.
$GamePaths = @{
    dao = 'F:\SteamLibrary\steamapps\common\Dragon Age Ultimate Edition\bin_ship'
    da2 = 'F:\SteamLibrary\steamapps\common\Dragon Age II\bin_ship'
}

$selected = Select-Games $Game
$live = @{}
foreach ($g in $selected) {
    $running = Get-Process -ErrorAction SilentlyContinue | Where-Object { $_.Name -in $Games[$g].Processes }
    $live[$g] = [bool]$running
}

& "$root\build.ps1" -Game $Game

foreach ($g in $selected) {
    $info = $Games[$g]
    $game = $GamePaths[$g]
    $mod = $info.Mod
    # The game's official override folder (resources placed here add to the game's).
    $override = Join-Path ([Environment]::GetFolderPath('MyDocuments')) "$($info.Docs)\packages\core\override"
    $files = @(
        @{ From = "$root\vendor\ual-9.7.4\dinput8.dll"; To = "$game\dinput8.dll" },
        @{ From = "$root\build\$g\$mod.asi";            To = "$game\scripts\$mod.asi" },
        @{ From = "$root\build\$g\$($info.Agent)";      To = "$game\scripts\$mod\$($info.Agent)" },
        @{ From = "$root\build\$g\$($info.Agent)";      To = "$override\$($info.Agent)" },
        @{ From = "$root\lib\prism-x86\prism.dll";      To = "$game\scripts\$mod\prism.dll" },
        @{ From = "$root\lib\prism\third-party\prism\mpl-2.0.txt"; To = "$game\scripts\$mod\third-party\prism\mpl-2.0.txt" },
        @{ From = "$root\lib\prism\third-party\prism\NOTICE";      To = "$game\scripts\$mod\third-party\prism\NOTICE" }
    )
    # Loader settings a game needs (games\<game>\loader\global.ini, Dragon Age II only).
    $ini = "$root\games\$g\loader\global.ini"
    if (Test-Path $ini) { $files += @{ From = $ini; To = "$game\scripts\global.ini" } }
    # Quest guide index built from the game files (games\<game>\data\quests.txt, Origins only).
    $quests = "$root\games\$g\data\quests.txt"
    if (Test-Path $quests) { $files += @{ From = $quests; To = "$game\scripts\$mod\quests.txt" } }
    # Live quest steps: every conversation as flags it tests and sets (games\<game>\data\steps.txt,
    # games\dao\tools\stepindex.py; Origins only).
    $steps = "$root\games\$g\data\steps.txt"
    if (Test-Path $steps) { $files += @{ From = $steps; To = "$game\scripts\$mod\steps.txt" } }
    # Fade guide index (games\<game>\data\fade.txt, Origins only).
    $fade = "$root\games\$g\data\fade.txt"
    if (Test-Path $fade) { $files += @{ From = $fade; To = "$game\scripts\$mod\fade.txt" } }
    # Location guide, a hand-made walkthrough by plot flags (games\<game>\data\locguide.txt,
    # Origins only: Redcliffe).
    $loc = "$root\games\$g\data\locguide.txt"
    if (Test-Path $loc) { $files += @{ From = $loc; To = "$game\scripts\$mod\locguide.txt" } }
    # Plot index: titles and places of the game's quest markers (games\<game>\data\plots.txt,
    # games\da2	ools\plotindex.py; Dragon Age II only).
    $pidx = "$root\games\$g\data\plots.txt"
    if (Test-Path $pidx) { $files += @{ From = $pidx; To = "$game\scripts\$mod\plots.txt" } }
    # Exit watcher (Dragon Age II only, see build.ps1).
    $watch = "$root\build\$g\$($mod)Watch.exe"
    if (Test-Path $watch) { $files += @{ From = $watch; To = "$game\scripts\$mod\$($mod)Watch.exe" } }
    # The core last: in a running game its arrival starts the reload.
    $core = @{ From = "$root\build\$g\$($mod)Core.dll"; To = "$game\scripts\$mod\$($mod)Core.dll" }
    if ($live[$g]) {
        $loaderTo = "$game\scripts\$mod.asi"
        # Builds are not byte-identical: compare the loader's version line (loader.cpp).
        $ver = { param($f) if (Test-Path $f) { ([regex]'DragonAgeAccessLoader v\d+').Match([IO.File]::ReadAllText($f, [Text.Encoding]::ASCII)).Value } }
        if ((& $ver "$root\build\$g\$mod.asi") -ne (& $ver $loaderTo)) {
            Write-Host "WARNING: the loader changed or is missing; restart the game after deploying with it closed."
        }
        $files = @($files | Where-Object { $_.To -like '*.txt' })
        Write-Host "The game is running: hot reload (data files, then the core)."
    }
    $files += $core
    New-Item -ItemType Directory -Force "$game\scripts\$mod" | Out-Null
    Set-Content -Path "$game\scripts\$mod\dev.txt" -Value 'Development mode (deploy.ps1): dev server on 127.0.0.1, hot reload of the core.' -Encoding utf8
    foreach ($f in $files) {
        New-Item -ItemType Directory -Force (Split-Path $f.To) | Out-Null
        if ((Test-Path $f.To) -and ($f.To -like '*\dinput8.dll')) {
            $same = (Get-FileHash $f.From).Hash -eq (Get-FileHash $f.To).Hash
            if (-not $same) { throw "$($f.To) exists and is not our loader. Not overwriting." }
        }
        Copy-Item $f.From $f.To -Force
        Write-Host "Copied $($f.From) -> $($f.To)"
    }
}
