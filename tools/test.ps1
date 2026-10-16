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
$names = @('numeric_test','component_test','account_name_test','ordered_callbacks_test','button_test','list_test','bool_test','bool_async_test','money_plan_test','money_command_test','imgui_ids_test','skills_test','skills_command_test','friends_command_test','session_trace_test','region_state_test','region_command_test','pending_join_test','script_dispatch_test','reliable_packet_test','packed_event_test','quick_access_test','runtime_profile_test','runtime_profile_async_test','command_state_concurrency_test','state_serialization_test','navigation_index_test','animation_request_test','player_all_test','saved_players_fetch_scope_test','lx_vision_test','lua_draft_test','json_archive_test','outfit_test')
$names += @('teleport_history_test')
$names += @('matchmaking_lifecycle_test','self_update_test')
$names += @('vehicle_tool_request_test','weapon_loadout_test')
$names += @('local_teleport_test')
$names += @('survival_plan_test','survival_command_test','local_map_plan_test')
$names += @('players_registry_test','player_info_snapshot_test')
$names += @('saved_player_ui_test')
$names += @('saved_player_store_test','presence_snapshot_test')
$names += @('fast_join_test')
$names += @('vehicle_performance_plan_test','vehicle_performance_command_test')
$names += @('script_data_test')
$names += @('rank_plan_test','rank_editor_test','rank_live_plan_test')
$names += @('random_events_test')
$names += @('compact_ui_test')
$names += @('casino_lifecycle_test','http_forward_test')
$names += @('cashier_transaction_test')
$names += @('native_hooks_test','node_context_test','event_ack_lifecycle_test','control_payload_reader_test')
$names += @('session_diagnostics_test')
$names += @('pattern_scanner_test')
foreach ($name in $names) {
    $argsForCompiler = @('/std:c++latest', '/EHsc', '/MD')
    if ($name -eq 'vehicle_performance_command_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'vehicle_performance_mocks'), '-I', (Join-Path $testRoot 'bool_async_mocks')) }
    if ($name -eq 'script_data_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'script_data_mocks')) }
    if ($name -eq 'rank_editor_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'rank_editor_mocks')) }
    if ($name -eq 'random_events_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'random_events_mocks')) }
    if ($name -eq 'compact_ui_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'compact_ui_mocks')) }
    if ($name -eq 'casino_lifecycle_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'casino_mocks')) }
    if ($name -eq 'http_forward_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'http_forward_mocks')) }
    if ($name -eq 'session_diagnostics_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'session_diagnostics_mocks')) }
    if ($name -eq 'pattern_scanner_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'pattern_scanner_mocks')) }
    if ($name -eq 'cashier_transaction_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'shopping_mocks')) }
    if ($name -eq 'event_ack_lifecycle_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'event_ack_mocks')) }
    if ($name -eq 'node_context_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'node_context_mocks')) }
    if ($name -eq 'native_hooks_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'native_hooks_mocks')) }
    if ($name -eq 'fast_join_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'fast_join_mocks')) }
    if ($name -eq 'saved_player_ui_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'saved_player_ui_mocks')) }
    if ($name -eq 'players_registry_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'players_mocks')) }
    if ($name -eq 'player_info_snapshot_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'player_info_mocks'), '-I', (Join-Path $testRoot 'players_mocks')) }
    if ($name -eq 'survival_command_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'survival_mocks'), '-I', (Join-Path $testRoot 'bool_async_mocks')) }
    if ($name -eq 'local_map_plan_test') { $argsForCompiler += @('-I', (Join-Path $BuildDir '_deps/pugixml-src/src')) }
    if ($name -eq 'local_teleport_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'local_teleport_mocks')) }
    if ($name -eq 'matchmaking_lifecycle_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'matchmaking_mocks')) }
    if ($name -eq 'self_update_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'self_update_mocks')) }
    if ($name -in @('bool_async_test','ordered_callbacks_test','button_test','runtime_profile_async_test')) { $argsForCompiler += @('-I', (Join-Path $testRoot 'bool_async_mocks')) }
    if ($name -eq 'lx_vision_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'lx_vision_mocks'), '-I', (Join-Path $testRoot 'bool_async_mocks')) }
    if ($name -eq 'player_all_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'player_all_mocks')) }
    if ($name -eq 'friends_command_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'friends_mocks')) }
    if ($name -eq 'region_command_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'region_mocks'), '-I', (Join-Path $testRoot 'friends_mocks')) }
    if ($name -eq 'pending_join_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'join_mocks')) }
    if ($name -eq 'script_dispatch_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'script_dispatch_mocks')) }
    if ($name -eq 'money_command_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'money_mocks')) }
    if ($name -eq 'skills_command_test') { $argsForCompiler += @('-I', (Join-Path $testRoot 'skills_mocks')) }
    $argsForCompiler += @('-I', (Join-Path $testRoot 'outfit_mocks'), '-I', (Join-Path $projectRoot 'src'), '-I', (Join-Path $BuildDir '_deps/json-src/single_include'), '-I', (Join-Path $BuildDir '_deps/imgui-src'), (Join-Path $testRoot "$name.cpp"))
    $argsForCompiler += ('/Fe' + (Join-Path $testOutput "$name.exe"))
    $argsForCompiler += ('/Fo' + (Join-Path $testOutput "$name.obj"))
    if ($name -eq 'local_map_plan_test') {
        # Compile the exact pinned parser library used in production.
        $argsForCompiler = $argsForCompiler | Where-Object { $_ -ne ('/Fo' + (Join-Path $testOutput "$name.obj")) }
        $argsForCompiler += @((Join-Path $BuildDir '_deps/pugixml-src/src/pugixml.cpp'), ('/Fo' + $testOutput + '/'))
    }
    if ($name -eq 'compact_ui_test') {
        $argsForCompiler = $argsForCompiler | Where-Object { $_ -ne ('/Fo' + (Join-Path $testOutput "$name.obj")) }
        $argsForCompiler += @((Join-Path $projectRoot 'src/game/frontend/fonts/MainFont.cpp'), (Join-Path $projectRoot 'src/game/frontend/fonts/IconFont.cpp'), ('/Fo' + $testOutput + '/'))
    }
    if ($name -in @('imgui_ids_test','button_test','navigation_index_test','compact_ui_test')) { $argsForCompiler += @('/link', (Join-Path $BuildDir 'imgui.lib')) }
    & $compiler @argsForCompiler
    if ($LASTEXITCODE -ne 0) { throw "Falha na compilacao do teste $name" }
}
& python (Join-Path $PSScriptRoot 'run-offline-tests.py') $testOutput
if ($LASTEXITCODE -ne 0) { throw 'Falha nos testes offline.' }
