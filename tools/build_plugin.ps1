# build_plugin.ps1 — compila o plugin F5 com o MinGW portátil incluído.
# Uso: powershell -ExecutionPolicy Bypass -File tools\build_plugin.ps1

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$gcc = Join-Path $root "third_party\mingw\mingw64\bin\gcc.exe"
$source = Join-Path $root "src\BattleSpeedPlugin.c"
$outputDir = Join-Path $root "build"
$output = Join-Path $outputDir "BattleSpeedPlugin.dll"

if (-not (Test-Path $gcc)) { throw "MinGW nao encontrado: $gcc" }
if (-not (Test-Path $source)) { throw "Fonte nao encontrada: $source" }
New-Item -ItemType Directory -Path $outputDir -Force | Out-Null

& $gcc -shared -O2 -s -Wall -o $output $source -lkernel32
if ($LASTEXITCODE -ne 0) { throw "Falha ao compilar o plugin" }

Write-Output "plugin compilado: $output"
