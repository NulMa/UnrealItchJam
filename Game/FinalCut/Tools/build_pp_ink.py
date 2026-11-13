# Rebuilds /Game/FinalCut/Materials/PP_InkOutline (paper look + ink outline + line boil).
# Run inside the editor (MCP execute_python):  exec(open(r'C:/Dev/UnrealItchJam/Game/FinalCut/Tools/build_pp_ink.py').read())
# Tunables live in CFG below; edit and re-run.
import unreal

CFG = dict(
    ink=(0.105, 0.078, 0.052, 1), paper=(0.42, 0.39, 0.33, 1),
    width=1.76, boil=1.2, wobble_amp=1.0, wobble_freq=28.0, boil_fps=8.0, normal_sens=1.6, color_sens=2.5, saturation=0.35, contrast=0.6, lo=0.07, hi=0.50, figure_lum=0.45, paper_scale=3.0, crumple=0.22,
    void_lum=0.03,          # non-stencil pixels darker than this become blank paper (backdrop/sky)
    tint=(1.0, 0.95, 0.82),  # old-paper yellow tint
)

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
p = unreal.load_asset('/Game/FinalCut/Materials/PP_InkOutline')
MEL.delete_all_material_expressions(p)
p.set_editor_property('material_domain', unreal.MaterialDomain.MD_POST_PROCESS)
# Sprites are excluded via a CustomDepth mask sampled with SceneTexture NODES (custom-node lookups of
# CustomDepth/Stencil fail to compile in 5.9), see sprite mask block below.
p.set_editor_property('blendable_location', CFG.get('location', unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING))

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
# [H7] per-place grade knobs (defaults = the original baked constants; Lvl_Madang / Lvl_Rehearsal use MIs to brighten)
hip = sp('HiTone', CFG['hi'], 2200); lop = sp('LoTone', CFG['lo'], 2260); tnp = vp('Tint', CFG['tint'] + (1,), 2320)
bnp = sp('BandNear', 0.30, 2380); bfp = sp('BandFar', 0.16, 2440); bmp = sp('BandMix', 0.35, 2500)
t1 = tp('PaperTex', '/Game/FinalCut/Textures/T_Paper001', 1100)
t2 = tp('CrumpleTex', '/Game/FinalCut/Textures/T_Paper003', 1200)

code = r'''
// Line boil = the line is REDRAWN by hand: only ink moves, fills/paper stay still.
// 3 boil drawings cycle (like hand-drawn boil loops); each drawing has its own human error:
// region-varying wobble strength, pressure (width) along strokes, gaps, partial double strokes.
struct FN {
  float h(float2 p){ return frac(sin(dot(p, float2(127.1,311.7)))*43758.5453); }
  float v(float2 p){ float2 i=floor(p), f=frac(p); f=f*f*(3.0-2.0*f);
    return lerp(lerp(h(i),h(i+float2(1,0)),f.x), lerp(h(i+float2(0,1)),h(i+float2(1,1)),f.x), f.y); }
  float fbm(float2 p){ return v(p)*0.55 + v(p*2.13+5.2)*0.3 + v(p*4.71+9.7)*0.15; }
};
FN n;
float2 uv = UV.xy; float2 px = View.ViewSizeAndInvSize.zw;
float aspect = View.ViewSizeAndInvSize.x * View.ViewSizeAndInvSize.w;
float2 cell = uv*float2(aspect,1);
float dn = floor(T*FPSB);
float k = fmod(dn*2.0 + step(0.5, n.h(float2(dn, 3.1))), 5.0);   // 5 drawings, never the same twice in a row
float sd = k*17.31 + 3.7;
float sloppy = lerp(0.75, 1.25, n.h(float2(k, 9.7)));               // each drawing has its own care level
// world-anchored coordinates: the error sticks to the object, not the screen
float dz = max(SceneTextureLookup(uv, 1, false).r, 100.0);
float zs = max(dz / 2400.0, 1.0);           // farther = larger world cells, so the error keeps a constant on-screen scale when zoomed out
float2 wq = WP.xz / (30.0 * zs);
// --- static paper (does not boil) ---
float2 puv = cell*PS;
float g1 = dot(Tex.SampleLevel(TexSampler, puv, 0).rgb, float3(0.3333,0.3333,0.3333));
float g2 = dot(Tex2.SampleLevel(Tex2Sampler, puv*0.5, 0).rgb, float3(0.3333,0.3333,0.3333));
float grain = (g1/0.93) * lerp(1.0, g2/0.86, Cr);
float3 c0 = SceneTextureLookup(uv, 14, false).rgb;
float d0 = SceneTextureLookup(uv, 1, false).r;
// --- stroke 1 ---
float region = lerp(0.5, 1.2, n.v(wq*0.08 + sd + 7.0));                       // loose vs tight areas
float2 oct = (float2(n.v(wq*0.25 + sd), n.v(wq*0.25 + sd + 31.7)) - 0.5) * 0.8
           + (float2(n.v(wq*0.75 + sd + 5.0), n.v(wq*0.75 + sd + 41.0)) - 0.5) * 1.2
           + (float2(n.v(wq*2.5 + sd + 9.0), n.v(wq*2.5 + sd + 77.0)) - 0.5) * 0.4;
// edge tangent from the depth gradient, so part of the error runs ALONG the stroke (starts/ends shift)
float gx = SceneTextureLookup(uv+float2(px.x*2,0),1,false).r - SceneTextureLookup(uv-float2(px.x*2,0),1,false).r;
float gy = SceneTextureLookup(uv+float2(0,px.y*2),1,false).r - SceneTextureLookup(uv-float2(0,px.y*2),1,false).r;
float2 tg = normalize(float2(-gy, gx) + 1e-5);
float along = (n.v(wq*0.5 + sd + 60.0) - 0.5) * 1.5;
float2 dsp1 = (oct * 2.0 + tg * along) * WA * region * sloppy * pow(saturate(2400.0/dz), 0.5);   // less displacement on small (far) silhouettes
float2 b1 = uv + dsp1*px;
float w1 = Wd * lerp(0.6, 1.6, n.fbm(wq*1.2 + sd + 50.0)) * pow(saturate(2400.0/dz), 0.3);                 // pressure along the stroke
float a0 = SceneTextureLookup(b1,1,false).r;
float aA = SceneTextureLookup(b1+float2(px.x*w1,0),1,false).r, aB = SceneTextureLookup(b1-float2(px.x*w1,0),1,false).r;
float aC = SceneTextureLookup(b1+float2(0,px.y*w1),1,false).r, aD = SceneTextureLookup(b1-float2(0,px.y*w1),1,false).r;
float sil1 = saturate(((abs(aA-a0)+abs(aB-a0)+abs(aC-a0)+abs(aD-a0))/max(a0,1.0))*18.0-0.3);   // silhouettes only
// interior lines (creases + clear part/color boundaries): thin, nearly still, higher thresholds
float2 bi = uv + dsp1*px*0.25;
float wi = Wd*0.6;
float i0 = SceneTextureLookup(bi,1,false).r;
float iA = SceneTextureLookup(bi+float2(px.x*wi,0),1,false).r, iB = SceneTextureLookup(bi-float2(px.x*wi,0),1,false).r;
float iC = SceneTextureLookup(bi+float2(0,px.y*wi),1,false).r, iD = SceneTextureLookup(bi-float2(0,px.y*wi),1,false).r;
float3 j0 = SceneTextureLookup(bi,14,false).rgb;
float3 jA = SceneTextureLookup(bi+float2(px.x*wi,0),14,false).rgb, jB = SceneTextureLookup(bi-float2(px.x*wi,0),14,false).rgb;
float3 jC = SceneTextureLookup(bi+float2(0,px.y*wi),14,false).rgb, jD = SceneTextureLookup(bi-float2(0,px.y*wi),14,false).rgb;
float jmin = min(min(dot(j0,0.333.xxx), dot(jA,0.333.xxx)), min(min(dot(jB,0.333.xxx), dot(jC,0.333.xxx)), dot(jD,0.333.xxx)));
float crease = saturate(((abs(iA+iB-2*i0)+abs(iC+iD-2*i0))/max(i0,1.0))*NS*40.0-0.6);
float cedge = saturate(max(max(length(jA-j0), length(jB-j0)), max(length(jC-j0), length(jD-j0)))*CSN - 0.9) * step(0.36, jmin);
float interior = saturate(crease * 0.6 + cedge * 0.5) * 0.45;   // simplified silhouettes: weak interior lines
float e1 = sil1;
float gap1 = step(0.16, n.v(wq*0.9 + sd + 90.0));                           // pen lifts
float ink = max(saturate(e1) * gap1, interior);
float spriteNear = step(min(min(M0.r, M1.r), min(min(M2.r, M3.r), M4.r)), 1.0e6);   // 1 near any sprite
// --- stroke 2: re-traced only in some regions, with its own error ---
float twice = smoothstep(0.5, 0.65, n.v(wq*0.3 + sd + 120.0));
float2 dsp2 = ((float2(n.fbm(wq*0.9 + sd + 61.0), n.fbm(wq*0.9 + sd + 77.0)) - 0.5) * 2.0 + tg*1.0) * WA * 0.9 * sloppy;   // loose 2nd stroke 1-3 px off
float2 b2 = uv + dsp2*px;
float w2 = Wd * lerp(0.4, 1.1, n.fbm(wq*1.5 + sd + 140.0));
float c00 = SceneTextureLookup(b2,1,false).r;
float cA = SceneTextureLookup(b2+float2(px.x*w2,0),1,false).r, cB = SceneTextureLookup(b2-float2(px.x*w2,0),1,false).r;
float cC = SceneTextureLookup(b2+float2(0,px.y*w2),1,false).r, cD = SceneTextureLookup(b2-float2(0,px.y*w2),1,false).r;
float e2 = saturate(((abs(cA-c00)+abs(cB-c00)+abs(cC-c00)+abs(cD-c00))/max(c00,1.0))*18.0-0.3);
ink = max(ink, saturate(e2) * twice * lerp(0.5, 0.9, n.h(float2(k, 2.2))) * step(0.25, n.v(wq*1.1 + sd + 170.0)));
ink *= (1.0 - spriteNear);
// --- compose: grade the SET into a muted dark-gray band; figures (sprites, weapon) pass through untouched ---
if (M0.r < 1.0e6 && dot(c0, float3(0.299,0.587,0.114)) > FIGL) return c0;   // only the bright figure pixels pass; mixed edge pixels get graded like the set (no ungraded fringe)
float lum = dot(c0, float3(0.299,0.587,0.114));
float3 col = lerp(lum.xxx, c0, Sat);                          // 5-15 % saturation
col = lerp(lum.xxx * 0.0 + 0.5, col, CON) ;                   // weaker contrast around mid-gray
col = lerp(LOP.xxx, HIP.xxx, saturate(col)) * TNP.rgb;     // squash into dark..gray (no whites)
// layer value grouping: pull each depth band toward one flat tone so layers read as painted planes
float band = saturate((d0 - 4300.0) / 4000.0);
float bandTone = lerp(BNP, BFP, band);
col = lerp(col, bandTone.xxx * TNP.rgb, BMP * band);
if (lum < VOID && d0 > 60000.0) col = Paper.rgb * (1.0 - 0.9*SDK);              // empty void = dim paper
else if (lum < 0.015) col = float3(0.02, 0.018, 0.017);       // front-layer silhouettes stay black
col *= clamp(grain, 0.6, 1.15);
// --- stage lighting (side view): CONE beams from fixed lamps (Src) toward targets (Spot); no floor circles ---
float2 asp = float2(aspect, 1);
float2 pP = uv*asp, sPv = SPS.xy*asp, tP = SPP.xy*asp;
float2 dirP = tP - sPv; float lenP = max(length(dirP), 1e-3); dirP /= lenP;
float2 vP = pP - sPv; float alP = dot(vP, dirP);
float cosP = dot(normalize(vP + 1e-5), dirP);
float coneP = smoothstep(cos(SPP.z*1.15), cos(SPP.z*0.8), cosP) * step(0.0, alP) * (1.0 - smoothstep(lenP*1.05, lenP*1.45, alP));
float2 sBv = SBS.xy*asp, tB = SPB.xy*asp;
float2 dirB = tB - sBv; float lenB = max(length(dirB), 1e-3); dirB /= lenB;
float2 vB = pP - sBv; float alB = dot(vB, dirB);
float cosB = dot(normalize(vB + 1e-5), dirB);
float coneB = smoothstep(cos(SPB.z*1.15), cos(SPB.z*0.8), cosB) * step(0.0, alB) * (1.0 - smoothstep(lenB*1.05, lenB*1.45, alB));
float light = saturate(max(coneP * SPP.w * lerp(1.0, 0.8, saturate(alP/lenP)), coneB * SPB.w * lerp(1.0, 0.8, saturate(alB/lenB))));
col *= lerp(1.0 - 0.80*SDK, 1.15, light);
col = lerp(col, Ink.rgb, ink * lerp(1.0 - 0.6*SDK, 1.0, light));
// occlusion reveal: player (stencil 2) behind something -> draw its silhouette through the occluder
if (ST.r > 1.5 && ST.r < 2.5 && M0.r > d0 + 5.0 && M0.r < 1.0e6) col = lerp(col, float3(0.92, 0.91, 0.88), 0.72);
return col;
'''.replace('FIGL', '%f' % CFG['figure_lum']).replace('CON', '%f' % CFG['contrast']).replace('LO.xxx', '(%f).xxx' % CFG['lo']).replace('HI.xxx', '(%f).xxx' % CFG['hi']).replace('TINT', '%f,%f,%f' % CFG['tint']).replace('VOID', '%f' % CFG['void_lum'])

wpn = MEL.create_material_expression(p, unreal.MaterialExpressionWorldPosition, -900, 1800)
mpc = unreal.load_asset('/Game/FinalCut/Materials/MPC_Stage')
def cp(nm, y):
    e = MEL.create_material_expression(p, unreal.MaterialExpressionCollectionParameter, -900, y)
    e.set_editor_property('collection', mpc); e.set_editor_property('parameter_name', nm); return e
spp = cp('PlayerSpot', 1900); spb = cp('BossSpot', 1960); sdk = cp('StageDark', 2020); sps = cp('PlayerSrc', 2080); sbs = cp('BossSrc', 2140)
# --- sprite mask + player stencil: CustomDepth/CustomStencil sampled at center + 4 offsets via SceneTexture nodes ---
mask_pins = []
for i, (ox, oy) in enumerate([(0, 0), (1, 0), (-1, 0), (0, 1), (0, -1)]):
    cuv = MEL.create_material_expression(p, unreal.MaterialExpressionCustom, -1300, 1700 + i*120)
    cuv.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    cuv.set_editor_property('code', 'return UV.xy + float2(%d,%d) * View.ViewSizeAndInvSize.zw * R;' % (ox, oy))
    ci1 = unreal.CustomInput(); ci1.set_editor_property('input_name', 'UV')
    ci2 = unreal.CustomInput(); ci2.set_editor_property('input_name', 'R')
    cuv.set_editor_property('inputs', [ci1, ci2])
    MEL.connect_material_expressions(uv, 'ViewportUV', cuv, 'UV')
    rr = MEL.create_material_expression(p, unreal.MaterialExpressionConstant, -1500, 1700 + i*120); rr.set_editor_property('r', CFG.get('mask_radius', 6.0))
    MEL.connect_material_expressions(rr, '', cuv, 'R')
    stx = MEL.create_material_expression(p, unreal.MaterialExpressionSceneTexture, -1100, 1700 + i*120)
    stx.set_editor_property('scene_texture_id', unreal.SceneTextureId.PPI_CUSTOM_DEPTH)
    MEL.connect_material_expressions(cuv, '', stx, 'UVs')
    mask_pins.append(('M%d' % i, stx))
    if i == 0:
        stn = MEL.create_material_expression(p, unreal.MaterialExpressionSceneTexture, -1100, 1650)
        stn.set_editor_property('scene_texture_id', unreal.SceneTextureId.PPI_CUSTOM_STENCIL)
        MEL.connect_material_expressions(cuv, '', stn, 'UVs')
        mask_pins.append(('ST', stn))
c2 = MEL.create_material_expression(p, unreal.MaterialExpressionCustom, -450, 0)
c2.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
c2.set_editor_property('code', code)
names = ['SPP','SPB','SDK','SPS','SBS','WP','ST','M0','M1','M2','M3','M4','UV', 'T', 'Ink', 'Paper', 'Wd', 'Bo', 'Sat', 'PS', 'Cr', 'Tex', 'Tex2', 'S0', 'SD', 'CS', 'WA', 'WF', 'FPSB', 'NS', 'WN', 'CSN', 'HIP', 'LOP', 'TNP', 'BNP', 'BFP', 'BMP']
ins = []
for n in names:
    ci = unreal.CustomInput(); ci.set_editor_property('input_name', n); ins.append(ci)
c2.set_editor_property('inputs', ins)
for a, b, pin in [(uv, 'UV', 'ViewportUV'), (tm, 'T', ''), (ink, 'Ink', ''), (paper, 'Paper', ''), (wd, 'Wd', ''), (bo, 'Bo', ''),
                  (sat, 'Sat', ''), (ps, 'PS', ''), (cr, 'Cr', ''), (t1, 'Tex', ''), (t2, 'Tex2', ''),
                  (s0, 'S0', 'Color'), (sd, 'SD', 'Color'), (cs, 'CS', 'Color'), (wa, 'WA', ''), (wf, 'WF', ''), (fb, 'FPSB', ''), (ns, 'NS', ''), (wn, 'WN', 'Color'), (csn, 'CSN', ''),
                  (hip, 'HIP', ''), (lop, 'LOP', ''), (tnp, 'TNP', ''), (bnp, 'BNP', ''), (bfp, 'BFP', ''), (bmp, 'BMP', '')]:
    MEL.connect_material_expressions(a, pin, c2, b)
MEL.connect_material_expressions(wpn, '', c2, 'WP')
for nm, e in [('SPP', spp), ('SPB', spb), ('SDK', sdk), ('SPS', sps), ('SBS', sbs)]:
    MEL.connect_material_expressions(e, '', c2, nm)
for nm, stx in mask_pins:
    MEL.connect_material_expressions(stx, 'Color', c2, nm)
MEL.connect_material_property(c2, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.recompile_material(p)
EAL.save_loaded_asset(p)
