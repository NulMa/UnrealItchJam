"""Parry feedback assets (11/13 user request "패링에도 이펙트와 효과음").
- RawAssets/SFX/parry_0..4.wav: layered Kenney Impact Sounds (CC0): impactMetal_heavy (transient) + impactPlate_heavy
  (bright clang) + impactBell_heavy (ring tail), mixed offline. Originals kept in RawAssets/SFX/_orig_parry/.
- RawAssets/FX/T_Parry{Flash,Ring,Spark}.png: Kenney Particle Pack (CC0) star_07 / circle_01 / star_04 converted to
  white + luminance alpha (tinted in the HUD).
Run via umcp (editor python)."""
import unreal
R = "C:/Dev/UnrealItchJam/RawAssets/"
tasks = []
def task(fn, dest, name):
    t = unreal.AssetImportTask()
    t.filename = fn; t.destination_path = dest; t.destination_name = name
    t.automated = True; t.replace_existing = True; t.save = True
    tasks.append(t)
for k in range(5):
    task(R + "SFX/parry_%d.wav" % k, "/Game/FinalCut/Audio", "parry_%d" % k)
for n in ("T_ParryFlash", "T_ParryRing", "T_ParrySpark"):
    task(R + "FX/%s.png" % n, "/Game/FinalCut/UI/FX", n)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
out = []
for n in ("T_ParryFlash", "T_ParryRing", "T_ParrySpark"):
    tex = unreal.load_asset("/Game/FinalCut/UI/FX/%s.%s" % (n, n))
    if tex:
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)  # UserInterface2D (RGBA)
        tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
        tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        tex.set_editor_property("srgb", True)
        unreal.EditorAssetLibrary.save_loaded_asset(tex)
    out.append((n, bool(tex)))
for k in range(5):
    out.append(("parry_%d" % k, bool(unreal.load_asset("/Game/FinalCut/Audio/parry_%d" % k))))
str(out)
