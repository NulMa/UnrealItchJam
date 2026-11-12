# Rebuilds /Game/FinalCut/Materials/PP_InkOutline (paper look + ink outline + line boil).
# Run inside the editor (MCP execute_python):  exec(open(r'C:/Dev/UnrealItchJam/Game/FinalCut/Tools/build_pp_ink.py').read())
# Tunables live in CFG below; edit and re-run.
import unreal

CFG = dict(
    ink=(0.10, 0.085, 0.07, 1), paper=(0.90, 0.84, 0.69, 1),
    width=2.2, boil=1.2, wobble_amp=4.5, wobble_freq=5.0, boil_fps=8.0, normal_sens=1.6, color_sens=2.5, saturation=0.65, paper_scale=3.0, crumple=0.22,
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
wa = sp('WobbleAmp', CFG['wobble_amp'], 1300); wf = sp('WobbleFreq', CFG['wobble_freq'], 1360); fb = sp('BoilFPS', CFG['boil_fps'], 1420)
ns = sp('NormalSens', CFG['normal_sens'], 1480); csn = sp('ColorSens', CFG['color_sens'], 1540)
wn = st(unreal.SceneTextureId.PPI_WORLD_NORMAL, 1600)
t1 = tp('PaperTex', '/Game/FinalCut/Textures/T_Paper001', 1100)
t2 = tp('CrumpleTex', '/Game/FinalCut/Textures/T_Paper003', 1200)

code = r'''
float2 uv = UV.xy; float2 px = View.ViewSizeAndInvSize.zw;
float aspect = View.ViewSizeAndInvSize.x * View.ViewSizeAndInvSize.w;
float t = floor(T*FPSB);
// --- paper ---
float2 jit = frac(float2(sin(t*12.9898)*43758.5453, sin(t*78.233)*24634.6345));
float2 puv = uv*float2(aspect,1)*PS;
float g1 = dot(Tex.SampleLevel(TexSampler, puv + jit, 0).rgb, float3(0.3333,0.3333,0.3333));
float g2 = dot(Tex2.SampleLevel(Tex2Sampler, puv*0.5 + jit*0.3, 0).rgb, float3(0.3333,0.3333,0.3333));
float grain = (g1/0.93) * lerp(1.0, g2/0.86, Cr);
// --- hand-drawn ink: two passes (double line), low-frequency wobble, pressure width, line gaps ---
float2 cell = uv*float2(aspect,1);
float d0 = SceneTextureLookup(uv, 1, false).r;
float3 c0 = SceneTextureLookup(uv, 14, false).rgb;
float ink = 0;
// pass A
float2 qa = cell*WF + t*float2(3.17, 7.31);
float2 wa = float2(sin(qa.x*1.7+cos(qa.y*2.3)) + sin(qa.y*3.1+t), cos(qa.y*1.9+sin(qa.x*2.9)) + cos(qa.x*2.7-t)) * 0.5;
float2 ba = uv + wa*px*WA;
float pa = lerp(0.6, 1.4, frac(sin(dot(floor(cell*9.0)+t, float2(12.99,78.23)))*43758.5));
float wA = Wd*pa;
float a0 = SceneTextureLookup(ba,1,false).r;
float aA = SceneTextureLookup(ba+float2(px.x*wA,0),1,false).r, aB = SceneTextureLookup(ba-float2(px.x*wA,0),1,false).r, aC = SceneTextureLookup(ba+float2(0,px.y*wA),1,false).r, aD = SceneTextureLookup(ba-float2(0,px.y*wA),1,false).r;
float3 kA = SceneTextureLookup(ba+float2(px.x*wA,0),14,false).rgb, kB = SceneTextureLookup(ba-float2(px.x*wA,0),14,false).rgb, kC = SceneTextureLookup(ba+float2(0,px.y*wA),14,false).rgb, kD = SceneTextureLookup(ba-float2(0,px.y*wA),14,false).rgb;
float3 k0 = SceneTextureLookup(ba,14,false).rgb;
float eA = saturate(((abs(aA-a0)+abs(aB-a0)+abs(aC-a0)+abs(aD-a0))/max(a0,1.0))*18.0-0.3)
         + saturate(((abs(aA+aB-2*a0)+abs(aC+aD-2*a0))/max(a0,1.0))*NS*40.0-0.4)
         + saturate((length(kA-k0)+length(kB-k0)+length(kC-k0)+length(kD-k0))*CSN-0.35)
           * step(0.13, min(min(dot(k0,0.333.xxx), dot(kA,0.333.xxx)), min(min(dot(kB,0.333.xxx), dot(kC,0.333.xxx)), dot(kD,0.333.xxx)))); // no color edges against dark ink (sprite lines keep their own weight)
float gA = step(0.22, frac(sin(dot(floor(cell*14.0)+t*1.7, float2(41.3,17.9)))*24634.6));
ink = max(ink, saturate(eA)*gA);
// pass B (second stroke, different seed, smaller offset)
float2 qb = cell*WF*1.3 + t*float2(5.71, 2.39) + 11.0;
float2 wb = float2(sin(qb.x*2.1+cos(qb.y*1.7)), cos(qb.y*2.4+sin(qb.x*1.3))) ;
float2 bb = uv + wb*px*WA*0.7;
float wB = Wd*0.7;
float b0 = SceneTextureLookup(bb,1,false).r;
float bA = SceneTextureLookup(bb+float2(px.x*wB,0),1,false).r, bB = SceneTextureLookup(bb-float2(px.x*wB,0),1,false).r, bC = SceneTextureLookup(bb+float2(0,px.y*wB),1,false).r, bD = SceneTextureLookup(bb-float2(0,px.y*wB),1,false).r;
float eB = saturate(((abs(bA-b0)+abs(bB-b0)+abs(bC-b0)+abs(bD-b0))/max(b0,1.0))*18.0-0.3)
         + saturate(((abs(bA+bB-2*b0)+abs(bC+bD-2*b0))/max(b0,1.0))*NS*40.0-0.4);
float gB = step(0.35, frac(sin(dot(floor(cell*11.0)+t*2.3, float2(13.7,91.1)))*14634.6));
ink = max(ink, saturate(eB)*gB*0.75);
float edge = ink;
// --- compose ---
float3 c = c0;
float lum = dot(c, float3(0.299,0.587,0.114));
float3 col = lerp(lum.xxx, c, Sat) * float3(TINT);
if (lum < VOID && d0 > 60000.0) col = Paper.rgb;
col = lerp(col, Ink.rgb, edge);
return col * clamp(grain, 0.6, 1.15);
'''.replace('TINT', '%f,%f,%f' % CFG['tint']).replace('VOID', '%f' % CFG['void_lum'])

c2 = MEL.create_material_expression(p, unreal.MaterialExpressionCustom, -450, 0)
c2.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
c2.set_editor_property('code', code)
names = ['UV', 'T', 'Ink', 'Paper', 'Wd', 'Bo', 'Sat', 'PS', 'Cr', 'Tex', 'Tex2', 'S0', 'SD', 'CS', 'WA', 'WF', 'FPSB', 'NS', 'WN', 'CSN']
ins = []
for n in names:
    ci = unreal.CustomInput(); ci.set_editor_property('input_name', n); ins.append(ci)
c2.set_editor_property('inputs', ins)
for a, b, pin in [(uv, 'UV', 'ViewportUV'), (tm, 'T', ''), (ink, 'Ink', ''), (paper, 'Paper', ''), (wd, 'Wd', ''), (bo, 'Bo', ''),
                  (sat, 'Sat', ''), (ps, 'PS', ''), (cr, 'Cr', ''), (t1, 'Tex', ''), (t2, 'Tex2', ''),
                  (s0, 'S0', 'Color'), (sd, 'SD', 'Color'), (cs, 'CS', 'Color'), (wa, 'WA', ''), (wf, 'WF', ''), (fb, 'FPSB', ''), (ns, 'NS', ''), (wn, 'WN', 'Color'), (csn, 'CSN', '')]:
    MEL.connect_material_expressions(a, pin, c2, b)
MEL.connect_material_property(c2, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.recompile_material(p)
EAL.save_loaded_asset(p)
