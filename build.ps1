#Requires -Version 7.0
<#
Builds one of the instruments: VST3, Windows 11, MSVC from the Visual Studio 2022 Build Tools.

  pwsh -File common\build.ps1 elpiano\TommyEPiano            build
  pwsh -File common\build.ps1 elpiano\TommyEPiano -Test      build, run the tests, play every instrument of the finished plug-in (no sound card, no MIDI port is opened)
  pwsh -File common\build.ps1 elpiano\TommyEPiano -Install   build and copy the plug-in to the user's VST3 folder

Runs at idle priority, so a recording on the same machine is left in peace.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Instrument,
    [switch]$Test,
    [switch]$Install,
    [string]$Name, # the plug-in's name when the folder is named otherwise (sampler\TommyRompler-main is TommyRompler's main branch)
    [int]$Jobs = [math]::Max(2, [int]([Environment]::ProcessorCount / 2))
)
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
[System.Diagnostics.Process]::GetCurrentProcess().PriorityClass = 'Idle'

$root = Split-Path -Parent $PSScriptRoot
$source = if ([IO.Path]::IsPathRooted($Instrument)) { $Instrument } else { Join-Path $root $Instrument }
$name = if ($Name) { $Name } else { Split-Path -Leaf $source }
$build = Join-Path $source 'build'
# the target is named as the folder (TommyFX), the plug-in as the user wants it (Wfx); a folder with the new name keeps it (Wacoustic)
$product = if ($name -cmatch '^W[a-z]') { $name } else { 'W' + ($name -replace '^Tommy', '').ToLowerInvariant() }

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'The Visual Studio Build Tools (C++) were not found.' }
& cmd /c "`"$vs\VC\Auxiliary\Build\vcvars64.bat`" >nul && set" | ForEach-Object {
    $key, $value = $_ -split '=', 2
    if ($value) { Set-Item -LiteralPath "env:$key" -Value $value }
}
$tools = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake'
$env:PATH = "$tools\CMake\bin;$tools\Ninja;$env:PATH"

if (!(Test-Path "$build\build.ninja")) {
    cmake -S $source -B $build -G Ninja -DCMAKE_BUILD_TYPE=Release
    if ($LASTEXITCODE) { throw 'Configuration failed' }
}
$targets = @("${name}_VST3")
if (Select-String -Quiet -SimpleMatch "build ${name}_Standalone:" "$build\build.ninja") { $targets += "${name}_Standalone" } # a program of its own too
if ($Test) { $targets += 'Tests' }
cmake --build $build --parallel $Jobs --target $targets
if ($LASTEXITCODE) { throw 'Build failed' }

$plugin = Join-Path $build "${name}_artefacts\Release\VST3\$product.vst3"
if ($Test) {
    & "$build\Tests.exe"
    if ($LASTEXITCODE) { throw 'Tests failed' }
    # the tests are a program of their own; this is the plug-in as a host gets it
    $viewer = Join-Path $PSScriptRoot 'tools\viewer\build\viewer_artefacts\Release\viewer.exe'
    if (Test-Path $viewer) {
        & $viewer --check $plugin 2>&1 | ForEach-Object { "$_" }
        if ($LASTEXITCODE) { throw 'The finished plug-in has a silent instrument' }
    }
    else { Write-Warning 'The finished plug-in was not played: build common\tools\viewer first' }
}
if ($Install) {
    $folder = Join-Path $env:LOCALAPPDATA 'Programs\Common\VST3'
    $null = New-Item -ItemType Directory -Force -Path $folder
    $target = Join-Path $folder "$product.vst3"
    # moved aside first: a host that has the plug-in loaded holds its DLL, and the move then fails with nothing touched (a delete
    # took Resources away and left the DLL, 2026-12-18, and JJazzLab could not start without the parameter table)
    $old = "$target.old"
    if (Test-Path $old) { Remove-Item -Recurse -Force -LiteralPath $old }
    if (Test-Path $target) {
        try { Rename-Item -LiteralPath $target -NewName (Split-Path -Leaf $old) -ErrorAction Stop }
        catch { throw "$product is in use (a host has it loaded): close the host and install again. Nothing was changed." }
    }
    Copy-Item -Recurse -LiteralPath $plugin -Destination $target
    if (Test-Path $old) { Remove-Item -Recurse -Force -LiteralPath $old }
    "Installed: $target"
}
"Built: $plugin"
