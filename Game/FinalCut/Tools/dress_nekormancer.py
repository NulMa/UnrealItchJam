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
    # Theatre 'flats': set pieces are flattened toward the camera (thin in Y) so they read as painted cut-outs, not 3D props
    a.set_actor_scale3d(unreal.Vector(sx or s, s * FLAT, s))
    c = a.static_mesh_component
    for i in range(c.get_num_materials()): c.set_material(i, mat)
    c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    c.set_editor_property('cast_shadow', False)
    a.set_folder_path('Dressing/Layer_' + layer)
    return a
X0, X1 = -2200, 4200
FLAT = 0.15
THEME = globals().get('THEME', 'neko')   # 'neko' = Lvl_Spike graveyard magic show; 'backstage' = Lvl_Rehearsal
if THEME == 'neko':
    # L0 = Hollow-Knight-style near layer: big black silhouettes right in front of the camera,
    # only their tops/edges enter the frame (bottom corners, hanging from the top); they slide past fast.
    for i, x in enumerate(range(X0 - 400, X1 + 400, 950)):
        pick = ['SM_bare_thorn_bush', 'SM_dead_tree', 'SM_bare_thorn_bush', 'SM_wrought_iron_cemetery_fence', 'SM_twisted_dead_oak'][i % 5]
        s0 = {'SM_bare_thorn_bush': 3.2, 'SM_dead_tree': 1.1, 'SM_wrought_iron_cemetery_fence': 1.6, 'SM_twisted_dead_oak': 0.8}[pick]
        z0 = {'SM_bare_thorn_bush': -230, 'SM_dead_tree': -380, 'SM_wrought_iron_cemetery_fence': -150, 'SM_twisted_dead_oak': -500}[pick]
        put(pick, x + random.uniform(-150, 150), random.uniform(1500, 1700), random.uniform(-30, 30), s0, FG, 'L0', z=z0)
    # L1 near-mid, behind play plane
    for x in range(X0, X1, 220):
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
    for x in range(X0, X1, 600):
        put(random.choice(['SM_bare_thorn_bush', 'SM_dead_tree', 'SM_cemetery_lantern_post']), x + random.uniform(-200, 200), random.uniform(-1500, -1900), random.uniform(0, 360), random.uniform(1.4, 2.2), DARK, 'L2')
    # keep the boss silhouette (x ~ 300..1700) clean: decor only at the sides
    for x in [-1800, -900, 2300, 3200]:
        put('SM_paper_bat_string', x, -900, 0, 2.0, INK, 'L2', z=650 + random.uniform(-60, 120))
    for x in [-1800, 3300]:
        put('SM_porch_cobweb_drape', x, -1300, 0, 2.0, INK, 'L2', z=180)
    # L3 far: houses, big trees, theatre arch
    put('SM_haunted_victorian_house', -1600, -5600, 0, 1.2, DARK, 'L3')
    put('SM_haunted_victorian_house', 3900, -6000, 0, 1.4, DARK, 'L3')
    put('SM_opera_proscenium_arch', 1000, -3200, 0, 2.8, SET, 'L3')
elif THEME == 'madang':
    # MADANG (Lvl_Madang, stage 2): a village courtyard set built on the film stage - straw, sacks, lanterns,
    # villagers' seats; thatched houses / jangseung / bunting are 2D cards (dress_props2d.py THEME='madang').
    for i, x in enumerate(range(X0 - 400, X1 + 400, 900)):
        pick = ['SM_sandbag_wall_section', 'SM_freight_crate_and_sack', 'SM_spirit_lantern', 'SM_sandbag_wall_section', 'SM_folding_camp_chair'][i % 5]
        s0 = {'SM_sandbag_wall_section': 1.7, 'SM_freight_crate_and_sack': 1.8, 'SM_spirit_lantern': 2.4, 'SM_folding_camp_chair': 2.2}[pick]
        z0 = {'SM_sandbag_wall_section': -290, 'SM_freight_crate_and_sack': -200, 'SM_spirit_lantern': -260, 'SM_folding_camp_chair': -260}[pick]
        put(pick, x + random.uniform(-150, 150), random.uniform(1500, 1700), random.uniform(-25, 25), s0, FG, 'L0', z=z0)
    for x in range(X0, X1, 300):
        if 300 < x < 1700: continue   # keep the boss silhouette clean
        pick = random.choice(['SM_freight_crate_and_sack'] * 2 + ['SM_sandbag_wall_section', 'SM_spirit_lantern', 'SM_folding_camp_chair'])
        put(pick, x + random.uniform(-80, 80), random.uniform(-380, -620), random.uniform(-20, 20), {'SM_spirit_lantern': 1.6, 'SM_folding_camp_chair': 1.3}.get(pick, 1.1), SET, 'L1')
    for x in range(X0, X1, 640):
        put('SM_sandbag_wall_section', x, -1250, 0, 1.5, DARK, 'L2')      # low courtyard wall (dol-dam stand-in)
    for x in [-1900, -700, 2500, 3600]:
        put('SM_spirit_lantern', x, -900, 0, 1.4, INK, 'L2', z=640 + random.uniform(-60, 100))
    put('SM_scaffold_camera_platform', -1500, -1800, 10, 1.3, DARK, 'L2')   # it is still a film shoot
    put('SM_floodlight_mast', 3700, -1800, -10, 1.3, DARK, 'L2')
    put('SM_opera_proscenium_arch', 1000, -3200, 0, 2.8, SET, 'L3')
else:
    # BACKSTAGE (Lvl_Rehearsal): the reverse side of the show - rigging, flats seen from behind, crates, costume racks.
    # Bridges stage 1 (magic show trunks/cat props) and stage 2 (talchum masks, paper lanterns).
    for i, x in enumerate(range(X0 - 400, X1 + 400, 900)):
        pick = ['SM_scaffolding_section', 'SM_sandbag_wall_section', 'SM_signal_cable_drum', 'SM_rustic_wooden_ladder', 'SM_floodlight_mast'][i % 5]
        s0 = {'SM_scaffolding_section': 1.4, 'SM_sandbag_wall_section': 1.6, 'SM_signal_cable_drum': 2.2, 'SM_rustic_wooden_ladder': 1.8, 'SM_floodlight_mast': 1.3}[pick]
        z0 = {'SM_scaffolding_section': -420, 'SM_sandbag_wall_section': -290, 'SM_signal_cable_drum': -160, 'SM_rustic_wooden_ladder': -380, 'SM_floodlight_mast': -520}[pick]
        put(pick, x + random.uniform(-150, 150), random.uniform(1500, 1700), random.uniform(-25, 25), s0, FG, 'L0', z=z0)
    for x in range(X0, X1, 260):
        pick = random.choice(['SM_freight_crate_and_sack'] * 3 + ['SM_folding_camp_chair', 'SM_vintage_microphone_stand', 'SM_signal_cable_drum', 'SM_spirit_lantern', 'SM_coffin_prop', 'SM_arched_black_cat'])
        s = {'SM_arched_black_cat': 3.0, 'SM_spirit_lantern': 1.6, 'SM_vintage_microphone_stand': 1.4, 'SM_folding_camp_chair': 1.4}.get(pick, 1.2)
        put(pick, x + random.uniform(-80, 80), random.uniform(-380, -620), random.uniform(-20, 20), s, INK if pick in ('SM_coffin_prop', 'SM_signal_cable_drum') else SET, 'L1')
    for x in range(X0, X1, 700):
        put(random.choice(['SM_plywood_yard_silhouette', 'SM_plywood_yard_silhouette', 'SM_scaffolding_section']), x + random.uniform(-120, 120), -1250, 180, 1.6, DARK, 'L2')
    for x in [-1700, 1100, 3500]:
        put('SM_scaffold_camera_platform', x, -1750, random.uniform(-10, 10), 1.3, SET, 'L2')
    for x in [-1500, 600, 2700]:
        put('SM_spirit_lantern', x, -900, 0, 1.4, INK, 'L2', z=620 + random.uniform(-60, 100))
    for x in [-2000, 3600]:
        put('SM_rustic_wooden_ladder', x, -1300, 0, 2.2, DARK, 'L2')
    put('SM_opera_proscenium_arch', 1000, -3200, 180, 2.8, DARK, 'L3')   # the arch seen from behind
    put('SM_proscenium_curtain_bay', -800, -2600, 0, 2.4, DARK, 'L3'); put('SM_proscenium_curtain_bay', 2800, -2600, 0, 2.4, DARK, 'L3')
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
print('dressed')

# --- stage front: shallow floor + black stage apron so the bottom of the frame is a dark silhouette, not empty floor ---
for a in eas.get_all_level_actors():
    if a.get_actor_label() == 'Floor':
        a.set_actor_scale3d(unreal.Vector(200, 4.5, 1))      # floor only +-225 cm deep around the play plane
cube = unreal.load_asset('/Engine/BasicShapes/Cube')
apron = eas.spawn_actor_from_object(cube, unreal.Vector(1000, 1200, -505), unreal.Rotator(0, 0, 0))
apron.set_actor_scale3d(unreal.Vector(220, 18, 10))           # 22000 x 1800 x 1000 cm, top at z = -5
apron.static_mesh_component.set_material(0, FG)
apron.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
apron.set_folder_path('Dressing/Layer_L0')
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()

# --- upper stage ("flies"): curtain borders, battens with lamps, rigging — fills the top of the wide default framing ---
# Continuous borders that always run past the top edge of the frame (never a visible cut-off)
for x in range(X0 - 2400, X1 + 2400, 1100):
    put('SM_proscenium_curtain_bay', x, 1500, 0, 2.8, FG, 'L0', z=720)               # near black valance, top of frame
for x in range(X0 - 1800, X1 + 1800, 560):
    put('SM_proscenium_curtain_bay', x, -500, 0, 1.4, DARK, 'L2', z=900)             # first border, hangs into the frame top
    put('SM_proscenium_curtain_bay', x + 280, -2300, 0, 2.0, DARK, 'L3', z=1000)     # second border
for x in range(X0, X1, 1100):
    put('SM_scaffolding_section', x, -2600, 0, 1.4, DARK, 'L3', z=1500)               # catwalk truss
# tall back wall so nothing reads as empty sky
for x in range(X0 - 600, X1 + 600, 560):
    put('SM_proscenium_curtain_bay', x, -5200, 0, 3.0, DARK, 'L3', z=0)
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()

# Arena ends: black walls through every depth beyond the playable bounds (X -2400 / 4600)
cube = unreal.load_asset('/Engine/BasicShapes/Cube')
for cx in (-2400 - 1500, 4600 + 1500):
    wall = eas.spawn_actor_from_object(cube, unreal.Vector(cx, -2000, 1000), unreal.Rotator(0, 0, 0))
    wall.set_actor_scale3d(unreal.Vector(30, 80, 40))
    wall.static_mesh_component.set_material(0, FG)
    wall.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    wall.set_folder_path('Dressing/Layer_L0')
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()

# Invisible pawn blockers at the arena bounds (player can't walk past the black end walls)
for bx in (-2400 - 50, 4600 + 50):
    b = eas.spawn_actor_from_object(cube, unreal.Vector(bx, 0, 1000), unreal.Rotator(0, 0, 0))
    b.set_actor_scale3d(unreal.Vector(1, 10, 40))
    c = b.static_mesh_component
    c.set_collision_profile_name('BlockAllDynamic')
    c.set_collision_response_to_channel(unreal.CollisionChannel.ECC_VISIBILITY, unreal.CollisionResponseType.ECR_IGNORE)
    b.set_actor_hidden_in_game(True)
    b.set_folder_path('Dressing/Layer_L0')
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
