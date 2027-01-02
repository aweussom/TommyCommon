# SPDX-License-Identifier: GPL-3.0-or-later
# make.ps1 - builds the installer of one plug-in, or of all of them and the one that chooses among them.
#   pwsh -File common\installer\make.ps1 piano\TommyPiano 0.1.0
#   pwsh -File common\installer\make.ps1 all 0.1.0
# The plug-in is built first (common\build.ps1 -Test). Setup.exe files go to common\build\installers. Needs Inno Setup 6
# (winget install JRSoftware.InnoSetup). Publishing them is release.ps1's.
param([Parameter(Mandatory)][string] $Folder, [Parameter(Mandatory)][string] $Version)
$ErrorActionPreference = 'Stop'
$root = Resolve-Path "$PSScriptRoot\..\.."
$iscc = @("$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe", "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe", "$env:ProgramFiles\Inno Setup 6\ISCC.exe") |
    Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $iscc) { throw 'Inno Setup 6 is not installed (winget install JRSoftware.InnoSetup)' }
$out = "$root\common\build\installers"
New-Item -ItemType Directory -Force $out | Out-Null

# The public plug-ins. The GUID is each installer's identity in Windows: never changed, or an update installs beside the old one.
$plugins = [ordered]@{
    'piano\TommyPiano'    = @{ Id = '625FD4F2-9C35-44A2-B525-634BA135ABEA'; What = 'Acoustic pianos: a Yamaha grand, two uprights and a CP80, sampled.' }
    'organ\TommyOrgan'    = @{ Id = 'EA63287F-4A91-4736-9F73-0BB32A56CF26'; What = 'Tonewheel, combo and theatre organs with a rotary speaker.' }
    'elpiano\TommyEPiano' = @{ Id = '9CDCF8A7-32F9-4FE2-9958-2B1364EC9ACC'; What = 'Electric pianos: Rhodes, Wurlitzer, Pianet, Clavinet and FM.' }
    'effects\TommyLeslie' = @{ Id = 'BE26F406-803F-4F16-AAA6-0D8D3BE43189'; What = 'A rotary speaker as an effect.' }
    'effects\TommyFX'     = @{ Id = '9B2A60AF-E396-49D1-A29C-2D446A3BF09E'; What = 'Equalizer, compressor, modulation, delay and reverb for one track.' }
    'effects\TommyMaster' = @{ Id = 'BC168DD6-0EAC-4B13-B939-C5D20F814851'; What = 'The master section for the whole mix: auto level, glue, tape, air and a true-peak limiter.' }
    'sampler\TommyRompler' = @{ Id = '8FB7C675-6904-4E73-B9A6-03746DC98F24'; What = 'Plays sample sets by bank and program: a GM/XG channel for the arranger styles JJazzLab sends, with a General MIDI set inside.' }
}

function Build-One([string] $f) {
    $f = $f.Replace("/", "\")
    $p = $plugins[$f]
    if (-not $p) { throw "$f is not one of: $($plugins.Keys -join ', ')" }
    $name = Split-Path $f -Leaf
    $product = 'W' + ($name -replace '^Tommy', '').ToLowerInvariant()
    & pwsh -NoProfile -File "$root\common\build.ps1" $f -Test
    if ($LASTEXITCODE) { throw "$name did not build" }
    $bundle = "$root\$f\build\${name}_artefacts\Release\VST3\$product.vst3"
    & $iscc /Q "/DName=$name" "/DProduct=$product" "/DVersion=$Version" "/DId=$($p.Id)" "/DBundle=$bundle" "/DRepo=$root\$f" "/DOutput=$out" "/DWhat=$($p.What)" "$PSScriptRoot\Plugin.iss"
    if ($LASTEXITCODE) { throw "the installer of $name failed" }
    $size = (Get-Item "$out\$product-Setup.exe").Length / 1MB
    Write-Host ("{0}-Setup.exe: {1:N0} MB" -f $product, $size)
    if ($size -ge 2000) { Write-Warning "$product-Setup.exe is over GitHub's 2 GB for one file" }
}

if ($Folder -eq 'all') {
    foreach ($f in $plugins.Keys) { Build-One $f }
    & $iscc /Q "/DVersion=$Version" "/DOutput=$out" "$PSScriptRoot\Instruments.iss"
    if ($LASTEXITCODE) { throw 'the installer that chooses failed' }
    Write-Host 'W-Instruments-Setup.exe'
}
else { Build-One $Folder }
