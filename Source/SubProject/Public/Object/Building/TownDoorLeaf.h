#pragma once

#include "GameFramework/Actor.h"
#include "TownDoorLeaf.generated.h"

class ATownCharacterBase;
class ATownDoor;
class UStaticMesh;
class UStaticMeshComponent;

// The front door of a building while it is in use. Stands in for the model of the building, which has its door painted
// shut, and gives the building back once the door has closed. Every door has its own, whoever goes through it.
UCLASS(NotBlueprintable, NotPlaceable, Transient)
class SUBPROJECT_API ATownDoorLeaf : public AActor
{
    GENERATED_BODY()
public:
    ATownDoorLeaf();

    // Keeps the door open for at least this long. It closes by itself, also when nobody comes through after all.
    // Null for a building without a door to open.
    static ATownDoorLeaf* Hold(ATownDoor& Door,float Seconds,bool bOpenAlready=false);
    // Somebody tries a door that stays shut.
    static void Rattle(ATownDoor& Door);
    static ATownDoorLeaf* Find(const ATownDoor& Door);
    // The open building and its door. Loaded ahead so that the first visit does not stutter.
    static TArray<UStaticMesh*> Art(const ATownDoor& Door);
    // On the doorstep, as far as a visitor can walk.
    static FVector Step(const ATownDoor& Door);

    // Walks somebody up the doorstep while the door opens.
    void Usher(ATownCharacterBase& Guest);
    // 0 is shut, 1 is wide open.
    float Opening() const { return Open; }
    const ATownDoor* Door() const { return Front.Get(); }
    bool IsHeldOpen() const;
    bool IsRattling() const;

    virtual void Tick(float Seconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Building;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Leaf;

    TWeakObjectPtr<ATownDoor> Front;
    TArray<TWeakObjectPtr<ATownCharacterBase>> Guests;
    double CloseAt=0;
    double StillAt=0;
    float Open=0;
    // Which way the leaf lies from its hinge.
    float Side=1;

    static ATownDoorLeaf* Get(ATownDoor& Door);
    void Pose();
};
