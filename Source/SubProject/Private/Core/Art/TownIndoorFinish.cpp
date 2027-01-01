#include "Core/Art/TownIndoorFinish.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

void TownIndoorFinish::Apply(UStaticMeshComponent& Target, UStaticMesh* Mesh, UMaterialInterface* InteriorFinish)
{
    if (!Mesh) return;
    auto* Orchard = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/SubProject/Core/Art/M_Orchard.M_Orchard"));
    const int32 SlotCount = Mesh->GetStaticMaterials().Num();
    for (int32 Slot = 0; Slot < SlotCount; ++Slot)
    {
        UMaterialInterface* Base = Mesh->GetMaterial(Slot);
        if (Base && Base == Orchard)
        {
            if (InteriorFinish) Target.SetMaterial(Slot, InteriorFinish);
        }
        else if (Base)
        {
            float Horizon = 0.f;
            if (Base->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Horizon")), Horizon))
            {
                if (auto* Dynamic = Target.CreateAndSetMaterialInstanceDynamic(Slot))
                {
                    Dynamic->SetScalarParameterValue(TEXT("Horizon"), 0.f);
                    float Lift = 0.f;
                    if (Base->GetScalarParameterValue(FMaterialParameterInfo(TEXT("ShadeLift")), Lift))
                    {
                        Dynamic->SetScalarParameterValue(TEXT("ShadeLift"), Lift + IndoorShadeLiftBonus);
                    }
                }
            }
        }
    }
}
