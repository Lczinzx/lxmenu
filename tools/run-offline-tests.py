from pathlib import Path
import subprocess
import sys
import tempfile

folder = Path(sys.argv[1]).resolve()
names = ['numeric_test', 'component_test', 'account_name_test', 'ordered_callbacks_test', 'button_test', 'list_test', 'bool_test', 'bool_async_test', 'money_plan_test', 'money_command_test', 'imgui_ids_test', 'skills_test', 'skills_command_test', 'friends_command_test', 'session_trace_test', 'region_state_test', 'region_command_test', 'pending_join_test', 'script_dispatch_test']
results = []
for name in names:
    run = subprocess.run([str(folder / (name + '.exe'))], cwd=folder, capture_output=True, text=True, check=True)
    results.append(name + '\n' + run.stdout)
with tempfile.TemporaryDirectory(prefix='outfit-fixture-', dir=folder) as fixture:
    run = subprocess.run([str(folder / 'outfit_test.exe'), fixture], cwd=folder, capture_output=True, text=True, check=True)
    results.append('outfit_test\n' + run.stdout)
text = '\n'.join(results)
(folder / 'results.txt').write_text(text, encoding='utf8')
print(f"PASS {text.count('PASS ')} offline checks; GTA calls are mocked.")
