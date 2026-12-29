# SPDX-License-Identifier: GPL-3.0-or-later
$ErrorActionPreference = 'Stop'
function Get-CMakeCandidates {
    Get-Command cmake.exe -CommandType Application -All -ErrorAction SilentlyContinue |
        ForEach-Object { $_.Source }
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path -LiteralPath $vswhere) {
        & $vswhere -products '*' -prerelease -find 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
    }
    foreach ($root in ($env:ProgramW6432, $env:ProgramFiles, ${env:ProgramFiles(x86)}, "$env:LOCALAPPDATA\Programs" | Select-Object -Unique)) {
        if ($root) { "$root\CMake\bin\cmake.exe" }
    }
}

foreach ($candidate in (Get-CMakeCandidates)) {
    $bin = Split-Path -Parent $candidate
    if (!(Test-Path -LiteralPath $candidate -PathType Leaf)) { continue }
    if (!(Test-Path -LiteralPath "$bin\ctest.exe" -PathType Leaf)) { continue }
    $info = & $candidate --version
    if ($LASTEXITCODE -eq 0 -and "$info" -match '^cmake version (\d+\.\d+\.\d+)' -and
        [version]$Matches[1] -ge [version]'3.24.0') {
        return $bin
    }
}
throw 'CMake 3.24+ and CTest missing. Install C++ CMake tools for Windows in Visual Studio Installer or run: winget install -e --id Kitware.CMake'
