# Real single-window handoff and teardown; only a disposable DF copy is writable.
# The copy is given a stand-in "player's own DFHack" (a shim and an init script). Every case
# must leave both exactly as they were: a session stages one file and puts it back.
param([Parameter(Mandatory=$true)][string]$Payload, [Parameter(Mandatory=$true)][string]$Game,
    [ValidateSet('startup-failure','bridge-failure','close','app-crash','df-crash','controller-crash')][string[]]$Cases = @('startup-failure','bridge-failure','close','app-crash','df-crash','controller-crash'))
$ErrorActionPreference = 'Stop'
$repo = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
Import-Module (Join-Path $repo 'tools/smoke/Df3dLane.psm1') -Force
$Payload = (Resolve-Path -LiteralPath $Payload).Path
$Game = (Resolve-Path -LiteralPath $Game).Path
$buildRoot = [IO.Path]::GetFullPath((Join-Path $repo 'build')) + '\'
if (-not $Game.StartsWith($buildRoot, [StringComparison]::OrdinalIgnoreCase)) { throw 'Use a disposable game copy under build.' }
$out = Join-Path $repo ('build/setup-session-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $out | Out-Null
$exe = Join-Path $out 'controller-test.exe'
$compiler = Join-Path $env:WINDIR 'Microsoft.NET/Framework64/v4.0.30319/csc.exe'
& $compiler /nologo /target:winexe /platform:x64 /main:SetupUiTests "/out:$exe" /reference:System.Windows.Forms.dll /reference:System.Drawing.dll /reference:System.Web.Extensions.dll /reference:System.IO.Compression.dll /reference:System.IO.Compression.FileSystem.dll (Join-Path $PSScriptRoot 'Launcher.cs') (Join-Path $PSScriptRoot 'SetupUiTests.cs')
if ($LASTEXITCODE) { throw 'Controller compilation failed' }
$saved = @{}
foreach ($name in @('LOCALAPPDATA','APPDATA','PATH')) { $saved[$name] = [Environment]::GetEnvironmentVariable($name) }
Get-ChildItem Env:DF3D_* | ForEach-Object { $saved[$_.Name] = $_.Value }
$entered = $false
$controller = $null
$shim = Join-Path $Game 'dfhooks.dll'
$playerInit = Join-Path $Game 'dfhack-config\init\dfhack.init'
$initRan = Join-Path $Game 'player-init-ran.txt'
# DFHack also runs init scripts found in the game's root folder.
$rootInit = Join-Path $Game 'dfhack.init'
$rootInitRan = Join-Path $Game 'player-root-init-ran.txt'
function Get-PlayerState {
    # Everything in the game folder a session could plausibly touch, except DF's own logs.
    $root = $Game.TrimEnd('\')
    return (@(Get-ChildItem -LiteralPath $root -File -Recurse | Where-Object {
            $_.FullName -notlike "$root\data\*" -and $_.FullName -notlike "$root\save\*" -and $_.Name -notin @('stderr.log','stdout.log','errorlog.txt','gamelog.txt')
        } | ForEach-Object { $_.FullName.Substring($root.Length + 1) + ' ' + (Get-FileHash -LiteralPath $_.FullName).Hash } | Sort-Object) -join "`n")
}
try {
    Enter-Df3dLane -DfPath $Game -Port 5000 -Runtime (Join-Path $Payload 'bridge')
    $entered = $true
    Get-ChildItem Env:DF3D_* | Remove-Item
    $env:LOCALAPPDATA = Join-Path $out 'Local'
    $env:APPDATA = Join-Path $out 'Roaming'
    $env:PATH = "$env:SystemRoot\System32;$env:SystemRoot"
    $env:DF3D_CACHE_DIR = Join-Path $out 'assets'
    [Reflection.Assembly]::LoadFrom($exe) | Out-Null
    [void][DF3D.Release.Package]::ReadManifest($Payload)
    Set-DfPrefs
    if (-not (Test-Path -LiteralPath $shim)) { Set-Content -LiteralPath $shim -Value 'player shim' -Encoding ascii }
    New-Item -ItemType Directory -Force (Split-Path $playerInit) | Out-Null
    Set-Content -LiteralPath $playerInit -Value "lua io.open('player-init-ran.txt','w'):close()" -Encoding ascii
    Set-Content -LiteralPath $rootInit -Value "lua io.open('player-root-init-ran.txt','w'):close()" -Encoding ascii
    Remove-Item -LiteralPath $initRan, $rootInitRan -ErrorAction SilentlyContinue
    $before = Get-PlayerState
    $runtimeShim = (Get-FileHash -LiteralPath (Join-Path $Payload 'bridge\dfhooks.dll')).Hash
    New-Item -ItemType Directory -Force (Join-Path $env:LOCALAPPDATA 'DF3D') | Out-Null
    @{installation=$Game; acknowledgment='1'} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $env:LOCALAPPDATA 'DF3D/launcher.json') -Encoding ascii
    $script = Join-Path $repo 'presentations/godot/project/tests/setup_session_test.gd'
    foreach ($case in $Cases) {
        Write-Host "[setup-session] $case"
        $env:DF3D_SETUP_CASE = $case
        $report = Join-Path $out ($case + '.json')
        $env:DF3D_SETUP_REPORT = $report
        $children = @{}
        $lock = $null; $listener = $null
        try {
            # A shim the launcher cannot read makes staging, and so startup, fail.
            if ($case -eq 'startup-failure') { $lock = [IO.File]::Open($shim, 'Open', 'Read', 'None') }
            # With the command port taken, DF starts but its bridge can never be reached: startup
            # must time out, end that DF and put the shim back. This case takes two minutes.
            if ($case -eq 'bridge-failure') { $listener = New-Object Net.Sockets.TcpListener([Net.IPAddress]::Loopback, 5000); $listener.Start() }
            $controller = Start-Process -FilePath $exe -ArgumentList ('"' + $Payload + '" "' + $script + '"') -WindowStyle Hidden -PassThru
            $deadline = (Get-Date).AddSeconds($(if ($case -eq 'bridge-failure') { 240 } else { 150 }))
            while (-not (Test-Path -LiteralPath $report) -and -not $controller.HasExited -and (Get-Date) -lt $deadline) {
                Get-CimInstance Win32_Process -Filter "ParentProcessId = $($controller.Id)" | ForEach-Object {
                    if (-not $children.ContainsKey($_.ProcessId)) {
                        $child = Get-Process -Id $_.ProcessId -ErrorAction SilentlyContinue
                        if ($child) { $null = $child.Handle; $children[$_.ProcessId] = $child }
                    }
                }
                Start-Sleep -Milliseconds 100
            }
            if (-not (Test-Path -LiteralPath $report)) { throw "No scene handoff report: $out ($case)" }
            $result = Get-Content -LiteralPath $report -Raw | ConvertFrom-Json
            if ($case -eq 'startup-failure') {
                if (-not $result.startup_failed) { throw 'Startup failure did not return to setup' }
                if (@($children.Values | Where-Object { $_.ProcessName -eq 'Dwarf Fortress' }).Count) { throw 'Dwarf Fortress was started although staging failed' }
            } elseif ($case -eq 'bridge-failure') {
                if (-not $result.startup_failed) { throw 'An unreachable bridge did not return to setup' }
                $native = @($children.Values | Where-Object { $_.ProcessName -eq 'Dwarf Fortress' })
                if ($native.Count -ne 1) { throw 'Expected Dwarf Fortress to have been started before the bridge timed out' }
                if (-not $native[0].WaitForExit(15000)) { throw 'Dwarf Fortress survived a failed startup' }
                if (-not @(Get-ChildItem -LiteralPath (Join-Path $env:LOCALAPPDATA 'DF3D\diagnostics') -Directory -ErrorAction SilentlyContinue).Count) { throw 'A failed startup kept no diagnostics' }
            } else {
                if (-not $result.ok) { throw 'Process/window changed or setup resources survived the transition' }
                $apps = @($children.Values | Where-Object {$_.ProcessName -eq 'DF3D'})
                if ($apps.Count -ne 1 -or $apps[0].Id -ne $result.pid) { throw 'Expected exactly one Godot process throughout setup and play' }
                if ((Get-FileHash -LiteralPath $shim).Hash -ne $runtimeShim) { throw "The runtime's shim was not staged for the session" }
                if ($case -eq 'app-crash') { $apps[0].Kill() }
                if ($case -eq 'df-crash') {
                    $native = @($children.Values | Where-Object {$_.ProcessName -eq 'Dwarf Fortress'})
                    if ($native.Count -ne 1) { throw 'Expected one owned DF process' }
                    $native[0].Kill()
                }
                if ($case -eq 'controller-crash') { $controller.Kill() }
            }
            if (-not $controller.WaitForExit(15000)) { throw "Controller survived $case" }
            foreach ($child in $children.Values) { if (-not $child.WaitForExit(5000)) { throw "Child $($child.Id) survived $case" } }
            if ($lock) { $lock.Dispose(); $lock = $null }
            if ($listener) { $listener.Stop(); $listener = $null }
            # A killed controller cannot clean up. The next launch does, before it stages again.
            if ($case -eq 'controller-crash') {
                if ((Get-FileHash -LiteralPath $shim).Hash -ne $runtimeShim) { throw 'A killed controller should have left its shim in place' }
                [DF3D.Release.Package]::RestoreShim($Game)
            }
            if ((Test-Path -LiteralPath $initRan) -or (Test-Path -LiteralPath $rootInitRan)) { throw "The player's DFHack init script ran in a DF3D session ($case)" }
            if ((Get-PlayerState) -ne $before) { throw "The game folder was not left as it was ($case)" }
        } finally {
            if ($lock) { $lock.Dispose() }
            if ($listener) { $listener.Stop() }
            if ($controller) { if (-not $controller.HasExited) { $controller.Kill(); $null=$controller.WaitForExit(10000) }; $controller.Dispose(); $controller=$null }
            foreach ($child in $children.Values) { $null=$child.WaitForExit(5000); $child.Dispose() }
        }
    }
    Write-Host "SETUP_SESSION_PASS: $out"
} finally {
    try { if ($entered) { Exit-Df3dLane } }
    finally {
        Get-ChildItem Env:DF3D_* | Remove-Item
        foreach ($name in $saved.Keys) { [Environment]::SetEnvironmentVariable($name, $saved[$name]) }
    }
}
