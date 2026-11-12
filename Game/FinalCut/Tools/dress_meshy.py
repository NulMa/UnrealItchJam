# Imports the Meshy text-to-3D props (RawAssets/Meshy/*/SM_meshy_*.fbx) and places them per map theme as toon "flats".
# THEME: 'neko' (Lvl_Spike) / 'backstage' (Lvl_Rehearsal) / 'madang' (Lvl_Madang). Re-runnable (clears Dressing/Meshy).
import unreal, os, random
random.seed(31)
THEME = globals().get('THEME', 'neko')
EAL = unreal.EditorAssetLibrary; at = unreal.AssetToolsHelpers.get_asset_tools()
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for n in ('tophat', 'trunk', 'lantern'):
    dst = '/Game/FinalCut/Props/Meshy'
    if EAL.does_asset_exist('%s/SM_meshy_%s' % (dst, n)): continue
    t = unreal.AssetImportTask(); t.filename = r'C:/Dev/UnrealItchJam/RawAssets/Meshy/%s/SM_meshy_%s.fbx' % (n, n)
    t.destination_path = dst; t.automated = True; t.replace_existing = True; t.save = True
    o = unreal.FbxImportUI(); o.import_materials = False; o.import_textures = False; o.import_as_skeletal = False
    o.static_mesh_import_data.combine_meshes = True; o.static_mesh_import_data.auto_generate_collision = False
    t.options = o; at.import_asset_tasks([t])
def M(n): return unreal.load_asset('/Game/FinalCut/Materials/' + n)
SET, DARK, INK, FG = M('MI_Toon_Set'), M('MI_Toon_Dark'), M('MI_Toon_Ink'), M('MI_Toon_Foreground')
for a in eas.get_all_level_actors():
    if str(a.get_folder_path()).startswith('Dressing/Meshy'): eas.destroy_actor(a)
def put(n, x, y, z=0.0, s=1.0, yaw=0.0, mat=SET, flat=0.35):
    m = unreal.load_asset('/Game/FinalCut/Props/Meshy/SM_meshy_' + n)
    a = eas.spawn_actor_from_object(m, unreal.Vector(x, y, z), unreal.Rotator(0, yaw, 0))
    s *= 0.01   # Blender FBX export lands at 100x in UE (meters->cm applied twice); compensate here
    a.set_actor_scale3d(unreal.Vector(s, s * flat, s))
    c = a.static_mesh_component
    for i in range(c.get_num_materials()): c.set_material(i, mat)
    c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION); c.set_editor_property('cast_shadow', False)
    a.set_folder_path('Dressing/Meshy'); return a
if THEME in ('neko', 'backstage'):
    # the magician's kit: trunks with a top hat on the lid, behind the play plane
    for x, hat in ((-1500, True), (2900, False)) if THEME == 'neko' else ((-600, True), (1900, True), (3400, False)):
        put('trunk', x, -470, 0, 2.6, random.uniform(-12, 12), INK if THEME == 'neko' else SET)
        if hat: put('tophat', x + 20, -470, 2.6 * 49 - 6, 2.6, random.uniform(-20, 20), INK)
elif THEME == 'madang':
    for x in (-1300, 300, 1900, 3500):
        put('lantern', x + random.uniform(-80, 80), -700, 520 + random.uniform(-40, 60), 2.2, 0, SET)
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
print('meshy dressed', THEME)
