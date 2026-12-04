param([switch]$Quiet)
$ErrorActionPreference = 'Stop'

if (Get-Process reaper -ErrorAction SilentlyContinue) {
    throw 'Guarda tu sesión y cierra REAPER antes de instalar G-LIVE.'
}

$source = Join-Path $PSScriptRoot 'G-LIVE.vst3'
if (-not (Test-Path $source)) {
    throw 'Extrae el ZIP completo antes de ejecutar Instalar.cmd.'
}

$folder = Join-Path $env:LOCALAPPDATA 'Programs\Common\VST3'
$target = Join-Path $folder 'G-LIVE.vst3'
$backup = Join-Path $env:LOCALAPPDATA ('G-LIVE\Backups\' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$moved = @()
$copyStarted = $false

New-Item -ItemType Directory -Path $folder -Force | Out-Null
try {
    # Todas estas versiones comparten la identidad interna VST3.
    foreach ($name in @('RSUITE.vst3', 'GASUITE.vst3', 'G-LIVE.vst3')) {
        $old = Join-Path $folder $name
        if (Test-Path $old) {
            New-Item -ItemType Directory -Path $backup -Force | Out-Null
            Move-Item -LiteralPath $old -Destination $backup
            $moved += @{ original = $old; saved = (Join-Path $backup $name) }
        }
    }

    $copyStarted = $true
    Copy-Item -LiteralPath $source -Destination $folder -Recurse
} catch {
    if ($copyStarted -and (Test-Path $target)) {
        Remove-Item -LiteralPath $target -Recurse -Force
    }
    foreach ($item in $moved) {
        Move-Item -LiteralPath $item.saved -Destination $item.original
    }
    throw
}

Write-Host "Instalado: $target"
if ($moved.Count -gt 0) { Write-Host "Versión anterior conservada: $backup" }
Write-Host 'Abre el DAW, vuelve a escanear VST3 y busca G-LIVE.'
if (-not $Quiet) { Read-Host 'Presiona Enter para cerrar' }
