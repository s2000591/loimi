# SPDX-License-Identifier: GPL-3.0-or-later
[CmdletBinding()]
param(
    [switch]$Update,
    [switch]$NoLaunch,
    [switch]$Reconfigure,
    [switch]$QuickTest,
    [ValidateRange(1,32)][int]$Jobs = 3
)
$ErrorActionPreference = 'Stop'
function Invoke-LoimiTool {
    param([string]$Program,[string[]]$Arguments)
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Program failed ($LASTEXITCODE)" }
}
Push-Location -LiteralPath $PSScriptRoot
try {
    $timer = [Diagnostics.Stopwatch]::StartNew()
    foreach ($tool in 'cmake','ctest') {
        if (-not (Get-Command $tool -ErrorAction SilentlyContinue)) {
            throw 'CMake 3.24+ and Visual Studio C++ Build Tools with Windows SDK are required. Add CMake to PATH.'
        }
    }
    if ($Update) {
        if (-not (Test-Path .git)) { throw 'Use -Update only in a Git clone.' }
        $branch = Invoke-LoimiTool git @('branch','--show-current')
        if ($branch -ne 'main') { throw 'Update requires main. Omit -Update for a local branch.' }
        $changes = Invoke-LoimiTool git @('status','--porcelain')
        if ($changes) { throw 'Local edits found. Omit -Update to build them without pulling.' }
        Invoke-LoimiTool git @('pull','--ff-only','origin','main')
    }
    $build = if ($QuickTest) { 'build-grid' } else { 'build' }
    $exe = Join-Path $PSScriptRoot "$build/Loimi_artefacts/Release/Loimi.exe"
    if (-not $QuickTest) {
        if (Get-Process -Name Loimi -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $exe }) {
            throw 'Close your local Loimi.exe before compiling.'
        }
        if ((Test-Path vendor/tracktion_engine/.git) -or !(Test-Path vendor/tracktion_engine/modules/juce/CMakeLists.txt)) {
            & "$PSScriptRoot/Dependencies.ps1"
        }
    }
    if ($Reconfigure -or !(Test-Path "$build/CMakeCache.txt") -or !(Test-Path "$build/ALL_BUILD.vcxproj")) {
        $mode = if ($QuickTest) { 'ON' } else { 'OFF' }
        Invoke-LoimiTool cmake @('-S','.','-B',$build,'-A','x64',"-DLOIMI_PATTERNS_ONLY=$mode")
    }
    Invoke-LoimiTool cmake @('--build',$build,'--config','Release','--parallel',"$Jobs")
    Invoke-LoimiTool ctest @('--test-dir',$build,'-C','Release','--output-on-failure','--no-tests=error')
    Write-Host ('Loimi build and tests: {0:n1} s' -f $timer.Elapsed.TotalSeconds)
    if (-not $QuickTest) {
        if (!(Test-Path -LiteralPath $exe)) { throw "Missing $exe" }
        Write-Host $exe
        if (-not $NoLaunch) { Start-Process -FilePath $exe -WorkingDirectory (Split-Path $exe) }
    }
} finally {
    Pop-Location
}
