# Rebuilds /Game/AniDoodle/M_SpriteFlipbook (translucent unlit flipbook; ink-colored line art).
# Run in editor: exec(open(r'C:/Dev/UnrealItchJam/Game/FinalCut/Tools/build_sprite_mat.py').read())
# Translucent on purpose: sprites never write scene depth, so the paper/ink post-process
# (PP_InkOutline) does not draw a second outline around their own hand-drawn lines.
import unreal
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
mat = unreal.load_asset('/Game/AniDoodle/M_SpriteFlipbook')
MEL.delete_all_material_expressions(mat)
mat.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property('two_sided', True)

def sp(name, val, x, y):
    e = MEL.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, x, y)
    e.set_editor_property('parameter_name', name); e.set_editor_property('default_value', val); return e

frames = sp('Frames', 1.0, -900, 0); fps = sp('FPS', 10.0, -900, 100); flip = sp('Flip', 0.0, -900, 200)
loop = sp('Loop', 1.0, -900, 260); start = sp('StartTime', 0.0, -900, 320); flash = sp('Flash', 0.0, -300, 300)
tint = MEL.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -300, 400)
tint.set_editor_property('parameter_name', 'Tint'); tint.set_editor_property('default_value', unreal.LinearColor(1, 1, 1, 1))
ink = MEL.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -300, 500)
ink.set_editor_property('parameter_name', 'InkColor'); ink.set_editor_property('default_value', unreal.LinearColor(0.055, 0.048, 0.042, 1))
uv = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -900, -100)
tm = MEL.create_material_expression(mat, unreal.MaterialExpressionTime, -900, 380)

cu = MEL.create_material_expression(mat, unreal.MaterialExpressionCustom, -600, 0)
cu.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT2)
cu.set_editor_property('code', 'float n=max(Frames,1); float k=floor(max(T-S,0)*FPS); float f = Loop>0.5 ? fmod(k,n) : min(k,n-1); float u=lerp(UV.x,1-UV.x,saturate(Flip)); return float2((u+f)/n, UV.y);')
ins = []
for n in ['UV', 'T', 'Frames', 'FPS', 'Flip', 'Loop', 'S']:
    ci = unreal.CustomInput(); ci.set_editor_property('input_name', n); ins.append(ci)
cu.set_editor_property('inputs', ins)
for a, b in [(uv, 'UV'), (tm, 'T'), (frames, 'Frames'), (fps, 'FPS'), (flip, 'Flip'), (loop, 'Loop'), (start, 'S')]:
    MEL.connect_material_expressions(a, '', cu, b)

tx = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -350, 0)
tx.set_editor_property('parameter_name', 'Tex')
tx.set_editor_property('texture', unreal.load_asset('/Game/AniDoodle/Sprites/Pencilius_Idle'))
MEL.connect_material_expressions(cu, '', tx, 'UVs')

m1 = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -100, 300)
MEL.connect_material_expressions(ink, '', m1, 'A'); MEL.connect_material_expressions(tint, '', m1, 'B')
fc = MEL.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -100, 450)
fc.set_editor_property('constant', unreal.LinearColor(1.0, 0.35, 0.12, 1))
fl = MEL.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 50, 300)
MEL.connect_material_expressions(m1, '', fl, 'A'); MEL.connect_material_expressions(fc, '', fl, 'B'); MEL.connect_material_expressions(flash, '', fl, 'Alpha')
MEL.connect_material_property(fl, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
# crisp alpha: threshold the texture alpha so pixel art stays hard-edged
th = MEL.create_material_expression(mat, unreal.MaterialExpressionCustom, -100, 150)
th.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT1)
th.set_editor_property('code', 'return A > 0.33 ? 1.0 : 0.0;')
ci = unreal.CustomInput(); ci.set_editor_property('input_name', 'A'); th.set_editor_property('inputs', [ci])
MEL.connect_material_expressions(tx, 'A', th, 'A')
MEL.connect_material_property(th, '', unreal.MaterialProperty.MP_OPACITY)
MEL.recompile_material(mat)
EAL.save_loaded_asset(mat)
