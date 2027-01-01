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
class UTownPassComponent;
struct FTownPass;

DECLARE_DELEGATE_RetVal_TwoParams(bool,FTownFurnishRoom,FName,ATownGrid*);
DECLARE_MULTICAST_DELEGATE(FTownVacateRoom);
DECLARE_MULTICAST_DELEGATE_OneParam(FTownRoomEntered,FName);
DECLARE_DELEGATE_RetVal_ThreeParams(bool,FTownAdmitVisitor,ATownCharacterBase*,FName,FText&);

// Streams the rooms people are in. The host keeps one open for everybody who is indoors, because it decides what happens there.
// A guest's computer opens only the guest's own. Passages lead from one room of a building to the next.
// The pawns, their ASCs and the island stay in the same world.
UCLASS()
class SUBPROJECT_API UTownRoomSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    virtual void Deinitialize() override;

    // These three are about whoever plays on this computer.
    UFUNCTION(BlueprintPure, Category="Housing")
    bool IsChangingRooms() const { return bInTransit; }

    UFUNCTION(BlueprintPure, Category="Housing")
    FName CurrentAddress() const { return Inside; }

    UFUNCTION(BlueprintPure, Category="Housing")
    ATownGrid* CurrentGrid() const { return GridOf(Inside); }

    FText RoomName() const;
    FText RoomTitle() const;

    // Where anybody is. On a guest's computer only the guest is known.
    FName AddressOf(const ATownCharacterBase* User) const;
    // The floor of an open room, of the island without an address, or null for a room nobody is in.
    ATownGrid* GridOf(FName Address) const;
    // Somebody is in there.
    bool IsOccupied(FName Address) const;

    bool HasAddress(FName Address) const { return Origins.Contains(Address); }
    // A room behind another room. It has passages instead of a front step.
    bool IsWing(FName Address) const { return Wings.Contains(Address); }

    // A room has been built and wants its furniture.
    FTownFurnishRoom FurnishRoom;
    // The first person is in, and the last one has left. The room still stands.
    FTownRoomEntered OnOccupied;
    FTownRoomEntered OnEmptied;
    // What this computer shows: the player leaves a room, or has come into one.
    FTownVacateRoom OnVacateRoom;
    FTownRoomEntered OnEntered;
    // The player on this computer is on the way through a door, which a guest hears a little after asking.
    FTownVacateRoom OnSetOut;
    // Asked before a door opens. Unbound means every door is open.
    FTownAdmitVisitor Admit;

    // Pickups live in the persistent world. Only an address and local position go to disk.
    FName ToLocalPosition(FVector& Position) const;
    bool ToWorldPosition(FName Address, FVector& Position) const;

    // Called by the pass of each guest. The first runs on the guest's computer, the second on the host's.
    void OnPass(UTownPassComponent& Pass);
    void OnReady(UTownPassComponent& Pass,int32 Trip,bool bBuilt);

private:
    struct FRoom
    {
        TWeakObjectPtr<ULevelStreamingDynamic> Stream;
        TWeakObjectPtr<ATownGrid> Grid;
        bool bFailed = false;
        bool bOccupied = false;
    };
    // Somebody who is indoors.
    struct FStay
    {
        TWeakObjectPtr<ATownCharacterBase> User;
        FName At;
        // The door on the island that leads back out.
        TWeakObjectPtr<ATownDoor> Front;
        FVector ReturnPoint = FVector::ZeroVector;
        FRotator ReturnFacing = FRotator::ZeroRotator;
    };
    // Somebody between two rooms.
    struct FTrip
    {
        TWeakObjectPtr<ATownCharacterBase> User;
        int32 Number = 0;
        // None leads back to the island.
        FName To;
        FText Title;
        TWeakObjectPtr<ATownDoor> Front;
        double Deadline = 0.;
        // Plays on another computer.
        bool bAway = false;
        // The traveller's own screen is dark, and on a guest's computer the room is built.
        bool bReady = false;
        bool bAsked = false;
    };
    enum class EBuilt : uint8 { Waiting, Ready, Failed };

    TMap<FName,FVector> Origins;
    TSet<FName> Wings;
    TWeakObjectPtr<ATownGrid> Island;
    // The room map this world was opened with, in the editor.
    TWeakObjectPtr<ATownGrid> Preview;
    TMap<FName,FRoom> Open;
    TArray<FStay> Stays;
    TArray<FTrip> Trips;
    UPROPERTY()
    TArray<TObjectPtr<UStaticMesh>> DoorArt;
    FName Inside;
    FText Title;
    bool bInTransit = false;
    // This computer shows somebody else's island. Their computer decides who goes where.
    bool bGuest = false;
    FTimerHandle Timer;
    FTimerHandle Watch;

    FStay* StayOf(const ATownCharacterBase* User);
    FTrip* TripOf(const ATownCharacterBase* User);
    ATownDoor* FrontOf(FName Address) const;

    bool Use(ATownCharacterBase* User, UTownInteractionPoint* Point);
    bool OpenRoom(FName Address,const TSoftObjectPtr<UWorld>& Interior);
    EBuilt Build(FName Address);
    // The player on this computer sets out. The screen turns dark, through the opening door if there is one.
    void SetOut(const FTrip& Trip);
    void StartFade();
    void Darkened();
    // Moves everybody on who can be moved, and closes the rooms nobody needs.
    void Tend();
    void TendGuest();
    // False when there was no room to stand.
    bool Arrive(const FTrip& Trip,const FTownPass* Decided=nullptr);
    void End(const FTrip& Trip,bool bArrived);
    void Leave(ATownCharacterBase& User,bool bHere);
    void Enter(ATownCharacterBase& User,const FTrip& Trip);
    void Sweep();
    static void Close(FRoom& Room);
    void FinishFade(bool bSuccess);
};
