# Builds both mods and packs the release files into release\:
#   <Mod>-<version>.zip  for DAOAccess (Origins) and DA2Access (Dragon Age II):
#     bin_ship  - extract into the game's bin_ship folder (loader, mod, speech library)
#     override  - the Flash agent for Documents\BioWare\<game>\packages\core\override
#   DragonAgeAccess-Setup.exe  the one installer; it downloads the newest <Mod>-*.zip
#     from the GitHub releases itself, so it only changes with setup.cpp.
# Upload all three to the GitHub release vX (the installer finds the zips by name).
# Usage: .\make_release.ps1 -Version X [-Game dao|da2|all]
param([Parameter(Mandatory = $true)][string]$Version, [string]$Game = 'all')
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
. "$root\tools\games.ps1"

& "$root\build.ps1" -Game $Game

foreach ($g in Select-Games $Game) {
    $info = $Games[$g]
    $mod = $info.Mod
    $stage = "$root\release\stage-$g"
    if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
    $bin = "$stage\bin_ship"
    $data = "$bin\scripts\$mod"
    $files = @(
        @{ From = "$root\vendor\ual-9.7.4\dinput8.dll";     To = "$bin\dinput8.dll" },
        @{ From = "$root\build\$g\$mod.asi";                To = "$bin\scripts\$mod.asi" },
        @{ From = "$root\build\$g\$($mod)Core.dll";         To = "$data\$($mod)Core.dll" },
        @{ From = "$root\build\$g\$($info.Agent)";          To = "$data\$($info.Agent)" },
        @{ From = "$root\build\$g\$($info.Agent)";          To = "$stage\override\$($info.Agent)" },
        @{ From = "$root\lib\prism-x86\prism.dll";          To = "$data\prism.dll" },
        @{ From = "$root\lib\prism\third-party\prism\mpl-2.0.txt"; To = "$data\third-party\prism\mpl-2.0.txt" },
        @{ From = "$root\lib\prism\third-party\prism\NOTICE";      To = "$data\third-party\prism\NOTICE" },
        @{ From = "$root\vendor\ual-9.7.4\LICENSE.txt";     To = "$data\third-party\ultimate-asi-loader\LICENSE.txt" },
        @{ From = "$root\LICENSE";                          To = "$data\LICENSE.txt" },
        @{ From = "$root\README.md";                        To = "$stage\README.md" },
        @{ From = "$root\CHANGELOG.md";                     To = "$stage\CHANGELOG.md" }
    )
    # Loader settings a game needs (games\<game>\loader\global.ini, Dragon Age II only).
    $ini = "$root\games\$g\loader\global.ini"
    if (Test-Path $ini) { $files += @{ From = $ini; To = "$bin\scripts\global.ini" } }
    # Quest guide index (games\<game>\data\quests.txt, Origins only).
    $quests = "$root\games\$g\data\quests.txt"
    if (Test-Path $quests) { $files += @{ From = $quests; To = "$data\quests.txt" } }
    # Live quest steps: every conversation as flags it tests and sets (games\<game>\data\steps.txt,
    # games\dao\tools\stepindex.py; Origins only).
    $steps = "$root\games\$g\data\steps.txt"
    if (Test-Path $steps) { $files += @{ From = $steps; To = "$data\steps.txt" } }
    # Fade guide index (games\<game>\data\fade.txt, Origins only).
    $fade = "$root\games\$g\data\fade.txt"
    if (Test-Path $fade) { $files += @{ From = $fade; To = "$data\fade.txt" } }
    # Location guide (games\<game>\data\locguide.txt, Origins only: Redcliffe).
    $loc = "$root\games\$g\data\locguide.txt"
    if (Test-Path $loc) { $files += @{ From = $loc; To = "$data\locguide.txt" } }
    # Plot index of the game's quest markers (games\<game>\data\plots.txt, Dragon Age II only).
    $pidx = "$root\games\$g\data\plots.txt"
    if (Test-Path $pidx) { $files += @{ From = $pidx; To = "$data\plots.txt" } }
    # Exit watcher (Dragon Age II only, see build.ps1).
    $watch = "$root\build\$g\$($mod)Watch.exe"
    if (Test-Path $watch) { $files += @{ From = $watch; To = "$data\$($mod)Watch.exe" } }
    foreach ($f in $files) {
        New-Item -ItemType Directory -Force (Split-Path $f.To) | Out-Null
        Copy-Item $f.From $f.To -Force
    }
    $zip = "$root\release\$mod-$Version.zip"
    if (Test-Path $zip) { Remove-Item -Force $zip }
    # tar.exe (Windows 10+) writes zip entries with forward slashes; Compress-Archive of
    # PowerShell 5.1 writes backslashes, which some extractors do not take as folders.
    & "$env:SystemRoot\System32\tar.exe" -a -c -f $zip -C $stage bin_ship override README.md CHANGELOG.md
    if ($LASTEXITCODE -ne 0) { throw "packing failed ($LASTEXITCODE)" }
    Write-Host "Release $zip"
    Write-Host "SHA-256 $((Get-FileHash $zip -Algorithm SHA256).Hash)"
}

# The one installer for both games (no mod files inside).
$setup = "$root\release\DragonAgeAccess-Setup.exe"
& "$root\core\installer\build_setup.ps1" -OutExe $setup
Write-Host "Installer $setup"
Write-Host "SHA-256 $((Get-FileHash $setup -Algorithm SHA256).Hash)"
