"""H9: import the pairing-A fonts (docs/research_fonts.md) as FontFace assets into /Game/FinalCut/UI/Fonts.
Run through umcp (editor python). Title = Londrina Solid, Body = Courier Prime, Pixel/HUD = Pixelify Sans."""
import unreal
SRC = r"C:/Dev/UnrealItchJam/RawAssets/Fonts/candidates/"
FILES = ["LondrinaSolid-Regular.ttf", "CourierPrime-Regular.ttf", "CourierPrime-Bold.ttf", "PixelifySans[wght].ttf"]
tasks = []
for f in FILES:
    t = unreal.AssetImportTask()
    t.filename = SRC + f
    t.destination_path = "/Game/FinalCut/UI/Fonts"
    t.destination_name = f.replace("[wght]", "-Regular").replace(".ttf", "")
    t.automated = True; t.replace_existing = True; t.save = True
    tasks.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
out = []
for t in tasks:
    for p in t.imported_object_paths:
        a = unreal.load_asset(p); out.append((p, a.get_class().get_name() if a else None))
str(out)
