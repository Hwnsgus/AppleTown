#pragma once

#include "Engine/DataAsset.h"
#include "TownLook.generated.h"

class ACharacter;
class ATownCharacterBase;
class UStaticMesh;
class UStaticMeshComponent;

USTRUCT(BlueprintType)
struct SUBPROJECT_API FTownPart
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName Joint;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FVector Pivot = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TObjectPtr<UStaticMesh> Mesh;
};

// Art-only profile. Neither saved inventory nor game rules depend on these meshes.
UCLASS(BlueprintType)
class SUBPROJECT_API UTownLook : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Appearance")
    TArray<FTownPart> Parts;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Appearance")
    bool bFlying = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Appearance")
    float Scale = 1.f;
};

// Rigid joints preserve the painted forms. Motion is evaluated in local space.
USTRUCT()
struct SUBPROJECT_API FTownPoseManager
{
    GENERATED_BODY()
    void Create(ACharacter& Owner);
    void Apply(ACharacter& Owner, UTownLook* Look);
    void Update(ATownCharacterBase& Owner, float Seconds);
    FVector RodTip() const;

private:
    UPROPERTY()
    TMap<FName,TObjectPtr<UStaticMeshComponent>> Parts;
    UPROPERTY()
    TObjectPtr<UTownLook> Profile;

    FVector Rest = FVector::ZeroVector;
    float Walk = 0;
    float Speed = 0;
    float Run = 0;
    bool bArticulated = false;
    int32 HeldTool = INDEX_NONE;
    float Phase = 0;
    float CastAngle = 0;
    // Start each swing at rest regardless of world time.
    float StrokeTime = 0;
    float Sit = 0;
    float Lie = 0;
    // Where the body is seen instead of with its character, until it has got up again.
    TOptional<FTransform> Berth;
    bool bLeftStep = false;
};
