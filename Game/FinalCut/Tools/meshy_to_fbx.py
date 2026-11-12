# blender -b -P meshy_to_fbx.py -- <name> <height_cm>
import bpy, sys, os
name, hcm = sys.argv[-2], float(sys.argv[-1])
d = rf"C:\Dev\UnrealItchJam\RawAssets\Meshy\{name}"
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=os.path.join(d, name + ".glb"))
ms = [o for o in bpy.context.scene.objects if o.type == "MESH"]
bpy.ops.object.select_all(action="DESELECT")
for o in ms: o.select_set(True)
bpy.context.view_layer.objects.active = ms[0]
if len(ms) > 1: bpy.ops.object.join()
o = bpy.context.active_object
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
dims = o.dimensions; s = hcm / dims.z; o.scale = (s, s, s)
bpy.ops.object.transform_apply(scale=True)
# origin at bottom center
from mathutils import Vector
bb = [o.matrix_world @ Vector(c) for c in o.bound_box]
cx = sum(v.x for v in bb)/8; cy = sum(v.y for v in bb)/8; mz = min(v.z for v in bb)
o.data.transform(__import__("mathutils").Matrix.Translation((-cx, -cy, -mz)))
o.name = f"SM_meshy_{name}"
tris = sum(len(p.vertices) - 2 for p in o.data.polygons)
print(f"RESULT {name} tris={tris} dims_cm=({o.dimensions.x:.1f},{o.dimensions.y:.1f},{o.dimensions.z:.1f})")
bpy.ops.export_scene.fbx(filepath=os.path.join(d, f"SM_meshy_{name}.fbx"), use_selection=True,
    global_scale=1.0, apply_unit_scale=True, axis_forward="-Y", axis_up="Z", path_mode="COPY", embed_textures=False)
