# Imports Malttugi sprite sheets (+ _Fill) into /Game/AniDoodle/Sprites with pixel-art settings, and the Korean percussion/BGM.
import unreal, os, glob
at = unreal.AssetToolsHelpers.get_asset_tools(); EAL = unreal.EditorAssetLibrary
files = [f for f in glob.glob(r'C:/Dev/UnrealItchJam/RawAssets/AniDoodle/Hahoe_*.png') + glob.glob(r'C:/Dev/UnrealItchJam/RawAssets/Fills/Hahoe_*.png')]
tasks = []
for f in files:
    t = unreal.AssetImportTask(); t.filename = f; t.destination_path = '/Game/AniDoodle/Sprites'; t.automated = True; t.replace_existing = True; t.save = False; tasks.append(t)
at.import_asset_tasks(tasks)
n = 0
for t in tasks:
    for p in t.imported_object_paths:
        tex = unreal.load_asset(p)
        tex.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_PIXELS2D)
        tex.set_editor_property('filter', unreal.TextureFilter.TF_NEAREST)
        tex.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        tex.set_editor_property('never_stream', True)
        EAL.save_loaded_asset(tex); n += 1
print('textures', n)
