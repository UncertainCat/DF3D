# Protected owned lane: load a disposable copy of a fortress on the staged DF3D runtime and send
# the first read of each management domain through the viewer's own action service.
#
# The staged runtime carries DFHack's core, the df3d plugin and nothing else. A bridge helper
# that depends on something DFHack's scripts or other plugins used to load for it therefore
# fails here: as a refused or unanswered read, or as a Lua error in DF's log. Never saves.
param([string]$DfPath, [string]$GodotExe, [string]$SourceSave = 'region5', [int]$Port = 5010)
$ErrorActionPreference = 'Stop'
$repo = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
Import-Module (Join-Path $repo 'tools\SteamPaths.psm1') -Force
Import-Module (Join-Path $PSScriptRoot 'Df3dLane.psm1') -Force
$DfPath = Resolve-Df3dDfPath -DfPath $DfPath
$GodotExe = Resolve-Df3dGodotExe -GodotExe $GodotExe
$project = Join-Path $repo 'presentations\godot\project'
$client = Join-Path $repo 'build\tools\session_client.exe'
$out = Join-Path $repo ('build\management-read-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $out | Out-Null
function Get-TreeHash([string]$Root) {
    $r = [IO.Path]::GetFullPath($Root).TrimEnd('\')
    return (@(Get-ChildItem -LiteralPath $r -File -Recurse | ForEach-Object { $_.FullName.Substring($r.Length + 1) + ' ' + (Get-FileHash -LiteralPath $_.FullName).Hash } | Sort-Object) -join "`n")
}
$source = Join-Path $DfPath "save\$SourceSave"
if (-not (Test-Path -LiteralPath $source)) { Write-Output "QA_INCOMPLETE: source save $SourceSave absent"; exit 77 }
if (-not (Test-Path -LiteralPath $client)) { Write-Output 'QA_INCOMPLETE: build\tools\session_client.exe absent'; exit 77 }
$clone = Join-Path $DfPath ('save\df3d-management-read-' + [guid]::NewGuid().ToString('N'))
$entered = $false; $summary = 'failed startup'; $viewer = $null
try {
    Enter-Df3dLane -DfPath $DfPath -Port $Port
    $entered = $true
    @{ bridge = (Get-FileHash -LiteralPath (Get-Df3dBridgePlugin)).Hash; extension = (Get-FileHash -LiteralPath (Join-Path $project 'bin\df3d_godot.dll')).Hash } | ConvertTo-Json | Set-Content -LiteralPath "$out\binaries.json"
    $sourceHash = Get-TreeHash $source
    Copy-Item -LiteralPath $source -Destination $clone -Recurse
    Set-DfPrefs
    Install-DfMenuStartup -DfPath $DfPath
    $df = Start-Df3d -DfPath $DfPath
    $deadline = (Get-Date).AddSeconds(120); $ready = $false
    while ((Get-Date) -lt $deadline) {
        $df.Refresh(); if ($df.HasExited) { throw 'DF exited before its bridge was ready' }
        $status = Invoke-DfhackRaw @('df3d', 'status') -TimeoutSec 10
        if ($status.ExitCode -eq 0 -and ($status.Output -join "`n") -match 'mirroring enabled:\s+yes') { $ready = $true; break }
        Start-Sleep -Milliseconds 500
    }
    if (-not $ready) { throw 'DF bridge did not become ready within 120 seconds' }
    $load = Start-ContainedProcess -Exe $client -WorkingDir $repo -Arguments ('load "' + $clone.Replace('\', '/') + '"')
    if (-not $load.WaitForExit(330000) -or $load.ExitCode -ne 0) { throw 'Disposable fortress load failed' }
    Get-ChildItem Env:DF3D_* | Remove-Item
    $env:DF3D_DF_PATH = $DfPath
    $env:DF3D_AUDIO_SILENT = '1'
    $env:DF3D_PROFILE = 'off'
    $env:DF3D_MANAGEMENT_READ_OUT = Join-Path $out 'result.json'
    $viewer = Start-ContainedProcess -Exe $GodotExe -WorkingDir $project -Arguments "--headless --path `"$project`" --script res://tests/management_read_live.gd --log-file `"$out\godot.log`""
    if (-not $viewer.WaitForExit(600000)) { throw 'Management read client timed out' }
    if (-not (Test-Path -LiteralPath $env:DF3D_MANAGEMENT_READ_OUT)) { throw "Management read client wrote no result (exit $($viewer.ExitCode))" }
    $result = Get-Content -LiteralPath $env:DF3D_MANAGEMENT_READ_OUT -Raw | ConvertFrom-Json
    # A helper that failed inside DF may still have produced a reply; DFHack logs the Lua error.
    $log = Join-Path $DfPath 'stderr.log'
    Copy-Item -LiteralPath $log -Destination "$out\df-stderr.log"
    $luaErrors = @(Select-String -LiteralPath $log -Pattern 'stack traceback:|attempt to (call|index|perform|compare|concatenate)|^df3d: .*(contract failure|invalid)' | ForEach-Object { $_.Line })
    if ($luaErrors.Count) { throw "DF logged errors during management reads: $($luaErrors[0])" }
    if ($result.status -ne 'passed') { throw "Management reads failed: $($result.reasons -join '; ')" }
    $summary = "passed $(@($result.reads).Count) reads"
} catch { $summary = 'failed ' + $_.Exception.Message }
finally {
    try { if ($viewer -and -not $viewer.HasExited) { Stop-Process -Id $viewer.Id -Force -Confirm:$false -ErrorAction SilentlyContinue } } catch {}
    try { if ($entered) { Exit-Df3dLane } } catch { $summary = 'failed teardown: ' + $_.Exception.Message }
    Get-ChildItem Env:DF3D_* | Remove-Item
    # Only the clone this run created is removed, and the source must be exactly as it was.
    if (Test-Path -LiteralPath $clone) { Remove-Item -LiteralPath $clone -Recurse -Force }
    if ($entered -and (Get-TreeHash $source) -ne $sourceHash) { $summary = 'failed save integrity: the source save changed' }
    if (Test-Path "$out\godot.log") { Get-Content "$out\godot.log" | Write-Output }
    Write-Output "$summary -- $out"
}
if ($summary.StartsWith('passed')) { Write-Output 'MANAGEMENT_READ_PASS'; exit 0 }
exit 1
