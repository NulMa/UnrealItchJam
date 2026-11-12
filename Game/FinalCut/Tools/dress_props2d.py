# Imports 2D set-dressing cards (playbill, director note, ticket, audience row) and places them, plus a ghost light.
# Run in editor via MCP: exec(open(r'C:/Dev/UnrealItchJam/Game/FinalCut/Tools/dress_props2d.py').read())
import unreal, os, random
random.seed(21)
at = unreal.AssetToolsHelpers.get_asset_tools(); EAL = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

# 1) textures
src = r'C:/Dev/UnrealItchJam/RawAssets/Props2D'
tasks = []
for f in os.listdir(src):
    if f.endswith('.png') and unreal.load_asset('/Game/FinalCut/Props2D/' + f[:-4]) is None:  # re-import opens the content drawer; skip existing
        t = unreal.AssetImportTask(); t.filename = os.path.join(src, f); t.destination_path = '/Game/FinalCut/Props2D'
        t.automated = True; t.replace_existing = True; t.save = True; tasks.append(t)
if tasks: at.import_asset_tasks(tasks)

# 2) card material: masked, lit-looking via emissive (stays in the graded set, gets ink outline)
mp = '/Game/FinalCut/Materials/M_Card'
if unreal.load_asset(mp) is None:  # does_asset_exist can report False for an existing asset after reimports
    m = at.create_asset('M_Card', '/Game/FinalCut/Materials', unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED)
    m.set_editor_property('two_sided', True)
    tx = MEL.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -500, 0)
    tx.set_editor_property('parameter_name', 'Tex')
    br = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -500, 250)
    br.set_editor_property('parameter_name', 'Bright'); br.set_editor_property('default_value', 0.8)
    mul = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -200, 0)
    MEL.connect_material_expressions(tx, 'RGB', mul, 'A'); MEL.connect_material_expressions(br, '', mul, 'B')
    MEL.connect_material_property(mul, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.connect_material_property(tx, 'A', unreal.MaterialProperty.MP_OPACITY_MASK)
    MEL.recompile_material(m); EAL.save_loaded_asset(m)
base = unreal.load_asset(mp)

def mi(name, tex, bright):
    p = '/Game/FinalCut/Materials/' + name
    x = unreal.load_asset(p) or at.create_asset(name, '/Game/FinalCut/Materials', unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    x.set_editor_property('parent', base)
    MEL.set_material_instance_texture_parameter_value(x, 'Tex', unreal.load_asset('/Game/FinalCut/Props2D/' + tex))
    MEL.set_material_instance_scalar_parameter_value(x, 'Bright', bright)
    EAL.save_loaded_asset(x); return x

M_PB = mi('MI_Card_Playbill', 'T_Playbill', 0.85); M_DN = mi('MI_Card_Note', 'T_DirectorNote', 0.85)
M_TK = mi('MI_Card_Ticket', 'T_Ticket', 0.8); M_AU = mi('MI_Card_Audience', 'T_AudienceRow', 0.0)
M_MR = mi('MI_Card_MaskRack', 'T_MaskRack', 0.8); M_CB = mi('MI_Card_Chalkboard', 'T_Chalkboard', 0.85)
THEME = globals().get('THEME', 'neko')

for a in eas.get_all_level_actors():
    if str(a.get_folder_path()).startswith('Dressing/Cards'): eas.destroy_actor(a)
plane = unreal.load_asset('/Engine/BasicShapes/Plane')
def card(mat, x, y, z, w, h, roll=0.0, pitch=90.0, yaw=0.0, folder='Dressing/Cards'):
    # engine plane is 100x100 in XY; rotate to stand facing the camera (+Y)
    a = eas.spawn_actor_from_object(plane, unreal.Vector(x, y, z), unreal.Rotator(roll=90.0 + roll, pitch=0.0, yaw=yaw))
    a.set_actor_scale3d(unreal.Vector(w / 100.0, h / 100.0, 1))
    c = a.static_mesh_component; c.set_material(0, mat)
    c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION); c.set_editor_property('cast_shadow', False)
    a.set_folder_path(folder); return a

# playbills pasted on the back wall / flats, a director note pinned on a flat, tickets on the floor line
for x in ((-1900, 300, 2600, 4100) if THEME == 'neko' else (3900,) if THEME == 'backstage' else ()):
    card(M_PB, x + random.uniform(-80, 80), -1240, 260 + random.uniform(-20, 30), 160, 240, roll=random.uniform(-6, 6))
card(M_DN, -1500, -600, 210, 150, 120, roll=-4)
card(M_DN, 3300, -600, 240, 150, 120, roll=5)
for x in range(-2100, 4400, 900):
    tk = card(M_TK, x + random.uniform(-200, 200), 120 + random.uniform(-60, 60), 3, 60, 28, roll=random.uniform(-25, 25))
    tk.set_actor_rotation(unreal.Rotator(roll=0, pitch=0, yaw=random.uniform(0, 360)), False)   # lying flat on the floor

if THEME == 'backstage':
    card(M_CB, -1250, -560, 230, 300, 200, roll=2)            # call sheet: Sc.1 magic show, Sc.2 talchum
    for x in (700, 2500):
        card(M_MR, x, -600, 200, 420, 210, roll=random.uniform(-2, 2))   # talchum masks waiting for stage 2

if THEME == 'madang':
    M_JS = mi('MI_Card_Jangseung', 'T_Jangseung', 0.8); M_TH = mi('MI_Card_Thatch', 'T_ThatchHouse', 0.75)
    M_BN = mi('MI_Card_Bunting', 'T_Bunting', 0.85); M_CL = mi('MI_Card_Lantern', 'T_Cheongsachorong', 0.9)
    for x in (-1700, 3300):
        card(M_JS, x, -520, 210, 210, 420)                       # village guardians flank the madang
    for x, y, w in ((-2200, -1700, 1500), (-500, -1900, 1700), (2600, -1750, 1600), (4300, -1900, 1500)):
        card(M_TH, x, y, w * 0.25 - 40, w, w * 0.5)              # thatched houses behind the courtyard wall
    for x in range(-2400, 4800, 1600):
        card(M_BN, x, -1000, 760, 1600, 400)                      # obangsaek bunting across the yard
    for x in (-1100, 500, 2100, 3700):
        card(M_CL, x, -950, 560 + random.uniform(-40, 40), 110, 220)

# audience: a black row of heads right in front of the stage (nearest layer), bottom of frame
for x in (range(-3400, 5600, 2000) if THEME == 'neko' else ()):
    card(M_AU, x, 1350, -205, 2000, 390, folder='Dressing/Cards')

# ghost light: bare bulb on a tall stand at centre stage, behind the play plane - the theatre's safety light, left on
# when the stage is dark. Backstage rehearsal map only (it is what the stage looks like before the show).
if THEME == 'backstage':
    cyl = unreal.load_asset('/Engine/BasicShapes/Cylinder'); sph = unreal.load_asset('/Engine/BasicShapes/Sphere')
    FGm = unreal.load_asset('/Game/FinalCut/Materials/MI_Toon_Ink')
    GX, GY = 250, -260
    stand = eas.spawn_actor_from_object(cyl, unreal.Vector(GX, GY, 130), unreal.Rotator(0, 0, 0)); stand.set_actor_scale3d(unreal.Vector(0.08, 0.08, 2.6))
    gbase = eas.spawn_actor_from_object(cyl, unreal.Vector(GX, GY, 6), unreal.Rotator(0, 0, 0)); gbase.set_actor_scale3d(unreal.Vector(0.7, 0.7, 0.12))
    cage = eas.spawn_actor_from_object(sph, unreal.Vector(GX, GY, 285), unreal.Rotator(0, 0, 0)); cage.set_actor_scale3d(unreal.Vector(0.42, 0.42, 0.5))
    for a2 in (stand, gbase, cage):
        a2.static_mesh_component.set_material(0, FGm); a2.set_folder_path('Dressing/Cards'); a2.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    bulb = eas.spawn_actor_from_object(sph, unreal.Vector(GX, GY + 25, 285), unreal.Rotator(0, 0, 0)); bulb.set_actor_scale3d(unreal.Vector(0.3, 0.3, 0.38))
    bulb.set_folder_path('Dressing/Cards'); bulb.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    bulb.static_mesh_component.set_material(0, mi('MI_Card_Bulb', 'T_Ticket', 4.0))
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
print('cards placed')
