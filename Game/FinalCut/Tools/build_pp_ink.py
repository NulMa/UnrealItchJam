# Rebuilds /Game/FinalCut/Materials/PP_InkOutline (paper look + ink outline + line boil).
# Run inside the editor (MCP execute_python):  exec(open(r'C:/Dev/UnrealItchJam/Game/FinalCut/Tools/build_pp_ink.py').read())
# Tunables live in CFG below; edit and re-run.
import unreal

CFG = dict(
    ink=(0.10, 0.085, 0.07, 1), paper=(0.90, 0.84, 0.69, 1),
    width=1.5, boil=1.2, saturation=0.65, paper_scale=3.0, crumple=0.22,
    void_lum=0.03,          # non-stencil pixels darker than this become blank paper (backdrop/sky)
    tint=(1.0, 0.95, 0.82),  # old-paper yellow tint
)

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
p = unreal.load_asset('/Game/FinalCut/Materials/PP_InkOutline')
MEL.delete_all_material_expressions(p)
p.set_editor_property('material_domain', unreal.MaterialDomain.MD_POST_PROCESS)

def st(tid, y):
    e = MEL.create_material_expression(p, unreal.MaterialExpressionSceneTexture, -900, y)
    e.set_editor_property('scene_texture_id', tid); return e
def vp(n, c, y):
    e = MEL.create_material_expression(p, unreal.MaterialExpressionVectorParameter, -900, y)
    e.set_editor_property('parameter_name', n); e.set_editor_property('default_value', unreal.LinearColor(*c)); return e
def sp(n, v, y):
    e = MEL.create_material_expression(p, unreal.MaterialExpressionScalarParameter, -900, y)
    e.set_editor_property('parameter_name', n); e.set_editor_property('default_value', v); return e
def tp(n, tex, y):
    e = MEL.create_material_expression(p, unreal.MaterialExpressionTextureObjectParameter, -900, y)
    e.set_editor_property('parameter_name', n); e.set_editor_property('texture', unreal.load_asset(tex)); return e

s0 = st(unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0, 0)
sd = st(unreal.SceneTextureId.PPI_SCENE_DEPTH, 200)
cs = st(unreal.SceneTextureId.PPI_CUSTOM_DEPTH, 300)
uv = MEL.create_material_expression(p, unreal.MaterialExpressionScreenPosition, -900, 400)
tm = MEL.create_material_expression(p, unreal.MaterialExpressionTime, -900, 550)
ink = vp('InkColor', CFG['ink'], 650); paper = vp('PaperColor', CFG['paper'], 720)
wd = sp('Width', CFG['width'], 800); bo = sp('Boil', CFG['boil'], 860); sat = sp('Saturation', CFG['saturation'], 920)
ps = sp('PaperScale', CFG['paper_scale'], 980); cr = sp('Crumple', CFG['crumple'], 1040)
t1 = tp('PaperTex', '/Game/FinalCut/Textures/T_Paper001', 1100)
t2 = tp('CrumpleTex', '/Game/FinalCut/Textures/T_Paper003', 1200)

code = r'''
float2 uv = UV.xy; float2 px = View.ViewSizeAndInvSize.zw;
float3 c = SceneTextureLookup(uv, 14, false).rgb;
float t = floor(T*10.0);
float2 jit = frac(float2(sin(t*12.9898)*43758.5453, sin(t*78.233)*24634.6345));
float aspect = View.ViewSizeAndInvSize.x * View.ViewSizeAndInvSize.w;
float2 puv = uv*float2(aspect,1)*PS;
float g1 = dot(Tex.SampleLevel(TexSampler, puv + jit, 0).rgb, float3(0.3333,0.3333,0.3333));
float g2 = dot(Tex2.SampleLevel(Tex2Sampler, puv*0.5 + jit*0.3, 0).rgb, float3(0.3333,0.3333,0.3333));
float grain = (g1/0.93) * lerp(1.0, g2/0.86, Cr);
bool sten = false;  // sprites are translucent: they never reach the depth buffer, so no outline/void logic touches them
float lum = dot(c, float3(0.299,0.587,0.114));
float3 col = lerp(lum.xxx, c, Sat) * float3(TINT);
if (!sten && lum < VOID) col = Paper.rgb;
float2 j = float2(frac(sin(dot(floor(uv*90.0)+t, float2(12.9898,78.233)))*43758.5453), frac(sin(dot(floor(uv*90.0)+t+7.0, float2(39.346,11.135)))*24634.6345)) - 0.5;
float2 b = uv + j*px*Bo; float w = Wd;
float2 o[5] = { float2(0,0), float2(px.x*w,0), float2(-px.x*w,0), float2(0,px.y*w), float2(0,-px.y*w) };
bool nearS = false;

if (!nearS) {
  float d0 = SceneTextureLookup(b, 1, false).r;
  float e = abs(SceneTextureLookup(b+o[1],1,false).r + SceneTextureLookup(b+o[2],1,false).r - 2*d0) + abs(SceneTextureLookup(b+o[3],1,false).r + SceneTextureLookup(b+o[4],1,false).r - 2*d0);
  float edge = saturate((e / max(d0,1.0)) * 60.0 - 0.6);
  col = lerp(col, Ink.rgb, edge);
}
return col * clamp(grain, 0.6, 1.15);
'''.replace('TINT', '%f,%f,%f' % CFG['tint']).replace('VOID', '%f' % CFG['void_lum'])

c2 = MEL.create_material_expression(p, unreal.MaterialExpressionCustom, -450, 0)
c2.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
c2.set_editor_property('code', code)
names = ['UV', 'T', 'Ink', 'Paper', 'Wd', 'Bo', 'Sat', 'PS', 'Cr', 'Tex', 'Tex2', 'S0', 'SD', 'CS']
ins = []
for n in names:
    ci = unreal.CustomInput(); ci.set_editor_property('input_name', n); ins.append(ci)
c2.set_editor_property('inputs', ins)
for a, b, pin in [(uv, 'UV', 'ViewportUV'), (tm, 'T', ''), (ink, 'Ink', ''), (paper, 'Paper', ''), (wd, 'Wd', ''), (bo, 'Bo', ''),
                  (sat, 'Sat', ''), (ps, 'PS', ''), (cr, 'Cr', ''), (t1, 'Tex', ''), (t2, 'Tex2', ''),
                  (s0, 'S0', 'Color'), (sd, 'SD', 'Color'), (cs, 'CS', 'Color')]:
    MEL.connect_material_expressions(a, pin, c2, b)
MEL.connect_material_property(c2, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.recompile_material(p)
EAL.save_loaded_asset(p)
