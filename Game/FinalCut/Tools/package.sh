#!/bin/bash
# One-command Shipping package -> Game/FinalCut/Build/Win64 (log: Saved/package.log)
P="C:/Dev/UnrealItchJam/Game/FinalCut/FinalCut.uproject"
OUT="C:/Dev/UnrealItchJam/Game/FinalCut/Build"
cmd //c "C:\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="$P" -noP4 -platform=Win64 -clientconfig=Shipping \
  -build -cook -stage -pak -iostore -compressed -package -archive -archivedirectory="$OUT" -prereqs=false -nodebuginfo -unattended -utf8output \
  > /c/Dev/UnrealItchJam/Game/FinalCut/Saved/package.log 2>&1
tail -5 /c/Dev/UnrealItchJam/Game/FinalCut/Saved/package.log
du -sh "$OUT/Windows" "$OUT/Win64" 2>/dev/null
