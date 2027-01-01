#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "TownRoomSubsystem.generated.h"

class ATownCharacterBase;
class ATownDoor;
class ATownGrid;
class ATownRoomCamera;
class ULevelStreamingDynamic;
class UStaticMesh;
class UTownInteractionPoint;

DECLARE_DELEGATE_RetVal_TwoParams(bool,FTownFurnishRoom,FName,ATownGrid*);
DECLARE_MULTICAST_DELEGATE(FTownVacateRoom);
DECLARE_MULTICAST_DELEGATE_OneParam(FTownRoomEntered,FName);
DECLARE_DELEGATE_RetVal_ThreeParams(bool,FTownAdmitVisitor,ATownCharacterBase*,FName,FText&);

// Stream one room at a time. Passages lead from one room of a building to the next. The pawn, its ASC and the island stay in the same world.
UCLASS()
class SUBPROJECT_API UTownRoomSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    virtual void Deinitialize() override;

    UFUNCTION(BlueprintPure, Category="Housing")
    bool IsChangingRooms() const { return bInTransit; }

    UFUNCTION(BlueprintPure, Category="Housing")
    FName CurrentAddress() const { return Inside; }

    UFUNCTION(BlueprintPure, Category="Housing")
    ATownGrid* CurrentGrid() const;

    FText RoomName() const;
    FText RoomTitle() const;

    bool HasAddress(FName Address) const { return Origins.Contains(Address); }
    // A room behind another room. It has passages instead of a front step.
    bool IsWing(FName Address) const { return Wings.Contains(Address); }
    FTownFurnishRoom FurnishRoom;
    FTownVacateRoom OnVacateRoom;
    FTownRoomEntered OnEntered;
    // Asked before a door opens. Unbound means every door is open.
    FTownAdmitVisitor Admit;

    // Pickups live in the persistent world. Only an address and local position go to disk.
    FName ToLocalPosition(FVector& Position) const;
    bool ToWorldPosition(FName Address, FVector& Position) const;

private:
    TMap<FName,FVector> Origins;
    TSet<FName> Wings;
    TWeakObjectPtr<ATownGrid> Island;
    TWeakObjectPtr<ATownGrid> Room;
    TWeakObjectPtr<ATownCharacterBase> Visitor;
    TWeakObjectPtr<ATownDoor> Exit;
    // The door on the island that leads back out.
    TWeakObjectPtr<ATownDoor> Front;
    UPROPERTY()
    TArray<TObjectPtr<UStaticMesh>> DoorArt;
    TWeakObjectPtr<ULevelStreamingDynamic> Stream;
    FName Inside;
    FText Title;
    // The room being opened. The current one stays loaded until this one is ready.
    TWeakObjectPtr<ULevelStreamingDynamic> NextStream;
    FName Next;
    FText NextTitle;
    FVector ReturnPoint = FVector::ZeroVector;
    FRotator ReturnFacing = FRotator::ZeroRotator;
    FTimerHandle Timer;
    double Deadline = 0.;
    bool bInTransit = false;

    bool Use(ATownCharacterBase* Player, UTownInteractionPoint* Point);
    void StartFade();
    void FinishTransfer();
    void LeaveToIsland(ATownCharacterBase* User,class APlayerController* PC);
    static void Close(TWeakObjectPtr<ULevelStreamingDynamic>& Level);
    void FinishFade(bool bSuccess);
};
