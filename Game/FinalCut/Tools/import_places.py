"""H7: import the sourced CC0/Meshy props used by dress_places.py (stage 0 office, stage 1 theatre, stage 2 Joseon madang).
Kenney (CC0) FBX -> /Game/FinalCut/Props/Places/Kenney, Meshy FBX -> /Game/FinalCut/Props/Places/Meshy.
Materials are not imported: every prop is re-skinned with the project's toon materials at placement time.
Re-runnable: skips meshes that already exist. Run in the editor via Tools/umcp.py py Tools/import_places.py"""
import unreal, os
at = unreal.AssetToolsHelpers.get_asset_tools()
K = r'C:/Dev/UnrealItchJam/RawAssets/External/Kenney/'
FUR = ['desk', 'deskCorner', 'chairDesk', 'chair', 'loungeSofa', 'loungeChair', 'bookcaseClosedWide', 'bookcaseOpen',
       'coatRackStanding', 'lampRoundFloor', 'lampSquareCeiling', 'televisionVintage', 'radio', 'computerScreen',
       'cardboardBoxClosed', 'cardboardBoxOpen', 'pottedPlant', 'plantSmall1', 'sideTableDrawers', 'tableCoffee',
       'wall', 'wallWindow', 'wallDoorway', 'trashcan', 'ceilingFan', 'books', 'speaker', 'stoolBar', 'lampSquareTable']
NAT = ['tree_pineRoundA', 'tree_pineRoundC', 'tree_pineTallA', 'tree_pineDefaultA', 'tree_detailed', 'tree_oak',
       'tree_simple', 'rock_largeA', 'rock_largeC', 'rock_tallA', 'rock_tallE', 'cliff_large_rock', 'cliff_block_rock',
       'fence_planks', 'fence_simple', 'log_stack', 'log', 'grass_large', 'plant_bushLarge', 'plant_bush',
       'flower_redA', 'stone_largeA', 'campfire_logs']
MESHY = ['clapperboard', 'directors_chair', 'costume_rack', 'vanity_mirror', 'theatre_seat_row', 'balcony_rail',
         'footlight_row', 'music_stand', 'buk_drum', 'hanok_gate', 'jangseung_v2', 'straw_mat_roll',
         'choga_v2', 'obangsaek_flags', 'chorong']   # 11/13: replace code-drawn madang cards
jobs = [(K + 'furniture-kit/x/Models/FBX format/%s.fbx' % n, '/Game/FinalCut/Props/Places/Kenney', 'SM_k_' + n) for n in FUR]
jobs += [(K + 'nature-kit/x/Models/FBX format/%s.fbx' % n, '/Game/FinalCut/Props/Places/Kenney', 'SM_k_' + n) for n in NAT]
jobs += [(r'C:/Dev/UnrealItchJam/RawAssets/Meshy/%s/SM_meshy_%s.fbx' % (n, n), '/Game/FinalCut/Props/Places/Meshy', 'SM_meshy_' + n) for n in MESHY]
tasks, missing = [], []
for f, dst, name in jobs:
    if not os.path.exists(f): missing.append(f); continue
    if unreal.load_asset('%s/%s' % (dst, name)) is not None: continue
    t = unreal.AssetImportTask(); t.filename = f; t.destination_path = dst; t.destination_name = name
    t.automated = True; t.replace_existing = True; t.save = True
    o = unreal.FbxImportUI(); o.import_materials = False; o.import_textures = False; o.import_as_skeletal = False
    o.static_mesh_import_data.combine_meshes = True; o.static_mesh_import_data.auto_generate_collision = False
    t.options = o; tasks.append(t)
if tasks: at.import_asset_tasks(tasks)
rep = []
for f, dst, name in jobs:
    m = unreal.load_asset('%s/%s' % (dst, name))
    if m is None: rep.append('FAIL ' + name); continue
    b = m.get_bounding_box(); e = b.max - b.min
    rep.append('%s %.0fx%.0fx%.0f z0=%.0f' % (name, e.x, e.y, e.z, b.min.z))
str(missing) + '\n' + '\n'.join(rep)
