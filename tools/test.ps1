param([string]$BuildDir = '')
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent
if (!$BuildDir) { $BuildDir = Join-Path $projectRoot 'build' }
$testRoot = Join-Path $projectRoot 'tests/offline'
$testOutput = Join-Path $BuildDir 'offline-tests'
New-Item -ItemType Directory -Path $testOutput -Force | Out-Null
$compiler = (Get-Command clang++.exe -ErrorAction SilentlyContinue).Source
if (!$compiler -and (Test-Path 'C:/Program Files/LLVM/bin/clang++.exe')) { $compiler = 'C:/Program Files/LLVM/bin/clang++.exe' }
if (!$compiler) { throw 'clang++ ausente. Use um terminal com MSVC e LLVM configurados.' }
$names = @('numeric_test','list_test','bool_test','money_plan_test','money_command_test','imgui_ids_test','skills_test','skills_command_test','outfit_test')
foreach ($name in $names) {
    $argsForCompiler = @('-std=c++23', '-fms-runtime-lib=dll')
    if ($name -eq 'money_command_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'money_mocks')) }
    if ($name -eq 'skills_command_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'skills_mocks')) }
    $argsForCompiler += @('-I', (Join-Path $testRoot 'outfit_mocks'), '-I', (Join-Path $projectRoot 'src'), '-I', (Join-Path $BuildDir '_deps/json-src/single_include'), '-I', (Join-Path $BuildDir '_deps/imgui-src'), (Join-Path $testRoot "$name.cpp"))
    if ($name -eq 'imgui_ids_test') { $argsForCompiler += (Join-Path $BuildDir 'imgui.lib') }
    $argsForCompiler += @('-Xlinker', 'ucrt.lib', '-o', (Join-Path $testOutput "$name.exe"))
    & $compiler @argsForCompiler
    if ($LASTEXITCODE -ne 0) { throw "Falha na compilacao do teste $name" }
}
& python (Join-Path $PSScriptRoot 'run-offline-tests.py') $testOutput
if ($LASTEXITCODE -ne 0) { throw 'Falha nos testes offline.' }
