# build_dropin.ps1 — monta a pasta drop-in pronta para copiar na raiz do jogo
# Uso: powershell -ExecutionPolicy Bypass -File tools\build_dropin.ps1 [-Plugin <dll>]

param(
    [string]$Plugin = "",
    [string]$LoaderSource = "third_party\DSCSModLoader-release",
    [string]$Out = "dropin"
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$loader = Join-Path $root $LoaderSource
$target = Join-Path $root $Out

if (-not $Plugin) {
    $autoPlugin = Join-Path $root "build\BattleSpeedPlugin.dll"
    if (Test-Path $autoPlugin) { $Plugin = $autoPlugin }
}

if (-not (Test-Path $loader)) { throw "Pasta do loader nao encontrada: $loader" }

if (Test-Path $target) { Remove-Item -LiteralPath $target -Recurse -Force }
New-Item -ItemType Directory -Path $target -Force | Out-Null

Get-ChildItem -LiteralPath $loader -Force | Copy-Item -Destination $target -Recurse -Force

# O loader le config.toml de app_digister/ (layout do release upstream).
$configPath = Join-Path $target "app_digister\config.toml"
if (-not (Test-Path $configPath)) { throw "config.toml do loader nao encontrado: $configPath" }

$configText = [IO.File]::ReadAllText($configPath)
$speedValue = if ($Plugin -and (Test-Path $Plugin)) { "1.0" } else { "2.0" }
$configText = [regex]::Replace($configText, '(?m)^Speedup=.*$', "Speedup=$speedValue")
[IO.File]::WriteAllText($configPath, $configText, (New-Object Text.UTF8Encoding($false)))

if ($Plugin -and (Test-Path $Plugin)) {
    $pluginsDir = Join-Path $target "resources\plugins"
    New-Item -ItemType Directory -Path $pluginsDir -Force | Out-Null
    Copy-Item -LiteralPath $Plugin -Destination (Join-Path $pluginsDir "BattleSpeedPlugin.dll") -Force
    Copy-Item -LiteralPath (Join-Path $root "config\battle_speed.ini") -Destination (Join-Path $target "resources\battle_speed.ini") -Force
}

$guide = Join-Path $root "LEIA-ME.txt"
if (Test-Path $guide) { Copy-Item -LiteralPath $guide -Destination (Join-Path $target "LEIA-ME.txt") -Force }

Write-Output "drop-in pronto: $target"
Write-Output "Speedup=$speedValue em app_digister/config.toml"
Get-ChildItem -LiteralPath $target -Force | Select-Object Name, Mode | Format-Table -AutoSize
