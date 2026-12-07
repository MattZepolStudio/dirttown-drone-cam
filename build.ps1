# Builds drone_cam.dll with MSVC (Visual Studio 2022, "Desktop development with C++").
#
#   .\build.ps1                      -> dist\drone_cam.dll + dist\mod.json
#   .\build.ps1 -Package             -> also dist\drone-cam-<version>-b<build>.zip (for the loader)
#   .\build.ps1 -Sdk C:\path\to\sdk  -> folder that contains dt_mod_api.h
#
# The SDK header (dt_mod_api.h) comes from RaresKeY/dirt-town-mods (folder sdk/).
param(
    [string]$Sdk = $env:DT_MOD_SDK,
    [switch]$Package
)
$ErrorActionPreference = "Stop"
$root = $PSScriptRoot
$out  = Join-Path $root "dist"

if (-not $Sdk) {
    foreach ($c in @("$root\third_party\dirt-town-mods\sdk", "$root\..\..\upstream\sdk")) {
        if (Test-Path "$c\dt_mod_api.h") { $Sdk = $c; break }
    }
}
if (-not $Sdk -or -not (Test-Path "$Sdk\dt_mod_api.h")) {
    throw "dt_mod_api.h not found. Clone https://github.com/RaresKeY/dirt-town-mods into third_party\dirt-town-mods, or pass -Sdk <folder>."
}
New-Item -ItemType Directory -Force $out | Out-Null

$installer = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer"
$env:Path = "$installer;$env:Path"   # vcvars64.bat needs vswhere.exe
$vs = & "$installer\vswhere.exe" -latest -products * -property installationPath
$vcvars = Join-Path $vs "VC\Auxiliary\Build\vcvars64.bat"

$cmd = "`"$vcvars`" >nul && cl /nologo /std:c++20 /O2 /W4 /WX /MT /LD /utf-8 " +
       "/I`"$Sdk`" /I`"$root\include`" `"$root\src\drone_cam.cpp`" /Fo`"$out\\`" /Fe`"$out\drone_cam.dll`" " +
       "/link user32.lib kernel32.lib"
cmd /c $cmd
if ($LASTEXITCODE -ne 0) { throw "build failed" }
Copy-Item (Join-Path $root "mod.json") $out -Force
Remove-Item "$out\*.obj","$out\*.exp","$out\*.lib" -ErrorAction SilentlyContinue
Write-Host "OK -> $out\drone_cam.dll"

if ($Package) {
    $meta = Get-Content (Join-Path $root "mod.json") -Raw -Encoding utf8 | ConvertFrom-Json
    $base = "drone-cam-{0}-b{1}" -f $meta.version, $meta.steam_build_id
    # 1) RaresKeY's loader: mod.json + dll at the top of the zip (Import Mod ZIP)
    $zip = Join-Path $out "$base-RaresKeY-loader.zip"
    Remove-Item $zip -ErrorAction SilentlyContinue
    Compress-Archive -Path "$out\mod.json", "$out\drone_cam.dll" -DestinationPath $zip
    Write-Host "OK -> $zip"
    # 2) veilednet's Dirt Town Mod Loader: mods/drone_cam/{mod.toml, dll} (drop the zip into Dirt Town\mods)
    # (built with .NET: Compress-Archive of PowerShell 5.1 writes "\" in zip paths, which is not standard)
    Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
    $zip2 = Join-Path $out "$base-DirtTownModLoader.zip"
    Remove-Item $zip2 -ErrorAction SilentlyContinue
    $za = [IO.Compression.ZipFile]::Open($zip2, [IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($pair in @(@((Join-Path $root "mod.toml"), "mods/drone_cam/mod.toml"),
                            @("$out\drone_cam.dll", "mods/drone_cam/drone_cam.dll"))) {
            [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($za, $pair[0], $pair[1])
        }
    } finally { $za.Dispose() }
    Write-Host "OK -> $zip2"
}