# SPDX-License-Identifier: GPL-3.0-or-later
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$te = 'vendor/tracktion_engine'
$commit = 'f222a3b23ccf4d3ffd4abe1c5eea9ae5e75b76d2'
function Invoke-LoimiGit {
    & git @args
    if ($LASTEXITCODE -ne 0) { throw "Git failed: $args" }
}
if (-not (Test-Path $te)) {
    Invoke-LoimiGit init $te
    Invoke-LoimiGit -C $te remote add origin https://github.com/Tracktion/tracktion_engine.git
    Invoke-LoimiGit -C $te fetch --depth 1 origin $commit
    Invoke-LoimiGit -C $te checkout --detach FETCH_HEAD
}
if ((Invoke-LoimiGit -C $te rev-parse HEAD) -ne $commit) { throw "Unexpected Tracktion version" }
Invoke-LoimiGit -C $te -c 'submodule.modules/juce.url=https://github.com/juce-framework/JUCE.git' submodule update --init --depth 1 modules/juce
$juce = Invoke-LoimiGit -C $te rev-parse HEAD:modules/juce
if ((Invoke-LoimiGit -C "$te/modules/juce" rev-parse HEAD) -ne $juce) { throw "Unexpected JUCE version" }
"Tracktion Engine $commit"
"JUCE $juce"
