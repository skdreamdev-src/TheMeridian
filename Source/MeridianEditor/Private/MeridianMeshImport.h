#pragma once

#include "CoreMinimal.h"

/**
 * Imports the meshes and textures listed in SourceArt/MeshManifest.json (decision 0020): the project's original
 * Blender props and the first free (CC0) asset. Each import is skipped when the asset already exists and was imported
 * from a file with the same hash, so the content build stays incremental. Returns the number of failures.
 */
namespace MeridianMeshImport
{
	int32 ImportManifest();
}
