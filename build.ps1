#Requires -Version 7.0
<#
Builds one of the instruments: VST3, Windows 11, MSVC from the Visual Studio 2022 Build Tools.

  pwsh -File common\build.ps1 elpiano\TommyTines            build
  pwsh -File common\build.ps1 elpiano\TommyTines -Test      build and run the tests (no sound card, no MIDI port is opened)
  pwsh -File common\build.ps1 elpiano\TommyTines -Install   build and copy the plug-in to the user's VST3 folder

Runs at idle priority, so a recording on the same machine is left in peace.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Instrument,
    [switch]$Test,
    [switch]$Install,
    [int]$Jobs = [math]::Max(2, [int]([Environment]::ProcessorCount / 2))
)
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
[System.Diagnostics.Process]::GetCurrentProcess().PriorityClass = 'Idle'

$root = Split-Path -Parent $PSScriptRoot
$source = if ([IO.Path]::IsPathRooted($Instrument)) { $Instrument } else { Join-Path $root $Instrument }
$name = Split-Path -Leaf $source
$build = Join-Path $source 'build'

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
if ($Test) { $targets += 'Tests' }
cmake --build $build --parallel $Jobs --target $targets
if ($LASTEXITCODE) { throw 'Build failed' }

$plugin = Join-Path $build "${name}_artefacts\Release\VST3\$name.vst3"
if ($Test) {
    & "$build\Tests.exe"
    if ($LASTEXITCODE) { throw 'Tests failed' }
}
if ($Install) {
    $folder = Join-Path $env:LOCALAPPDATA 'Programs\Common\VST3'
    $null = New-Item -ItemType Directory -Force -Path $folder
    $target = Join-Path $folder "$name.vst3"
    if (Test-Path $target) { Remove-Item -Recurse -Force -LiteralPath $target }
    Copy-Item -Recurse -LiteralPath $plugin -Destination $target
    "Installed: $target"
}
"Built: $plugin"
