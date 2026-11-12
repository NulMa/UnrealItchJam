#!/usr/bin/env bash
# Safe editor cycle for automation: graceful quit (save) -> optional build -> clear restore data -> launch -> wait for MCP.
# Usage: Tools/ue_restart.sh [build|package]   (bash, from anywhere; package = Shipping build via Tools/package.sh while the editor is closed)
# Never leaves the editor stuck on the "Restore Packages" dialog.
set -u
PROJ="C:/Dev/UnrealItchJam/Game/FinalCut/FinalCut.uproject"
GAME="/c/Dev/UnrealItchJam/Game/FinalCut"
UMCP="$GAME/Tools/umcp.py"
TMP="$(mktemp -d)"
running() { tasklist //FI "IMAGENAME eq UnrealEditor.exe" | grep -qi UnrealEditor; }
mcp_up() { curl -s -o /dev/null -m 2 http://127.0.0.1:8000/mcp; }

if running; then
  if mcp_up; then
    cat > "$TMP/quit.py" <<'PY'
try:
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if unreal.EditorLevelLibrary.get_game_world() if hasattr(unreal.EditorLevelLibrary,'get_game_world') else None: pass
except Exception: pass
try: unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).editor_request_end_play()
except Exception: pass
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
unreal.SystemLibrary.quit_editor()
'quitting'
PY
    py -3.12 "$UMCP" py "$TMP/quit.py" >/dev/null 2>&1
  fi
  for i in $(seq 1 45); do running || break; sleep 2; done
  if running; then echo "[ue] graceful quit timed out -> force kill"; taskkill //IM UnrealEditor.exe //F >/dev/null 2>&1; sleep 3; fi
fi
taskkill //IM LiveCodingConsole.exe //F >/dev/null 2>&1

if [ "${1:-}" = "build" ]; then
  "/c/UE_5.9/Engine/Build/BatchFiles/Build.bat" FinalCutEditor Win64 Development -Project="$PROJ" -WaitMutex 2>&1 | grep -E "error|Result:" | head -20
fi
if [ "${1:-}" = "package" ]; then
  bash "$GAME/Tools/package.sh"
fi

# remove crash-restore data so the "Restore Packages" dialog can never block startup
rm -f "$GAME/Saved/Autosaves/PackageRestoreData.json"
rm -rf "$GAME/Saved/Autosaves/Game" 2>/dev/null

powershell -Command "Start-Process 'C:\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe' -ArgumentList '\"C:\Dev\UnrealItchJam\Game\FinalCut\FinalCut.uproject\"'"
for i in $(seq 1 120); do
  mcp_up && { echo "[ue] editor up (MCP) after $((i*5))s"; exit 0; }
  # a modal dialog (restore / crash / message) blocks startup: detect by window title and dismiss
  T=$(powershell -NoProfile -Command "(Get-Process UnrealEditor -ErrorAction SilentlyContinue | Where-Object {\$_.MainWindowTitle -ne ''} | Select-Object -ExpandProperty MainWindowTitle) -join '|'")
  if echo "$T" | grep -qi -E "restore|복원|crash|오류|error"; then
    echo "[ue] blocking dialog detected: $T -> dismissing (Esc/No)"
    powershell -NoProfile -Command "\$w=New-Object -ComObject WScript.Shell; \$p=Get-Process UnrealEditor | Select-Object -First 1; if(\$w.AppActivate(\$p.Id)){Start-Sleep -Milliseconds 300; \$w.SendKeys('{ESC}')}" >/dev/null 2>&1
  fi
  sleep 5
done
echo "[ue] editor did not come up in 10 min"; exit 1
