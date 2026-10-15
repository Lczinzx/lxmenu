param([string]$BuildDir = '')
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent
if (!$BuildDir) { $BuildDir = Join-Path $projectRoot 'build' }
$testRoot = Join-Path $projectRoot 'tests/offline'
$testOutput = Join-Path $BuildDir 'offline-tests'
New-Item -ItemType Directory -Path $testOutput -Force | Out-Null
$compiler = (Get-Command clang-cl.exe -ErrorAction SilentlyContinue).Source
if (!$compiler -and (Test-Path 'C:/Program Files/LLVM/bin/clang-cl.exe')) { $compiler = 'C:/Program Files/LLVM/bin/clang-cl.exe' }
if (!$compiler) { throw 'clang-cl ausente. Use um terminal com MSVC e LLVM configurados.' }
$names = @('numeric_test','component_test','account_name_test','ordered_callbacks_test','button_test','list_test','bool_test','bool_async_test','money_plan_test','money_command_test','imgui_ids_test','skills_test','skills_command_test','friends_command_test','session_trace_test','region_state_test','region_command_test','pending_join_test','script_dispatch_test','outfit_test')
foreach ($name in $names) {
    $argsForCompiler = @('/std:c++latest', '/EHsc', '/MD')
    if ($name -in @('bool_async_test','ordered_callbacks_test','button_test')) { $argsForCompiler += @('-I', (Join-Path $testRoot 'bool_async_mocks')) }
    if ($name -eq 'friends_command_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'friends_mocks')) }
    if ($name -eq 'region_command_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'region_mocks'), '-I', (Join-Path $testRoot 'friends_mocks')) }
    if ($name -eq 'pending_join_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'join_mocks')) }
    if ($name -eq 'script_dispatch_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'script_dispatch_mocks')) }
    if ($name -eq 'money_command_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'money_mocks')) }
    if ($name -eq 'skills_command_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'skills_mocks')) }
    $argsForCompiler += @('-I', (Join-Path $testRoot 'outfit_mocks'), '-I', (Join-Path $projectRoot 'src'), '-I', (Join-Path $BuildDir '_deps/json-src/single_include'), '-I', (Join-Path $BuildDir '_deps/imgui-src'), (Join-Path $testRoot "$name.cpp"))
    $argsForCompiler += ('/Fe' + (Join-Path $testOutput "$name.exe"))
    $argsForCompiler += ('/Fo' + (Join-Path $testOutput "$name.obj"))
    if ($name -in @('imgui_ids_test','button_test')) { $argsForCompiler += @('/link', (Join-Path $BuildDir 'imgui.lib')) }
    & $compiler @argsForCompiler
    if ($LASTEXITCODE -ne 0) { throw "Falha na compilacao do teste $name" }
}
& python (Join-Path $PSScriptRoot 'run-offline-tests.py') $testOutput
if ($LASTEXITCODE -ne 0) { throw 'Falha nos testes offline.' }
