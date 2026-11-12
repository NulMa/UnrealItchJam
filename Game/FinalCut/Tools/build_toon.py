# Rebuilds /Game/FinalCut/Materials/M_Toon: unlit 3-step toon that KEEPS the asset's own color
# (Polyfork meshes carry color in vertex colors) times a per-instance Color/brightness, softly desaturated.
import unreal
MEL = unreal.MaterialEditingLibrary; EAL = unreal.EditorAssetLibrary
m = unreal.load_asset('/Game/FinalCut/Materials/M_Toon')
MEL.delete_all_material_expressions(m)
# DefaultLit with black base + emissive toon: looks unlit, but writes GBuffer world normals so the
# post-process can draw interior (normal/crease) edges on every part.
m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
def vp(n, c, x, y):
    e = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, x, y)
    e.set_editor_property('parameter_name', n); e.set_editor_property('default_value', unreal.LinearColor(*c)); return e
def sp(n, v, x, y):
    e = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, x, y)
    e.set_editor_property('parameter_name', n); e.set_editor_property('default_value', v); return e
col = vp('Color', (1, 1, 1, 1), -900, -200)
ld = vp('LightDir', (-0.4, 0.5, 0.75, 0), -900, 0)
sh = sp('ShadowTone', 0.6, -900, 300)
keep = sp('ColorKeep', 0.5, -900, 380)      # 1 = full original color, 0 = gray
vc = MEL.create_material_expression(m, unreal.MaterialExpressionVertexColor, -900, 450)
nrm = MEL.create_material_expression(m, unreal.MaterialExpressionVertexNormalWS, -900, 150)
wp = MEL.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -900, 520)
cu = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -500, 0)
cu.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
cu.set_editor_property('code', '''
float3 base = VC.rgb * C.rgb;
float l = dot(base, float3(0.299,0.587,0.114));
base = lerp(l.xxx, base, K);
float d = saturate(dot(normalize(N), normalize(LD.xyz))*0.5+0.5);
float lit = d < 0.5 ? 0.0 : 1.0;                       // two flat tones only
// shadow side = ink hatching (diagonal strokes in world XZ), not a smooth darker shade
float hx = (WP.x + WP.z) / 9.0;
float hatch = step(0.62, frac(hx)) ;
float s = lit > 0.5 ? 1.0 : lerp(lerp(Sh, 1.0, 0.45), Sh*0.55, hatch);
return base * s;''')
ins = []
for n in ['C', 'LD', 'N', 'Sh', 'K', 'VC', 'WP']:
    ci = unreal.CustomInput(); ci.set_editor_property('input_name', n); ins.append(ci)
cu.set_editor_property('inputs', ins)
for a, b in [(col, 'C'), (ld, 'LD'), (nrm, 'N'), (sh, 'Sh'), (keep, 'K'), (vc, 'VC'), (wp, 'WP')]:
    MEL.connect_material_expressions(a, '', cu, b)
MEL.connect_material_property(cu, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
zero = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -300, 300); zero.set_editor_property('r', 0.0)
one = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -300, 360); one.set_editor_property('r', 1.0)
MEL.connect_material_property(zero, '', unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(zero, '', unreal.MaterialProperty.MP_SPECULAR)
MEL.connect_material_property(one, '', unreal.MaterialProperty.MP_ROUGHNESS)
MEL.recompile_material(m); EAL.save_loaded_asset(m)
for n, c, s in [('MI_Toon_Set', (1.0, 1.0, 1.0), 0.6), ('MI_Toon_Ink', (1.1, 1.1, 1.1), 0.65), ('MI_Toon_Dark', (0.78, 0.78, 0.78), 0.6), ('MI_Toon_Foreground', (0.0, 0.0, 0.0), 1.0)]:
    mi = unreal.load_asset('/Game/FinalCut/Materials/' + n)
    MEL.set_material_instance_vector_parameter_value(mi, 'Color', unreal.LinearColor(*c, 1))
    MEL.set_material_instance_scalar_parameter_value(mi, 'ShadowTone', s)
    EAL.save_loaded_asset(mi)
