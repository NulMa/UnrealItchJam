"""H7: three different PLACES (docs/FEEDBACK.md 11/13), built only from sourced assets (Kenney CC0 + Meshy props,
imported by import_places.py) re-skinned with the project's toon materials so the ink-outline look stays coherent.
  THEME='office'  -> Lvl_Rehearsal : pre-shoot production office / waiting room (walls, windows, desks, sofa, racks)
  THEME='theatre' -> Lvl_Spike     : the existing on-stage graveyard set + an auditorium in front (seat rows,
                                     orchestra pit stands, footlights, side balconies). Spotlights stay here only.
  THEME='madang'  -> Lvl_Madang    : Joseon outdoor backlot - sky, hills, pines, hanok gate, fences, jangseung, buk.
Coordinates: play plane Y=0, camera at Y=+4000 looking -Y (FOV 32), floor top z=0. Background = negative Y.
Re-runnable: clears Dressing/Places (and, for office/madang, the old theatre-shell layers).
Run: set THEME then exec this file in the editor with the right map loaded (see run_places in the report)."""
import unreal, random
random.seed(7)
THEME = globals().get('THEME', 'office')
EAL = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
def M(n): return unreal.load_asset('/Game/FinalCut/Materials/' + n)
SET, DARK, INK, FG = M('MI_Toon_Set'), M('MI_Toon_Dark'), M('MI_Toon_Ink'), M('MI_Toon_Foreground')

def toon(name, rgb, parent='M_Toon', shadow=None):
    """Tinted toon material instance (same light/shadow setup as MI_Toon_Set)."""
    p = '/Game/FinalCut/Materials/' + name
    x = unreal.load_asset(p) or at.create_asset(name, '/Game/FinalCut/Materials', unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    x.set_editor_property('parent', M(parent))
    MEL.set_material_instance_vector_parameter_value(x, 'Color', unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1))
    if parent == 'M_Toon':
        MEL.set_material_instance_vector_parameter_value(x, 'LightDir', unreal.LinearColor(-0.4, 0.5, 0.75, 0))
        MEL.set_material_instance_scalar_parameter_value(x, 'ShadowTone', 0.6 if shadow is None else shadow)
        MEL.set_material_instance_scalar_parameter_value(x, 'ColorKeep', 0.5)
    EAL.save_loaded_asset(x); return x

def pp_grade(name, hi=0.5, sat=0.35, band_near=0.30, band_far=0.16, band_mix=0.35, tint=(1.0, 0.95, 0.82)):
    p = '/Game/FinalCut/Materials/' + name
    x = unreal.load_asset(p) or at.create_asset(name, '/Game/FinalCut/Materials', unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    x.set_editor_property('parent', M('PP_InkOutline'))
    for k, v in (('HiTone', hi), ('Saturation', sat), ('BandNear', band_near), ('BandFar', band_far), ('BandMix', band_mix)):
        MEL.set_material_instance_scalar_parameter_value(x, k, v)
    MEL.set_material_instance_vector_parameter_value(x, 'Tint', unreal.LinearColor(tint[0], tint[1], tint[2], 1))
    EAL.save_loaded_asset(x)
    for a in eas.get_all_level_actors():
        if isinstance(a, unreal.PostProcessVolume):
            st = a.get_editor_property('settings'); wb = st.weighted_blendables
            arr = [unreal.WeightedBlendable(1.0, x)]
            wb.array = arr; st.weighted_blendables = wb; a.set_editor_property('settings', st)
    return x

def clear(prefixes):
    for a in eas.get_all_level_actors():
        f = str(a.get_folder_path())
        if any(f.startswith(p) for p in prefixes): eas.destroy_actor(a)

PH = {'wall_clock': 'wall_clock/wall_clock_1k/StaticMeshes/wall_clock',
      'wall_lamp': 'industrial_wall_lamp/industrial_wall_lamp_1k/StaticMeshes/industrial_wall_lamp_1k',
      'chalkboard': 'standing_chalkboard_01/standing_chalkboard_01_1k/StaticMeshes/standing_chalkboard_01_1k',
      'metal_rack': 'worn_metal_rack/worn_metal_rack_1k/StaticMeshes/worn_metal_rack_1k',
      'tea_table': 'chinese_tea_table/chinese_tea_table_1k/StaticMeshes/chinese_tea_table_1k',
      'stool': 'chinese_stool/chinese_stool_1k/StaticMeshes/chinese_stool_1k',
      'lantern': 'wooden_lantern_01/wooden_lantern_01_1k/StaticMeshes/wooden_lantern_01'}
def mesh(n):
    if n.startswith('ph:'): return unreal.load_asset('/Game/FinalCut/Props/Places/PolyHaven/' + PH[n[3:]]), 1.0   # Poly Haven glTF, real cm
    if n.startswith('meshy:'): return unreal.load_asset('/Game/FinalCut/Props/Places/Meshy/SM_meshy_' + n[6:]), 0.01
    return unreal.load_asset('/Game/FinalCut/Props/Places/Kenney/SM_k_' + n), 1.0

def put(n, x, y, z=0.0, s=1.0, mat=SET, layer='L1', yaw=0.0, flat=0.35, sx=None, sz=None, top=None):
    """Spawn a sourced mesh as a toon 'flat' (thin in Y so it reads as a painted cut-out).
    top: place it so its top sits at this z (foreground props must stay under the stage-lip line on screen,
    i.e. top <= 360 - 0.0975 * (4000 - y), or they cover the fighters' feet)."""
    m, k = mesh(n)
    if m is None: unreal.log_warning('missing mesh ' + n); return None
    if top is not None:
        b = m.get_bounding_box(); z = top - (b.max.z - b.min.z) * (sz or s) * k
    a = eas.spawn_actor_from_object(m, unreal.Vector(x, y, z), unreal.Rotator(0, yaw, 0))
    a.set_actor_scale3d(unreal.Vector((sx or s) * k, s * k * flat, (sz or s) * k))
    c = a.static_mesh_component
    for i in range(c.get_num_materials()): c.set_material(i, mat)
    c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION); c.set_editor_property('cast_shadow', False)
    a.set_folder_path('Dressing/Places/' + layer); return a

cube = unreal.load_asset('/Engine/BasicShapes/Cube')
def block(cx, cy, cz, ex, ey, ez, mat, layer='Base'):
    """Plain box (cube primitive, extents in cm) - floors, ceilings, sky; no art."""
    a = eas.spawn_actor_from_object(cube, unreal.Vector(cx, cy, cz), unreal.Rotator(0, 0, 0))
    a.set_actor_scale3d(unreal.Vector(ex / 100.0, ey / 100.0, ez / 100.0))
    c = a.static_mesh_component; c.set_material(0, mat)
    c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION); c.set_editor_property('cast_shadow', False)
    a.set_folder_path('Dressing/Places/' + layer); return a

def arena_base():
    """Stage apron, black end walls and invisible pawn blockers (were part of the old theatre-shell layer L0)."""
    block(1000, 1200, -505, 22000, 1800, 1000, FG)
    for cx in (-2400 - 1500, 4600 + 1500):
        block(cx, -2000, 1000, 3000, 8000, 4000, FG)
    for bx in (-2400 - 50, 4600 + 50):
        b = eas.spawn_actor_from_object(cube, unreal.Vector(bx, 0, 1000), unreal.Rotator(0, 0, 0))
        b.set_actor_scale3d(unreal.Vector(1, 10, 40))
        c = b.static_mesh_component
        c.set_collision_profile_name('BlockAllDynamic')
        c.set_collision_response_to_channel(unreal.CollisionChannel.ECC_VISIBILITY, unreal.CollisionResponseType.ECR_IGNORE)
        b.set_actor_hidden_in_game(True); b.set_folder_path('Dressing/Places/Base')

def drop_cards(mat_names):
    for a in eas.get_all_level_actors():
        if not str(a.get_folder_path()).startswith('Dressing/Cards') or not isinstance(a, unreal.StaticMeshActor): continue
        c = a.static_mesh_component
        if any(c.get_material(i) and c.get_material(i).get_name() in mat_names for i in range(c.get_num_materials())):
            eas.destroy_actor(a)

X0, X1 = -2200, 4400
clear(['Dressing/Places'])

if THEME == 'office':
    clear(['Dressing/Layer', 'Dressing/Studio', 'Dressing/Meshy', 'Dressing/Crew'])
    drop_cards(['MI_Card_Bulb', 'MI_Card_MaskRack'])          # ghost light / mask rack were backstage props
    WALL = toon('MI_Toon_OfficeWall', (0.45, 0.62, 0.55)); WOOD = toon('MI_Toon_Wood', (0.90, 0.70, 0.50))
    PANEL = toon('MI_Toon_Panel', (0.62, 0.45, 0.32)); FLOOR = toon('MI_Toon_OfficeFloor', (0.70, 0.62, 0.52))
    CEIL = toon('MI_Toon_Ceiling', (0.40, 0.40, 0.40), shadow=0.8)
    GREEN = toon('MI_Toon_Plant', (0.55, 0.72, 0.52)); RED = toon('MI_Toon_Red', (0.85, 0.42, 0.36))
    DAY = toon('MI_Sky_Office', (1.0, 1.0, 0.95), parent='M_SolidUnlit')
    pp_grade('MI_PP_Office', hi=0.56, sat=0.90, band_near=0.16, band_far=0.36, band_mix=0.45, tint=(1.0, 0.93, 0.80))  # 11/13 contrast pass (white ink must read on it)
    arena_base()
    WY = -1350                                                # back wall plane
    F = 0.5                                                   # Kenney furniture scale (x2.5 real size: the hero is a giant pencil)
    block(1000, (WY - 225) / 2.0, -50, 22000, abs(WY) - 225 + 60, 100, FLOOR)       # floor from the play strip to the wall
    block(1000, (WY + 1700) / 2.0, 900, 22000, 1700 - WY, 40, CEIL, 'L0')            # ceiling over the whole room
    # back wall: Kenney wall / window / door modules + a wood wainscot band; daylight behind the windows
    pat = ['wall', 'wallWindow', 'wallWindow', 'wall', 'wallDoorway', 'wall', 'wallWindow', 'wallWindow']
    for i, x in enumerate(range(X0 - 2400, X1 + 2400, 800)):
        put(pat[i % len(pat)], x, WY, 0, 0.8, WALL, 'L3', flat=1.0, sz=0.70)
        if pat[i % len(pat)] == 'wall': put(random.choice(['ph:wall_clock', 'ph:wall_lamp']), x + 400, WY + 40, 600, 2.5, DARK, 'L3', flat=0.5)
    block(1000, WY + 40, 110, 22000, 20, 220, PANEL, 'L3')                         # wainscot
    block(1000, WY - 500, 700, 22000, 100, 2200, DAY, 'L3')
    # against the wall: shelves, cabinets, racks, plants, TV
    wall_items = [('bookcaseClosedWide', F, WOOD), ('pottedPlant', F, GREEN), ('sideTableDrawers', F, WOOD),
                  ('meshy:costume_rack', 2.2, RED), ('bookcaseOpen', F, WOOD), ('coatRackStanding', F, WOOD),
                  ('meshy:vanity_mirror', 2.4, SET), ('speaker', F, DARK)]
    for i, x in enumerate(range(X0 - 300, X1 + 300, 640)):
        n, sc, m = wall_items[i % len(wall_items)]
        put(n, x + random.uniform(-60, 60), WY + 180, 0, sc, m, 'L2')
        if n == 'sideTableDrawers': put('televisionVintage', x, WY + 180, F * 384, F, DARK, 'L2')
    # mid room: desks with screens / radios / the clapperboard, the sofa corner, the director's chair
    top = F * 384
    for x in (-1900, -300, 2400, 3800):
        put('desk', x, -650, 0, F, WOOD, 'L1')
        put('chairDesk', x + 60, -420, 0, F, DARK, 'L1', yaw=180)
        put(random.choice(['computerScreen', 'radio', 'lampSquareTable']), x - 80, -700, top, F, SET, 'L1')
        put('books', x + 110, -700, top, F, RED, 'L1')
    put('meshy:clapperboard', -300 + 120, -640, top, 2.6, INK, 'L1')
    put('loungeSofa', 1000, -800, 0, F, RED, 'L1'); put('tableCoffee', 1000, -480, 0, F, WOOD, 'L1')
    put('meshy:directors_chair', 1850, -560, 0, 2.3, WOOD, 'L1')
    put('ph:chalkboard', 2900, -900, 0, 2.4, DARK, 'L2'); put('ph:metal_rack', -1100, -1000, 0, 2.4, DARK, 'L2')
    put('cardboardBoxOpen', 400, -420, 0, F, SET, 'L1'); put('cardboardBoxClosed', 3150, -420, 0, F, SET, 'L1')
    # ceiling lamps
    for x in range(X0, X1 + 1, 900):
        put('lampSquareCeiling', x, -500, 900 - 0.8 * 230, 0.8, SET, 'L2')
    # foreground band (bottom of frame): boxes and plants only - clean silhouettes, under the stage-lip line
    fg = [('cardboardBoxClosed', 1.0), ('pottedPlant', 0.6), ('cardboardBoxOpen', 1.0), ('plantSmall1', 2.0), ('trashcan', 0.9)]
    for i, x in enumerate(range(X0 - 400, X1 + 400, 760)):
        n, sc = fg[i % len(fg)]; y = random.uniform(1500, 1700)
        put(n, x + random.uniform(-150, 150), y, 0, sc, FG, 'L0', yaw=random.uniform(-15, 15), top=360 - 0.0975 * (4000 - y) - 15)

elif THEME == 'theatre':
    # replace the graveyard silhouettes in front of the stage with the auditorium (stage set itself unchanged)
    for a in eas.get_all_level_actors():
        if str(a.get_folder_path()) != 'Dressing/Layer_L0' or not isinstance(a, unreal.StaticMeshActor): continue
        sm = a.static_mesh_component.static_mesh
        if sm and sm.get_name() in ('SM_bare_thorn_bush', 'SM_dead_tree', 'SM_wrought_iron_cemetery_fence', 'SM_twisted_dead_oak'):
            eas.destroy_actor(a)
    drop_cards(['MI_Card_Audience'])                              # the 2D audience strip is replaced by real seat rows
    SEAT = toon('MI_Toon_Seat', (0.30, 0.10, 0.10), shadow=0.9)
    for row, (y, sc) in enumerate(((1250, 1.5), (1550, 1.7), (1850, 1.9))):
        for x in range(X0 - 1600 + row * 120, X1 + 1600, 275 if row == 0 else 300):
            put('meshy:theatre_seat_row', x, y, 0, sc, SEAT if row == 0 else FG, 'L0', flat=0.6, top=360 - 0.0975 * (4000 - y) - 10)
    for x in range(X0 - 400, X1 + 400, 210):                      # footlights along the stage lip (top just under the floor line)
        put('meshy:footlight_row', x, 240, 0, 1.0, INK, 'L0', flat=0.6, sx=2.0, top=-4)
    for x in (X0 - 300, 900, 2500, X1 + 200):                     # orchestra pit stands peeking over the lip
        put('meshy:music_stand', x + random.uniform(-80, 80), 700, 0, 1.3, FG, 'L0', yaw=random.uniform(-20, 20), top=30)
    for x in (X0 + 150, X1 - 150):                                # side boxes (balconies), inside the black end walls
        put('meshy:balcony_rail', x, 900, 620, 1.6, FG, 'L0', flat=0.6)

elif THEME == 'madang':
    clear(['Dressing/Layer', 'Dressing/Studio', 'Dressing/Meshy'])
    drop_cards(['MI_Card_Bulb', 'MI_Card_Jangseung'])           # 3D jangseung now; no ghost light outdoors
    SKY = unreal.load_asset('/Game/FinalCut/Materials/MI_Sky_Madang') or at.create_asset('MI_Sky_Madang', '/Game/FinalCut/Materials', unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    SKY.set_editor_property('parent', M('M_SolidUnlit'))
    MEL.set_material_instance_vector_parameter_value(SKY, 'Color', unreal.LinearColor(0.80, 0.86, 0.90, 1)); EAL.save_loaded_asset(SKY)
    FAR = toon('MI_Toon_FarHill', (0.62, 0.70, 0.78), shadow=0.85); PINE = toon('MI_Toon_Pine', (0.42, 0.60, 0.44))
    GRASS = toon('MI_Toon_Grass', (0.62, 0.70, 0.50)); WOOD = toon('MI_Toon_Wood', (0.90, 0.70, 0.50))
    STRAW = toon('MI_Toon_Straw', (0.96, 0.84, 0.58)); STONE = toon('MI_Toon_Stone', (0.78, 0.76, 0.72))
    RED = toon('MI_Toon_Red', (0.85, 0.42, 0.36))
    pp_grade('MI_PP_Madang', hi=0.56, sat=0.90, band_near=0.22, band_far=0.44, band_mix=0.45, tint=(1.0, 0.90, 0.74))  # 11/13: was too light, white boss lines vanished
    arena_base()
    block(1000, -9000, 2500, 40000, 100, 9000, SKY, 'L3')                      # open sky
    block(1000, -4615, -50, 40000, 8770, 100, GRASS)                          # ground behind the yard
    # far: hill ridge + pine line
    for i, x in enumerate(range(X0 - 6000, X1 + 6000, 1500)):
        put('cliff_large_rock', x, -7000 + random.uniform(-300, 300), -200, random.uniform(16, 24), FAR, 'L3', flat=0.3, sz=random.uniform(9, 14))
    for x in range(X0 - 3000, X1 + 3000, 420):
        put(random.choice(['tree_pineRoundA', 'tree_pineRoundC', 'tree_pineTallA', 'tree_pineDefaultA']), x + random.uniform(-150, 150), random.uniform(-4300, -3800), 0, random.uniform(9, 13), PINE, 'L3', flat=0.5)
    # mid: village edge - plank fences, the hanok gate, round trees, a big pine
    for x in range(X0 - 1200, X1 + 1200, 300):
        if -850 < x < -50: continue                                             # gate gap
        put('fence_planks', x, -1500, 0, 3.0, WOOD, 'L2', flat=1.0, sz=4.0)
    put('meshy:hanok_gate', -450, -1550, 0, 1.6, WOOD, 'L2', flat=0.4)
    for x in (-2400, 300, 2100, 3900):
        put(random.choice(['tree_oak', 'tree_detailed']), x + random.uniform(-150, 150), -2100, 0, random.uniform(7, 9), PINE, 'L2', flat=0.5)
    put('tree_pineRoundA', 3300, -1800, 0, 11, PINE, 'L2', flat=0.5)
    # near: jangseung pair at the entrance, buk drum, straw mats, logs, rocks, grass (boss lane x 300..1700 kept clear)
    put('meshy:jangseung_v2', -800, -600, 0, 1.3, WOOD, 'L1')
    put('meshy:jangseung_v2', -520, -650, 0, 1.2, WOOD, 'L1', yaw=8)
    put('meshy:buk_drum', 2100, -520, 0, 1.4, RED, 'L1')
    put('ph:tea_table', 2550, -650, 0, 2.4, WOOD, 'L1'); put('ph:stool', 2850, -600, 0, 2.4, WOOD, 'L1')
    put('meshy:straw_mat_roll', 3300, -420, 0, 1.6, STRAW, 'L1')
    put('meshy:straw_mat_roll', -150, -450, 0, 1.4, STRAW, 'L1', yaw=12)
    put('ph:lantern', -1200, -700, 0, 4.0, WOOD, 'L1'); put('ph:lantern', 2350, -900, 0, 4.0, WOOD, 'L1')
    put('log_stack', 3900, -600, 0, 3.0, WOOD, 'L1')
    for x in range(X0, X1, 260):
        if -900 < x < 3000: continue                                            # key props + boss lane
        put(random.choice(['grass_large', 'plant_bush', 'rock_largeA', 'grass_large', 'flower_redA']), x + random.uniform(-90, 90), random.uniform(-350, -800), 0, random.uniform(2.5, 4.0), random.choice([GRASS, GRASS, STONE]), 'L1', flat=0.6)
    # foreground silhouettes: grass clumps, rocks, low pine branches at the arena edges only
    for i, x in enumerate(range(X0 - 400, X1 + 400, 700)):
        n, sc = [('grass_large', 6), ('rock_tallA', 2.0), ('plant_bushLarge', 6), ('grass_large', 7), ('rock_largeC', 4)][i % 5]
        y = random.uniform(1500, 1700)
        put(n, x + random.uniform(-150, 150), y, 0, sc, FG, 'L0', flat=0.6, top=360 - 0.0975 * (4000 - y) - 15)
    # 11/13: the code-drawn cards (thatched houses, obangsaek bunting, cheongsachorong) -> Meshy 3D props (no-self-made-art).
    # Appended after every random draw above so the reviewed layout stays identical (seeded).
    drop_cards(['MI_Card_Thatch', 'MI_Card_Bunting', 'MI_Card_Lantern'])
    CHOGA = toon('MI_Toon_Choga', (0.92, 0.80, 0.58))
    for x, sc in ((-1550, 1.2), (1200, 1.3), (3000, 1.2)):                   # thatched cottages just behind the fence, in front of the trees
        put('meshy:choga_v2', x, -1850, 0, sc, CHOGA, 'L2', flat=0.45)
    OBANG = [toon('MI_Toon_Obang' + n, c) for n, c in (('Blue', (0.30, 0.45, 0.85)), ('Red', (0.88, 0.30, 0.26)),
             ('Yellow', (0.96, 0.82, 0.32)), ('White', (0.96, 0.94, 0.88)), ('Black', (0.20, 0.18, 0.17)))]
    for i, x in enumerate(range(-2400, 4800, 1500)):                         # five-colour pennant strings across the yard
        put('meshy:obangsaek_flags', x, -1000 - 80 * (i % 2), 700 + 90 * (i % 2), 1.6, OBANG[i % 5], 'L2', flat=1.0, sx=3.6)
    LBLUE = toon('MI_Toon_ChorongBlue', (0.32, 0.45, 0.82)); LRED = toon('MI_Toon_ChorongRed', (0.88, 0.32, 0.30))
    for i, x in enumerate((-1300, -200, 2500, 3700)):                        # cheongsachorong, kept out of the boss lane
        put('meshy:chorong', x, -950, 480 + random.uniform(-30, 30), 2.2, LRED if i % 2 else LBLUE, 'L2', flat=0.6)

unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
'dressed places ' + THEME
