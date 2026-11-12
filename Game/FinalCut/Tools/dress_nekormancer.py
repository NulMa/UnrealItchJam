# Dresses Lvl_Spike with layered (parallax) Nekormancer graveyard set. Re-runnable: clears Dressing/Layer* first.
import unreal, random
random.seed(11)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
def M(n): return unreal.load_asset('/Game/FinalCut/Materials/' + n)
SET, DARK, INK, FG = M('MI_Toon_Set'), M('MI_Toon_Dark'), M('MI_Toon_Ink'), M('MI_Toon_Foreground')
for a in eas.get_all_level_actors():
    if str(a.get_folder_path()).startswith('Dressing/Layer'): eas.destroy_actor(a)
def put(mesh, x, y, yaw=0.0, s=1.0, mat=SET, layer='L2', z=0.0, sx=None):
    m = unreal.load_asset('/Game/FinalCut/Props/Merged/%s/StaticMeshes/%s' % (mesh, mesh))
    a = eas.spawn_actor_from_object(m, unreal.Vector(x, y, z), unreal.Rotator(0, yaw, 0))
    a.set_actor_scale3d(unreal.Vector(sx or s, s, s))
    c = a.static_mesh_component
    for i in range(c.get_num_materials()): c.set_material(i, mat)
    c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    c.set_editor_property('cast_shadow', False)
    a.set_folder_path('Dressing/Layer_' + layer)
    return a
X0, X1 = -2200, 4200
# L0 foreground (toward camera): low dark silhouettes, never above ~1.2 m
for x in range(X0, X1, 520):
    pick = random.choice(['SM_bare_thorn_bush', 'SM_bare_thorn_bush', 'SM_coffin_prop', 'SM_plywood_yard_silhouette', 'SM_mossy_stone_steps'])
    # sunk low so the front layer only frames the bottom edge and rarely covers the player
    put(pick, x + random.uniform(-120, 120), random.uniform(820, 1050), random.uniform(-25, 25), random.uniform(1.0, 1.3), FG, 'L0', z=-75)
for x in range(X0 + 300, X1, 1300):
    put('SM_crow', x, 900, 90 + random.uniform(-30, 30), 3.0, FG, 'L0', z=-40)
# L1 near-mid, behind play plane
for x in range(X0, X1, 330):
    pick = random.choice(['SM_carved_headstone'] * 3 + ['SM_weeping_stone_angel', 'SM_cemetery_lantern_post', 'SM_bubbling_tripod_cauldron', 'SM_arched_black_cat', 'SM_bare_thorn_bush'])
    s = {'SM_arched_black_cat': 3.5, 'SM_cemetery_lantern_post': 1.3, 'SM_weeping_stone_angel': 1.5}.get(pick, 1.3)
    yaw = 90 if pick == 'SM_arched_black_cat' else random.uniform(-15, 15)
    put(pick, x + random.uniform(-80, 80), random.uniform(-380, -620), yaw, s, INK if 'headstone' in pick or 'angel' in pick else SET, 'L1')
# L2 mid: walls, gate, mausoleums, trees, hanging decor
for x in range(X0, X1, 560):
    put('SM_cemetery_fieldstone_wall_run', x, -1250, 0, 1.4, DARK, 'L2')
put('SM_arched_cemetery_gate', 900, -1260, 0, 1.6, DARK, 'L2')
for x in [-1400, 2400]:
    put('SM_family_mausoleum', x, -1700, random.uniform(-10, 10), 1.3, SET, 'L2')
for x in [-600, 1700, 3400]:
    put('SM_bare_thorn_bush', x, -1150, random.uniform(0, 360), 2.2, DARK, 'L2')
# keep the boss silhouette (x ~ 300..1700) clean: decor only at the sides
for x in [-1800, -900, 2300, 3200]:
    put('SM_paper_bat_string', x, -900, 0, 2.0, INK, 'L2', z=650 + random.uniform(-60, 120))
for x in [-1800, 3300]:
    put('SM_porch_cobweb_drape', x, -1300, 0, 2.0, INK, 'L2', z=180)
# L3 far: houses, big trees, theatre arch
put('SM_haunted_victorian_house', -1600, -5600, 0, 1.2, DARK, 'L3')
put('SM_haunted_victorian_house', 3900, -6000, 0, 1.4, DARK, 'L3')
put('SM_opera_proscenium_arch', 1000, -3200, 0, 2.8, SET, 'L3')
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
print('dressed')
