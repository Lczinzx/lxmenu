from pathlib import Path
import subprocess
import sys
import tempfile

folder = Path(sys.argv[1]).resolve()
names = ['numeric_test', 'component_test', 'account_name_test', 'ordered_callbacks_test', 'button_test', 'list_test', 'bool_test', 'bool_async_test', 'money_plan_test', 'money_command_test', 'imgui_ids_test', 'skills_test', 'skills_command_test', 'friends_command_test', 'session_trace_test', 'region_state_test', 'region_command_test', 'pending_join_test', 'script_dispatch_test', 'reliable_packet_test', 'packed_event_test', 'quick_access_test', 'runtime_profile_test', 'runtime_profile_async_test', 'command_state_concurrency_test', 'state_serialization_test', 'navigation_index_test', 'animation_request_test', 'player_all_test', 'saved_players_fetch_scope_test', 'lx_vision_test']
names += ['teleport_history_test']
names += ['matchmaking_lifecycle_test', 'self_update_test']
names += ['vehicle_tool_request_test']
names += ['local_teleport_test']
names += ['survival_plan_test', 'survival_command_test', 'local_map_plan_test']
names += ['players_registry_test', 'player_info_snapshot_test']
names += ['saved_player_ui_test']
names += ['saved_player_store_test', 'presence_snapshot_test']
names += ['fast_join_test']
names += ['vehicle_performance_plan_test', 'vehicle_performance_command_test']
names += ['script_data_test']
names += ['rank_plan_test', 'rank_editor_test', 'rank_live_plan_test']
names += ['random_events_test']
names += ['compact_ui_test']
names += ['casino_lifecycle_test', 'http_forward_test']
names += ['cashier_transaction_test']
names += ['native_hooks_test', 'node_context_test', 'event_ack_lifecycle_test', 'control_payload_reader_test']
names += ['session_diagnostics_test']
names += ['pattern_scanner_test']
results = []
for name in names:
    run = subprocess.run([str(folder / (name + '.exe'))], cwd=folder, capture_output=True, text=True, encoding="utf-8", errors="replace", check=True)
    results.append(name + '\n' + run.stdout)
with tempfile.TemporaryDirectory(prefix='weapon-loadout-fixture-', dir=folder) as weapon_loadout:
    run = subprocess.run([str(folder / 'weapon_loadout_test.exe'), weapon_loadout], cwd=folder, capture_output=True, text=True, encoding="utf-8", errors="replace", check=True)
    results.append('weapon_loadout_test\n' + run.stdout)
with tempfile.TemporaryDirectory(prefix='lua-draft-fixture-', dir=folder) as draft:
    run = subprocess.run([str(folder / 'lua_draft_test.exe'), draft], cwd=folder, capture_output=True, text=True, encoding="utf-8", errors="replace", check=True)
    results.append('lua_draft_test\n' + run.stdout)
with tempfile.TemporaryDirectory(prefix='archive-fixture-', dir=folder) as archive:
    run = subprocess.run([str(folder / 'json_archive_test.exe'), archive], cwd=folder, capture_output=True, text=True, encoding="utf-8", errors="replace", check=True)
    results.append('json_archive_test\n' + run.stdout)
with tempfile.TemporaryDirectory(prefix='outfit-fixture-', dir=folder) as fixture:
    run = subprocess.run([str(folder / 'outfit_test.exe'), fixture], cwd=folder, capture_output=True, text=True, encoding="utf-8", errors="replace", check=True)
    results.append('outfit_test\n' + run.stdout)
text = '\n'.join(results)
(folder / 'results.txt').write_text(text, encoding='utf8')
print(f"PASS {text.count('PASS ')} offline checks; GTA calls are mocked.")
