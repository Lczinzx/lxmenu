param([ValidateRange(1,64)][int]$Jobs = 4)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent
$locator = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$visualStudio = & $locator -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$visualStudio) { throw 'Visual Studio C++ Build Tools ausente.' }
& (Join-Path $visualStudio 'Common7/Tools/Launch-VsDevShell.ps1') -Arch amd64 -HostArch amd64 -SkipAutomaticLocation
$cmake = Join-Path $visualStudio 'Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
$ninja = Join-Path $visualStudio 'Common7/IDE/CommonExtensions/Microsoft/CMake/Ninja/ninja.exe'
$llvm = Join-Path $env:ProgramFiles 'LLVM/bin'
if (!(Test-Path (Join-Path $llvm 'clang++.exe'))) { throw 'Instale LLVM/Clang com suporte a C++23.' }
$env:PATH = "$llvm;$(Split-Path $ninja);$env:PATH"
$ErrorActionPreference = 'Continue'
& $cmake -S $projectRoot -B (Join-Path $projectRoot 'build') -G Ninja "-DCMAKE_MAKE_PROGRAM=$ninja" "-DCMAKE_C_COMPILER=$(Join-Path $llvm 'clang.exe')" "-DCMAKE_CXX_COMPILER=$(Join-Path $llvm 'clang++.exe')" -DCMAKE_BUILD_TYPE=RelWithDebInfo
if ($LASTEXITCODE -ne 0) { throw 'Falha na configuracao.' }
& $cmake --build (Join-Path $projectRoot 'build') --target YimMenuV2 --parallel $Jobs
if ($LASTEXITCODE -ne 0) { throw 'Falha na compilacao.' }
