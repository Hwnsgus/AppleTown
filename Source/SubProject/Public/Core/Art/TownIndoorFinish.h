#pragma once

#include "CoreMinimal.h"

class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

namespace TownIndoorFinish
{
// Extra emissive shade lift indoors, matching M_Orchard (0.22) to M_Interior (0.34).
inline constexpr float IndoorShadeLiftBonus = 0.06f;

// Applies an indoor material to vertex-color M_Orchard slots, or disables horizon bending
// on textured collectible slots via dynamic material instances.
SUBPROJECT_API void Apply(UStaticMeshComponent& Target, UStaticMesh* Mesh, UMaterialInterface* InteriorFinish);
}
