# Stages the DF3D runtime: the DFHack core, its Lua library, the df3d plugin and the `lua`
# command, plus the dfhooks shim. This is the one definition of what DF3D runs inside Dwarf
# Fortress. The runtime lives outside the game folder; a session points DF at it with
# DFHOOKS_LIBRARY and keeps its configuration apart with DFHACK_CONFIG_PATH.
#
# Everything else DFHack installs is left out on purpose. DFHack's core loads every script at
# startup, and several read and rewrite files under a hardcoded dfhack-config path in the game
# folder, which would touch a player's own DFHack settings.
param(
    [string]$BuildDir,
    [Parameter(Mandatory = $true)][string]$Output,
    [string]$Config = 'Release'
)
$ErrorActionPreference = 'Stop'
$repo = Split-Path $PSScriptRoot -Parent
if (-not $BuildDir) { $BuildDir = Join-Path $repo 'external\dfhack\build\VC2022' }
$BuildDir = [IO.Path]::GetFullPath($BuildDir)
$Output = [IO.Path]::GetFullPath($Output)
if (-not (Test-Path -LiteralPath (Join-Path $BuildDir 'CMakeCache.txt'))) { throw "No DFHack build at $BuildDir" }
$marker = 'df3d-runtime.json'
if (Test-Path -LiteralPath $Output) {
    # This script deletes its output folder. Replace only a folder it produced, and never
    # anything that looks like a game installation, whatever it contains.
    foreach ($game in @('Dwarf Fortress.exe', 'save', 'data')) {
        if (Test-Path -LiteralPath (Join-Path $Output $game)) { throw "Refusing to stage into ${Output}: it holds '$game' and looks like a game folder" }
    }
    if (@(Get-ChildItem -LiteralPath $Output -Force).Count -and -not (Test-Path -LiteralPath (Join-Path $Output $marker))) { throw "Refusing to replace ${Output}: it is not a staged DF3D runtime" }
    Remove-Item -LiteralPath $Output -Recurse -Force
}
New-Item -ItemType Directory -Path $Output | Out-Null
cmake --install $BuildDir --config $Config --prefix $Output | Out-Null
if ($LASTEXITCODE -ne 0) { throw 'DFHack install into the stage failed' }
$hack = Join-Path $Output 'hack'
Get-ChildItem -LiteralPath (Join-Path $hack 'plugins') -File | Where-Object { $_.Name -ne 'df3d.plug.dll' } | Remove-Item -Force
Get-ChildItem -LiteralPath (Join-Path $hack 'plugins') -Directory | Remove-Item -Recurse -Force
Get-ChildItem -LiteralPath (Join-Path $hack 'scripts') | Where-Object { $_.Name -ne 'lua.lua' } | Remove-Item -Recurse -Force
foreach ($name in @('data', 'init', 'raw', 'patches')) {
    $path = Join-Path $hack $name
    if (Test-Path -LiteralPath $path) { Remove-Item -LiteralPath $path -Recurse -Force }
}
# DFHack copies these defaults into a session's configuration folder. DF3D's defaults start
# none of DFHack's tools or key bindings. World load keeps the one library fix DFHack applies
# to every world, as DF3D sessions always have.
$defaults = Join-Path $hack 'data\dfhack-config-defaults\init'
New-Item -ItemType Directory -Path $defaults -Force | Out-Null
Set-Content -LiteralPath (Join-Path $defaults 'default.dfhack.init') -Encoding ascii -Value '# DF3D session: DFHack tools are not started.'
Set-Content -LiteralPath (Join-Path $defaults 'default.onLoad.init') -Encoding ascii -Value "lua require('quickfix').set_entity_race_references()"
foreach ($name in @('default.onMapLoad.init', 'default.onMapUnload.init', 'default.onUnload.init')) {
    Set-Content -LiteralPath (Join-Path $defaults $name) -Encoding ascii -Value '# DF3D session: nothing to run.'
}
# The ini indirection belongs to an in-game installation. Sessions name the library instead.
$ini = Join-Path $Output 'dfhooks_dfhack.ini'
if (Test-Path -LiteralPath $ini) { Remove-Item -LiteralPath $ini -Force }
foreach ($needed in @('dfhooks.dll', 'hack\dfhooks_dfhack.dll', 'hack\dfhack.dll', 'hack\dfhack-run.exe', 'hack\symbols.xml',
        'hack\plugins\df3d.plug.dll', 'hack\scripts\lua.lua', 'hack\lua\dfhack.lua', 'hack\lua\quickfix.lua',
        'hack\data\dfhack-config-defaults\init\default.dfhack.init')) {
    if (-not (Test-Path -LiteralPath (Join-Path $Output $needed))) { throw "Staged runtime is missing $needed" }
}
# The shim must be the fork's build: a stock one ignores DFHOOKS_LIBRARY and loads whatever
# DFHack the game folder holds.
$shim = [Text.Encoding]::Unicode.GetString([IO.File]::ReadAllBytes((Join-Path $Output 'dfhooks.dll')))
if (-not $shim.Contains('DFHOOKS_LIBRARY')) { throw 'Staged dfhooks.dll does not honour DFHOOKS_LIBRARY; build the pinned dfhooks fork' }
Set-Content -LiteralPath (Join-Path $Output $marker) -Encoding ascii -Value '{"layout":1}'
$files = @(Get-ChildItem -LiteralPath $Output -File -Recurse)
Write-Host ("[runtime] staged {0} files, {1:N1} MB at {2}" -f $files.Count, (($files | Measure-Object Length -Sum).Sum / 1MB), $Output)
