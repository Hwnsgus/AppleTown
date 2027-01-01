#pragma once

#include "GameFramework/Actor.h"
#include "TownFishingLine.generated.h"

class ATownCharacterBase;
class UStaticMeshComponent;

// What guests need to draw the same line.
USTRUCT()
struct FTownCast
{
    GENERATED_BODY()
    UPROPERTY()
    TObjectPtr<ATownCharacterBase> Angler;
    UPROPERTY()
    FVector Water = FVector::ZeroVector;
    UPROPERTY()
    bool bBite = false;
    UPROPERTY()
    FName Fish;
};

// Presentation only. Reeling, inventory and the actual reward stay in the interaction flow.
UCLASS(NotBlueprintable, NotPlaceable)
class SUBPROJECT_API ATownFishingLine : public AActor
{
    GENERATED_BODY()
public:
    ATownFishingLine();
    void CastFrom(ATownCharacterBase* Angler, const FVector& Water);
    void Tug();
    void Reel(FName Fish);
    virtual void Tick(float Seconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Float;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Ripple;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> String;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> CatchMesh;

    UPROPERTY(ReplicatedUsing=OnRep_Cast)
    FTownCast Cast;
    UFUNCTION()
    void OnRep_Cast();
    // Guests only hide it. The host takes it away.
    void Finish();

    TWeakObjectPtr<ATownCharacterBase> Fisher;
    FVector Start;
    FVector Surface;
    float Age = 0.f;
    float BiteTime = -1.f;
    bool bReturning = false;
};
