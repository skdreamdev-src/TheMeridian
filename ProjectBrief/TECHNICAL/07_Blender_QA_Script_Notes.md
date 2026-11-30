# Blender QA Script Notes

`TOOLS/blender_selected_mesh_qa.py` is a starter validation script. Run it from Blender's scripting workspace or with Blender's background Python option after adapting it to the installed Blender version. It inspects selected mesh objects and writes a JSON report. It is intentionally non-destructive: it does not apply transforms, rename objects, change materials, or export files.

A pass from the script is not proof of good topology, anatomy, UV quality, rigging, material appearance or Unreal compatibility. Human visual review and an in-engine import test remain mandatory.
