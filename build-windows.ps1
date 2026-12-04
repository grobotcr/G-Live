$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) { throw 'Instala CMake y Visual Studio 2022 con Desarrollo de escritorio con C++.' }
$generator = 'Visual Studio 17 2022'
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (Test-Path $vswhere) {
    $version = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationVersion
    if ($version -and ([version]$version).Major -ge 18) { $generator = 'Visual Studio 18 2026' }
}
cmake -S . -B build -G $generator -A x64
if ($LASTEXITCODE -ne 0) { throw 'Fallo la configuracion.' }
cmake --build build --config Release --parallel
if ($LASTEXITCODE -ne 0) { throw 'Fallo la compilacion.' }
ctest --test-dir build -C Release --output-on-failure
if ($LASTEXITCODE -ne 0) { throw 'Fallaron las pruebas DSP.' }
Write-Host 'Plugin: build\RefugioSuite_artefacts\Release\VST3\G-LIVE.vst3'
Write-Host 'Copia la carpeta .vst3 completa a C:\Program Files\Common Files\VST3'
