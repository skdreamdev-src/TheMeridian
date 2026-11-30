"""Non-destructive QA report for selected Blender mesh objects.
Run inside Blender. No scene changes are made.
"""
import bpy
import json
from pathlib import Path
from datetime import datetime

OUTPUT = Path(bpy.path.abspath("//mesh_qa_report.json"))
selected = [obj for obj in bpy.context.selected_objects if obj.type == 'MESH']
report = {
    "generated_at": datetime.utcnow().isoformat(timespec="seconds") + "Z",
    "blend_file": bpy.data.filepath,
    "blender_version": bpy.app.version_string,
    "selected_mesh_count": len(selected),
    "objects": [],
}

for obj in selected:
    mesh = obj.data
    issues = []
    if len(mesh.vertices) == 0:
        issues.append("EMPTY_MESH")
    if len(mesh.polygons) == 0:
        issues.append("NO_POLYGONS")
    if len(mesh.uv_layers) == 0:
        issues.append("NO_UV_LAYER")
    if len(obj.material_slots) == 0:
        issues.append("NO_MATERIAL_SLOT")
    if any(abs(s - 1.0) > 1e-4 for s in obj.scale):
        issues.append("NON_UNIT_SCALE_REVIEW")
    if obj.name.startswith("Cube") or obj.name.startswith("Sphere"):
        issues.append("DEFAULT_NAME_REVIEW")
    report["objects"].append({
        "name": obj.name,
        "vertex_count": len(mesh.vertices),
        "edge_count": len(mesh.edges),
        "polygon_count": len(mesh.polygons),
        "uv_layer_names": [uv.name for uv in mesh.uv_layers],
        "material_names": [slot.material.name if slot.material else None for slot in obj.material_slots],
        "dimensions": [round(float(v), 4) for v in obj.dimensions],
        "scale": [round(float(v), 5) for v in obj.scale],
        "issues": issues,
        "status": "NEEDS_REVIEW" if issues else "BASIC_CHECKS_PASSED_NEEDS_VISUAL_REVIEW",
    })

OUTPUT.parent.mkdir(parents=True, exist_ok=True)
OUTPUT.write_text(json.dumps(report, indent=2), encoding="utf-8")
print(f"Wrote {OUTPUT}")
print(f"Inspected {len(selected)} selected mesh object(s).")
