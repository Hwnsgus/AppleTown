#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "Town/Decoration/TownDecorationTypes.h"
#include "TownDecorationSubsystem.generated.h"

class ATownCharacterBase;
class ATownFurniture;
class ATownGrid;
class ATownPathLayer;
class UStaticMesh;
class UMaterialInterface;

DECLARE_MULTICAST_DELEGATE(FTownLayoutChanged);

// Owns tile occupancy and transfers between the shared bag, island and addressed rooms.
UCLASS()
class SUBPROJECT_API UTownDecorationSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void OnWorldBeginPlay(UWorld& World) override;
    virtual void Deinitialize() override;

    ATownGrid* IslandGrid() const { return Island.Grid.Get(); }
    ATownGrid* ActiveGrid() const { return Active().Grid.Get(); }
    bool IsIndoors() const { return &Active()!=&Island; }
    UMaterialInterface* FurnitureFinish() const;
    // What everything indoors is painted with.
    UMaterialInterface* RoomFinish() const { return InteriorPaint; }
    bool IsAvailable() const;
    bool FreeSoil(FIntPoint Cell,bool bRestore=false,const APawn* Planter=nullptr) const;
    FTownFurnishing At(FIntPoint Cell) const;
    FTownFurnishing FromActor(const AActor* Actor) const;
    // Island queries keep working while the player is inside a house.
    FTownFurnishing IslandPiece(FIntPoint Cell) const;
    ETownPath IslandPath(FIntPoint Cell) const { return Paths.FindRef(Cell); }
    const TMap<FIntPoint,ETownPath>& IslandPaths() const { return Paths; }
    // The same for any place that is open now: the address of a room somebody is in, or none for the island.
    TArray<FTownFurnishing> Pieces(FName Address) const;
    FTownFurnishing PieceAt(FName Address,FIntPoint Cell) const;
    FTransform PieceTransform(FName Address,const FTownFurnishing& Piece) const;
    AActor* PieceActor(FName Address,FIntPoint Anchor) const;
    // In front of a door or a counter, where nothing may stand.
    bool IsReserved(FName Address,FIntPoint Cell) const;
    ETownPath PathAt(FIntPoint Cell) const { return IsIndoors() ? ETownPath::Grass : Paths.FindRef(Cell); }
    ETownEditResult CanPlace(const FTownFurnishing& Piece) const;
    ETownEditResult PreviewRotation(FIntPoint Cell,FTownFurnishing& Rotated) const;
    ETownEditResult CanPaint(FIntPoint Cell, ETownPath Type) const;
    // Indoors the storage at home is shared with the bag. The island only takes from the bag.
    int32 Stored(const ATownCharacterBase* User, FName Item) const;
    int32 Available(const ATownCharacterBase* User, FName Item) const;
    ETownEditResult CanTake(const ATownCharacterBase* User,const FTownFurnishing& Piece) const;
    // Without a slot the piece comes out of the storage.
    ETownEditResult Place(ATownCharacterBase* User, int32 Slot, const FTownFurnishing& Piece);
    ETownEditResult Rotate(FIntPoint Cell);
    // Back into the bag, or into the storage when a full bag is indoors.
    ETownEditResult Take(ATownCharacterBase* User, FIntPoint Cell);
    ETownEditResult Paint(FIntPoint Cell, ETownPath Type);
    // Zero while nothing was ever placed in a room that is closed now.
    FIntPoint RoomSize(FName Address) const;
    // Returns every piece touching these cells of a room to the bag, or none of them. The room may be closed.
    ETownEditResult TakeFrom(ATownCharacterBase* User, FName Address, const TSet<FIntPoint>& Cells);

    // On the host's computer, for a guest who may decorate, in the place where that guest is. See UTownGuestEditSubsystem.
    // A new piece stays untouchable until Settle says whether the guest has handed it over.
    ETownEditResult PlaceFor(ATownCharacterBase& Guest,const FTownFurnishing& Piece,FName& Address);
    void Settle(FName Address,FIntPoint Cell,bool bKeep);
    // Their own pieces of this visit go back to their bag, everybody else's to the host's storage.
    ETownEditResult TakeFor(ATownCharacterBase& Guest,ATownCharacterBase& Host,FIntPoint Cell,FName& Item,bool& bOwn);
    ETownEditResult RotateFor(const ATownCharacterBase& Guest,FIntPoint Cell);
    ETownEditResult PaintFor(const ATownCharacterBase& Guest,FIntPoint Cell,ETownPath Type);
    // A piece a guest could not take after all: into the storage, the bag, or any free spot on the island.
    bool GiveBack(ATownCharacterBase& Host,FName Item);

    FTransform Pose(const FTownFurnishing& Piece) const;
    UStaticMesh* FurnitureMesh(FName Item) const;
    UStaticMesh* PathMesh(FIntPoint Cell, ETownPath Type, FTransform& Transform) const;

    // Cells of a room taken by something built in, such as a shop counter. Saved furniture is never refused for it.
    void SetFixture(FName Address,const TSet<FIntPoint>& Cells) { Fixtures.Add(Address,Cells); }

    // Notes the doorsteps and the water of the island again, after the village moved.
    void Survey();

    FTownLayoutChanged OnChanged;
    FTownIslandLayout Snapshot() const;
    bool Restore(const FTownIslandLayout& Layout);
    // Lifts everything out of a saved island that now stands where new scenery was built. Returns the furniture.
    TArray<FName> MakeRoom(FTownIslandLayout& Layout) const;
    // The nearest open tile for something small that now lies inside new scenery.
    FVector ClearSpot(const FVector& Position) const;

private:
    // Only the island and the rooms people are in need collision and tile indices.
    struct FFloor
    {
        FName Address;
        TWeakObjectPtr<ATownGrid> Grid;
        FIntPoint RoomBounds = FIntPoint::ZeroValue;
        // In front of the passages to other rooms.
        TSet<FIntPoint> Doorways;
        bool bFrontStep = true;
        bool bUseResidentFurniture = false;
        TSet<FIntPoint> ResidentAnchors;
        TMap<FIntPoint,FTownFurnishing> Pieces;
        TMap<FIntPoint,FIntPoint> Occupants;
        TMap<FIntPoint,TWeakObjectPtr<ATownFurniture>> Visuals;
    };
    FFloor Island;
    TMap<FName,FFloor> Rooms;
    TMap<FName,FTownRoomLayout> Unloaded;
    TMap<FName,TSet<FIntPoint>> Fixtures;
    // Pieces that guests have brought during this visit, by room and anchor. Not saved: what stays belongs to the host.
    struct FGift
    {
        TWeakObjectPtr<const ATownCharacterBase> Giver;
        bool bPending = false;
    };
    TMap<TPair<FName,FIntPoint>,FGift> Gifts;
    bool IsPending(const FFloor& Floor,FIntPoint Anchor) const;
    // Where the player on this computer is.
    const FFloor& Active() const;
    FFloor& Active() { return const_cast<FFloor&>(AsConst(*this).Active()); }
    FFloor* FloorOf(const ATownCharacterBase& User);
    const FFloor* FloorAt(FName Address) const { return Address.IsNone() ? &Island : Rooms.Find(Address); }
    bool InRoom(const FFloor& Floor,FIntPoint Tile,bool bRestore) const;

    TWeakObjectPtr<ATownPathLayer> Surface;
    TMap<FIntPoint,ETownPath> Paths;
    TSet<FIntPoint> Entrances;
    TSet<FIntPoint> Water;
    bool bEditing = false;

    UPROPERTY()
    TMap<FName,TObjectPtr<UStaticMesh>> Meshes;
    UPROPERTY()
    TObjectPtr<UMaterialInterface> InteriorPaint;

    bool Enter(FName Address,ATownGrid* Grid);
    void Leave(FName Address);
    static void Capture(const FFloor& Room,TMap<FName,FTownRoomLayout>& Out);
    bool ValidateRoom(FName Address,const FTownRoomLayout& Layout) const;
    // Where the same piece already stands on the old floor, its actor is used again.
    bool Stage(FFloor& Floor,const TArray<FTownFurnishing>& Furniture,const FFloor* Old=nullptr);
    // Stages a saved room, moving pieces that a later fixture now covers.
    bool Settle(FFloor& Floor,const TArray<FTownFurnishing>& Furniture);
    void FurnishHome(FFloor& Floor,const FFloor* Old=nullptr);
    void Clear(FFloor& Floor,bool bDestroy=true);
    ETownEditResult CheckSpace(const FFloor& Floor,FIntPoint Cell,FIntPoint Size,bool bFurniture,bool bRestore,const APawn* Planter=nullptr) const;
    ETownEditResult CheckPiece(const FFloor& Floor,const FTownFurnishing& Piece,bool bRotate,bool bRestore) const;
    bool ValidUser(const ATownCharacterBase* User) const;
    void Record(FFloor& Floor,const FTownFurnishing& Piece,ATownFurniture* Visual);
    void Forget(FFloor& Floor,FIntPoint Anchor,bool bDestroy);
    ETownEditResult CheckTurn(const FFloor& Floor,FIntPoint Cell,FTownFurnishing& Rotated) const;
    ETownEditResult Turn(FFloor& Floor,FIntPoint Cell);
    ETownEditResult Pave(FIntPoint Cell,ETownPath Type);
    void DrawPath(FIntPoint Cell);
    ATownFurniture* Spawn(const FFloor& Floor,const FTownFurnishing& Piece) const;
    ATownFurniture* Build(const FFloor& Floor,const FTownFurnishing& Piece,const FFloor* Old) const;
    // Leaves alone what the other floor shows as well.
    static void Spare(FFloor& Floor,const FFloor& Other);
    void Replace(FFloor& Old,FFloor&& Next);
    UFUNCTION()
    void ReplaceVisual(AActor* Destroyed);
};
