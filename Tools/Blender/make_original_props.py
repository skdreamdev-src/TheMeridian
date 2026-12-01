"""Builds the project's first original Blender assets (decision 0020), headless:

    blender -b --factory-startup -P Tools/Blender/make_original_props.py -- <repo root>

For each asset it writes, under SourceArt/Original/Shared/<AssetID>_<Name>/ (03_Blender_Asset_Pipeline.md layout):
  Source/<Name>.blend   the saved source scene (this script is its generator and is kept in Tools/Blender)
  Export/<SM_Name>.fbx  the game-ready mesh plus UCX_ collision proxies, metric units, origin at floor level
  Docs/mesh_qa_report.json  the brief's non-destructive QA checks (TOOLS/blender_selected_mesh_qa.py), per object
  Docs/EXPORT_NOTE.md   units, axes, pivots, materials, collision and counts

Assets:
  ORIG-PROP-0001 SM_CalibrationCube_1m  a known-size (1.00 m) calibration prop for the first import (scale check)
  ORIG-PROP-0002 SM_MeridianGateRing    a dormant Meridian gate: bronze ring with anchor studs on a stone plinth

These are blockout-grade props (primitive modelling, flat materials). Visual review in Blender and in Unreal is the
owner's approval gate (D1). Nothing here is downloaded; everything is generated.
"""
import json
import math
import sys
from datetime import datetime, timezone
from pathlib import Path

import bpy
import bmesh

ROOT = Path(sys.argv[sys.argv.index("--") + 1]) if "--" in sys.argv else Path.cwd()
OUT = ROOT / "SourceArt" / "Original" / "Shared"


def reset_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0


def material(name, rgba, metallic=0.0, roughness=0.5, emission=None):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = rgba
        bsdf.inputs["Metallic"].default_value = metallic
        bsdf.inputs["Roughness"].default_value = roughness
        if emission and "Emission Color" in bsdf.inputs:
            bsdf.inputs["Emission Color"].default_value = emission
            bsdf.inputs["Emission Strength"].default_value = 2.0
    mat.diffuse_color = rgba
    return mat


def box(name, size, location):
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=location)
    obj = bpy.context.active_object
    obj.name = name
    obj.data.name = name
    obj.scale = size
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
    return obj


def assign(obj, mat):
    obj.data.materials.clear()
    obj.data.materials.append(mat)


def smart_uv(obj):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(66.0), island_margin=0.02)
    bpy.ops.object.mode_set(mode="OBJECT")
    obj.data.uv_layers[0].name = "UVMap"


def join(name, parts):
    bpy.ops.object.select_all(action="DESELECT")
    for part in parts:
        part.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    obj = bpy.context.active_object
    obj.name = name
    obj.data.name = name
    return obj


def qa(objects):
    """The brief's checks (TOOLS/blender_selected_mesh_qa.py), run on the given objects."""
    rows = []
    for obj in objects:
        mesh = obj.data
        issues = []
        if len(mesh.vertices) == 0:
            issues.append("EMPTY_MESH")
        if len(mesh.polygons) == 0:
            issues.append("NO_POLYGONS")
        if not obj.name.startswith("UCX_"):
            if len(mesh.uv_layers) == 0:
                issues.append("NO_UV_LAYER")
            if len(obj.material_slots) == 0:
                issues.append("NO_MATERIAL_SLOT")
        if any(abs(s - 1.0) > 1e-4 for s in obj.scale):
            issues.append("NON_UNIT_SCALE_REVIEW")
        if obj.name.startswith("Cube") or obj.name.startswith("Sphere") or obj.name.startswith("Torus"):
            issues.append("DEFAULT_NAME_REVIEW")
        triangles = sum(len(p.vertices) - 2 for p in mesh.polygons)
        rows.append({
            "name": obj.name,
            "vertex_count": len(mesh.vertices),
            "polygon_count": len(mesh.polygons),
            "triangle_count": triangles,
            "uv_layer_names": [uv.name for uv in mesh.uv_layers],
            "material_names": [slot.material.name if slot.material else None for slot in obj.material_slots],
            "dimensions_m": [round(float(v), 4) for v in obj.dimensions],
            "scale": [round(float(v), 5) for v in obj.scale],
            "issues": issues,
            "status": "NEEDS_REVIEW" if issues else "BASIC_CHECKS_PASSED_NEEDS_VISUAL_REVIEW",
        })
    return rows


def finish(asset_id, folder_name, mesh_name, render_obj, collision, brief):
    folder = OUT / f"{asset_id}_{folder_name}"
    for sub in ("Source", "Export", "Docs"):
        (folder / sub).mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(folder / "Source" / f"{folder_name}.blend"))

    bpy.ops.object.select_all(action="DESELECT")
    for obj in [render_obj] + collision:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = render_obj
    fbx = folder / "Export" / f"{mesh_name}.fbx"
    bpy.ops.export_scene.fbx(filepath=str(fbx), use_selection=True, object_types={"MESH"}, apply_unit_scale=True,
                             apply_scale_options="FBX_SCALE_UNITS", mesh_smooth_type="FACE", use_mesh_modifiers=True,
                             add_leaf_bones=False, bake_anim=False, path_mode="STRIP")

    rows = qa([render_obj] + collision)
    report = {
        "generated_at": datetime.now(timezone.utc).isoformat(timespec="seconds"),
        "asset_id": asset_id,
        "blend_file": bpy.data.filepath,
        "blender_version": bpy.app.version_string,
        "objects": rows,
    }
    (folder / "Docs" / "mesh_qa_report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")

    render = rows[0]
    note = [
        f"# {asset_id} {mesh_name}: export note",
        "",
        f"- **Brief:** {brief}",
        "- **Source:** `Source/" + f"{folder_name}.blend" + "`, generated by `Tools/Blender/make_original_props.py` (re-run to rebuild).",
        f"- **Export:** `Export/{mesh_name}.fbx` (Blender FBX exporter, metric; the file declares its unit as metres and keeps Blender's default axes). Import with **Convert Scene Unit** on (the content build does): without it Unreal reads metres as centimetres, which the calibration cube caught on the first import.",
        "- **Pivot:** origin at the centre of the base, on the floor (Z = 0), so the prop is placed by its footprint.",
        f"- **Render mesh:** {render['triangle_count']} triangles, {render['vertex_count']} vertices, materials {render['material_names']}, UV channel `UVMap` (smart projection; Unreal generates its own lightmap UVs).",
        f"- **Dimensions:** {render['dimensions_m']} m (X, Y, Z).",
        f"- **Collision:** {len(collision)} `UCX_{mesh_name}_NN` convex proxies (simple boxes) exported with the mesh.",
        "- **Licence:** project-original (no third-party content). See `Docs/ASSET_REGISTER.csv`.",
        "- **Review:** basic checks pass (`mesh_qa_report.json`). Visual review in Blender and in Unreal (game camera, lighting) is the owner's approval gate and needs D1.",
    ]
    (folder / "Docs" / "EXPORT_NOTE.md").write_text("\n".join(note) + "\n", encoding="utf-8")
    print(f"ASSET {asset_id} {mesh_name}: {render['triangle_count']} triangles, dims {render['dimensions_m']} m, {len(collision)} collision proxies")


def calibration_cube():
    reset_scene()
    mat = material("M_Calibration", (0.62, 0.62, 0.60, 1.0), roughness=0.6)
    cube = box("SM_CalibrationCube_1m", (1.0, 1.0, 1.0), (0.0, 0.0, 0.5))
    assign(cube, mat)
    smart_uv(cube)
    ucx = box("UCX_SM_CalibrationCube_1m_00", (1.0, 1.0, 1.0), (0.0, 0.0, 0.5))
    ucx.data.materials.clear()
    finish("ORIG-PROP-0001", "CalibrationCube", "SM_CalibrationCube_1m", cube, [ucx],
           "a known-size calibration prop: exactly 1.00 m on every side, to prove the Blender-to-Unreal scale on first import.")


def gate_ring():
    reset_scene()
    bronze = material("M_GateBronze", (0.55, 0.38, 0.18, 1.0), metallic=0.9, roughness=0.35)
    stone = material("M_GateStone", (0.42, 0.40, 0.37, 1.0), roughness=0.8)
    glow = material("M_GateGlow", (0.35, 0.75, 0.95, 1.0), roughness=0.3, emission=(0.35, 0.75, 0.95, 1.0))

    centre_z = 2.45
    major, minor = 2.0, 0.15
    bpy.ops.mesh.primitive_torus_add(major_radius=major, minor_radius=minor, major_segments=48, minor_segments=12,
                                     location=(0.0, 0.0, centre_z), rotation=(math.radians(90.0), 0.0, 0.0))
    ring = bpy.context.active_object
    ring.name = "GateRing"
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
    assign(ring, bronze)

    plinth = box("GatePlinth", (2.2, 0.8, 0.3), (0.0, 0.0, 0.15))
    assign(plinth, stone)
    struts = []
    for side in (-1.0, 1.0):
        strut = box("GateStrut", (0.22, 0.3, 0.32), (side * 0.55, 0.0, 0.46))
        assign(strut, bronze)
        struts.append(strut)

    studs = []
    for index in range(8):
        angle = 2.0 * math.pi * index / 8.0
        x = math.cos(angle) * (major + minor + 0.05)
        z = centre_z + math.sin(angle) * (major + minor + 0.05)
        stud = box("GateStud", (0.16, 0.16, 0.16), (x, 0.0, z))
        stud.rotation_euler = (0.0, -angle, 0.0)
        bpy.ops.object.transform_apply(location=False, rotation=True, scale=False)
        assign(stud, glow)
        studs.append(stud)

    parts = [ring, plinth] + struts + studs
    for part in parts:
        smart_uv(part)
    mesh = join("SM_MeridianGateRing", parts)

    # Collision: the plinth, the struts, and the ring as sixteen boxes around the circle.
    collision = [box("UCX_SM_MeridianGateRing_00", (2.2, 0.8, 0.3), (0.0, 0.0, 0.15)),
                 box("UCX_SM_MeridianGateRing_01", (1.32, 0.3, 0.32), (0.0, 0.0, 0.46))]
    segments = 16
    chord = 2.0 * (major + minor) * math.sin(math.pi / segments) + 0.02
    for index in range(segments):
        angle = 2.0 * math.pi * (index + 0.5) / segments
        x = math.cos(angle) * major
        z = centre_z + math.sin(angle) * major
        part = box(f"UCX_SM_MeridianGateRing_{index + 2:02d}", (2.0 * minor, 2.0 * minor, chord), (x, 0.0, z))
        part.rotation_euler = (0.0, -angle, 0.0)
        bpy.ops.object.select_all(action="DESELECT")
        part.select_set(True)
        bpy.context.view_layer.objects.active = part
        bpy.ops.object.transform_apply(location=False, rotation=True, scale=False)
        part.data.materials.clear()
        collision.append(part)
    finish("ORIG-PROP-0002", "MeridianGateRing", "SM_MeridianGateRing", mesh, collision,
           "a dormant Meridian gate for the title backdrop and prop review: a 4.6 m bronze ring with eight anchor studs on a stone plinth.")


calibration_cube()
gate_ring()
print("DONE")
