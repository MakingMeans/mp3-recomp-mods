# Compila los mods de mods\<nombre>\ en mods\<nombre>\build\<mod_filename>.nrm (Windows, PowerShell).
#   .\tools\build.ps1                         todos los mods
#   .\tools\build.ps1 -Mod rare_items         uno solo
#   .\tools\build.ps1 -RecompModTool C:\ruta\RecompModTool.exe
#   .\tools\build.ps1 -Clean
# Necesita clang y ld.lld (LLVM para Windows) en el PATH y RecompModTool.
param(
    [string]$Mod = "",
    [string]$RecompModTool = "RecompModTool",
    [string]$Clang = "clang",
    [string]$Lld = "ld.lld",
    [switch]$Clean
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
if (Test-Path $RecompModTool) { $RecompModTool = (Resolve-Path $RecompModTool).Path }

$CFlags = @(
    "-target", "mips", "-mips2", "-mabi=32", "-O2", "-G0", "-mno-abicalls", "-mno-odd-spreg",
    "-mno-check-zero-division", "-fomit-frame-pointer", "-ffast-math", "-fno-unsafe-math-optimizations",
    "-fno-builtin-memset", "-Wall", "-Wextra", "-Wno-unused-parameter", "-Wno-unsupported-floating-point-opt",
    "-nostdinc", "-ffunction-sections", "-I", (Join-Path $Root "include")
)
$LdFlags = @(
    "-nostdlib", "-T", (Join-Path $Root "mod.ld"), "--unresolved-symbols=ignore-all", "--emit-relocs",
    "-e", "0", "--no-nmagic", "-gc-sections"
)

$mods = if ($Mod) { @($Mod) } else { Get-ChildItem (Join-Path $Root "mods") -Directory | ForEach-Object { $_.Name } }

foreach ($m in $mods) {
    $dir = Join-Path $Root "mods\$m"
    $build = Join-Path $dir "build"
    if (-not (Test-Path (Join-Path $dir "mod.toml"))) { throw "No existe mods\$m\mod.toml" }
    if ($Clean) { if (Test-Path $build) { Remove-Item -Recurse -Force $build }; continue }
    New-Item -ItemType Directory -Force $build | Out-Null

    $objs = @()
    foreach ($src in Get-ChildItem (Join-Path $dir "src") -Filter *.c) {
        $obj = Join-Path $build ($src.BaseName + ".o")
        & $Clang @CFlags -I (Join-Path $dir "src") -c $src.FullName -o $obj
        if ($LASTEXITCODE -ne 0) { throw "Falló clang en $($src.Name)" }
        $objs += $obj
    }
    & $Lld @objs @LdFlags -Map (Join-Path $build "mod.map") -o (Join-Path $build "mod.elf")
    if ($LASTEXITCODE -ne 0) { throw "Falló ld.lld en $m" }

    Push-Location $dir
    try {
        & $RecompModTool "mod.toml" "build"
        if ($LASTEXITCODE -ne 0) { throw "Falló RecompModTool en $m (¿un nombre de símbolo que no existe?)" }
    } finally { Pop-Location }
    Write-Host "Listo: $m -> $(Get-ChildItem $build -Filter *.nrm | Select-Object -First 1 -ExpandProperty FullName)"
}
