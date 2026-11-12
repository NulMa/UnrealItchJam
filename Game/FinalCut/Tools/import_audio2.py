# Imports RawAssets/Audio2 (E4 BGM + stingers) into /Game/FinalCut/Audio; BGM waves loop.
import unreal, os
at = unreal.AssetToolsHelpers.get_asset_tools(); EAL = unreal.EditorAssetLibrary
src = r'C:/Dev/UnrealItchJam/RawAssets/Audio2'
tasks = []
for f in sorted(os.listdir(src)):
    if f.endswith('.wav') and not EAL.does_asset_exist('/Game/FinalCut/Audio/' + f[:-4]):
        t = unreal.AssetImportTask(); t.filename = os.path.join(src, f); t.destination_path = '/Game/FinalCut/Audio'
        t.automated = True; t.replace_existing = True; t.save = True; tasks.append(t)
if tasks: at.import_asset_tasks(tasks)
for n in ('bgm_fight', 'bgm_backstage'):
    w = unreal.load_asset('/Game/FinalCut/Audio/' + n)
    w.set_editor_property('looping', True); EAL.save_loaded_asset(w)
print('imported', len(tasks))
