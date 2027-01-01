#pragma once

#include "GameFramework/Actor.h"
#include "TownProp.generated.h"

UCLASS()
class SUBPROJECT_API ATownProp : public AActor
{
    GENERATED_BODY()
public:
    ATownProp();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    void Sway();
    // How often it has moved so far. Another computer that knows this can move its own.
    int32 Sways() const { return Moved; }

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Town")
    TObjectPtr<class UStaticMeshComponent> Model;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Town")
    TObjectPtr<class UTownInteractionPoint> Point;

private:
    UFUNCTION()
    void React(AActor* User, UTownInteractionPoint* Target, FGuid Id, bool bCompleted);
    FRotator RestRotation;
    float Elapsed = 0;
    int32 Moved = 0;
};
