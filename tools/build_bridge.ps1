# Builds the DFHack fork (with the df3d plugin) and stages the DF3D runtime from it.
# Follows DFHack's own build/win64 conventions (generate-MSVC-minimal.bat / build-release.bat).
#
# Nothing is installed into Dwarf Fortress. The runtime is staged under build\df3d-runtime
# (tools\stage_runtime.ps1 defines its contents), and sessions point the game at it. The same
# staged layout is what the Windows package carries.
#
# Release config only: Debug is not ABI-compatible with DF (Compile.rst).
param(
    [string]$Runtime,
    [string]$Config = "Release"
)

$ErrorActionPreference = 'Stop'
$repo = Split-Path $PSScriptRoot -Parent
if (-not $Runtime) { $Runtime = Join-Path $repo 'build\df3d-runtime' }
$Runtime = [IO.Path]::GetFullPath($Runtime)
$dfhackSrc = Join-Path $repo "external\dfhack"
$buildDir = Join-Path $dfhackSrc "build\VC2022"

if (-not (Test-Path (Join-Path $dfhackSrc "CMakeLists.txt"))) {
    throw "DFHack tree not found at $dfhackSrc"
}

# df-structures codegen needs perl (Strawberry) on PATH at configure time.
# A perl on PATH without XML::LibXML (MSYS2, Git) must not shadow Strawberry.
$perlOk = $false
if (Get-Command perl -ErrorAction SilentlyContinue) {
    & cmd.exe /c "perl -MXML::LibXML -e 1 >nul 2>&1"
    $perlOk = ($LASTEXITCODE -eq 0)
}
if (-not $perlOk) {
    $strawberry = "C:\Strawberry\perl\bin"
    if (Test-Path "$strawberry\perl.exe") {
        $env:Path = "$strawberry;C:\Strawberry\c\bin;$env:Path"
        Write-Host "[build] added Strawberry Perl to PATH"
    } else {
        throw "perl not found (Strawberry Perl required for df-structures codegen)"
    }
}
perl -MXML::LibXML -e "1" ; if ($LASTEXITCODE -ne 0) { throw "perl XML::LibXML missing" }

Write-Host "[build] configuring (VS 17 2022, x64)"
cmake -S $dfhackSrc -B $buildDir -G "Visual Studio 17 2022" -A x64 `
    -DCMAKE_INSTALL_PREFIX="$Runtime" `
    -DBUILD_DEV_PLUGINS=0 -DBUILD_STONESENSE=0 -DBUILD_DOCS=0 -DBUILD_TESTS=0
if ($LASTEXITCODE -ne 0) { throw "cmake configure failed" }

Write-Host "[build] building ($Config) - this takes a while on first build"
cmake --build $buildDir -t ALL_BUILD --config $Config -- /m
if ($LASTEXITCODE -ne 0) { throw "build failed" }

if (@(Get-Process "Dwarf Fortress" -ErrorAction SilentlyContinue).Count) {
    throw "Refusing to replace the staged runtime while Dwarf Fortress is running. Close it and retry."
}
& (Join-Path $PSScriptRoot 'stage_runtime.ps1') -BuildDir $buildDir -Output $Runtime -Config $Config
Write-Host "[build] done"
