$ErrorActionPreference = 'Stop'

$root      = $PSScriptRoot
$toolchain = Join-Path $root ".toolchain\w64devkit\bin"
$gcc       = Join-Path $toolchain "gcc.exe"
$gxx       = Join-Path $toolchain "g++.exe"
$objdump   = Join-Path $toolchain "objdump.exe"
$buildDir  = Join-Path $root "build"
$distDir   = Join-Path $root "dist"

if (-not (Test-Path $gxx)) {
    throw "Toolchain not found at $toolchain"
}

New-Item -ItemType Directory -Force -Path $buildDir, $distDir | Out-Null

$env:PATH = "$toolchain;$env:PATH"

$mhFiles = @(
    "third_party\minhook\buffer.c",
    "third_party\minhook\hook.c",
    "third_party\minhook\trampoline.c",
    "third_party\minhook\hde\hde64.c"
)

$cppFiles = @(
    "src\core.cpp",
    "src\cash.cpp",
    "src\progress.cpp",
    "src\spawn.cpp",
    "src\overlay.cpp",
    "src\trainer.cpp",
    "src\dllmain.cpp"
)

$objs = @()

Write-Host "Compiling MinHook..."
foreach ($f in $mhFiles) {
    $src = Join-Path $root $f
    $obj = Join-Path $buildDir ((Split-Path $f -Leaf) + ".o")
    & $gcc -O2 -DNDEBUG -DWIN32_LEAN_AND_MEAN -I"$root\third_party\minhook" -c $src -o $obj
    if ($LASTEXITCODE -ne 0) { throw "Failed compiling $f" }
    $objs += $obj
}

Write-Host "Compiling GTA6Trainer..."
foreach ($f in $cppFiles) {
    $src = Join-Path $root $f
    $obj = Join-Path $buildDir ((Split-Path $f -Leaf) + ".o")
    & $gxx -std=c++20 -O2 -DNDEBUG -DUNICODE -D_UNICODE -Wall -Wextra -Wno-missing-field-initializers -I"$root\src" -I"$root\third_party\minhook" -c $src -o $obj
    if ($LASTEXITCODE -ne 0) { throw "Failed compiling $f" }
    $objs += $obj
}

$dllPath = Join-Path $distDir "GTA6Trainer.dll"
Write-Host "Linking $dllPath..."
& $gxx -shared -s -o $dllPath @objs `
    -static-libgcc -static-libstdc++ `
    "-Wl,-Bstatic" -lwinpthread "-Wl,-Bdynamic" `
    -ld2d1 -ldwrite -lole32 -lpsapi -lshell32 -luser32 -lgdi32
if ($LASTEXITCODE -ne 0) { throw "Link failed" }

# Package XSEmuLauncher plugin ZIP (MUST contain ONLY .dll/.asi files so XSEmuLauncher classifies it as a plugin)
$zipPath = Join-Path $distDir "GTA6Trainer-XSEmu.zip"
if (Test-Path $zipPath) { Remove-Item $zipPath -Force }
Compress-Archive -Path $dllPath -DestinationPath $zipPath -CompressionLevel Optimal

Write-Host "`n=== Build Complete ==="
Get-Item $dllPath, $zipPath | Select-Object Name, Length, FullName | Format-Table -AutoSize

Write-Host "=== PE DLL Imports ==="
& $objdump -p $dllPath | Select-String "DLL Name:"
