#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Decoration/TownResidentInteriors.h"
#include "Town/Harvest/TownGardenSubsystem.h"
#include "Components/PrimitiveComponent.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Inventory/TownStorageComponent.h"
#include "Engine/Level.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/PlayerStart.h"
#include "NPC/Service/TownServiceNPC.h"
#include "Object/Building/TownCafe.h"
#include "Object/Building/TownDoor.h"
#include "Object/Building/TownStall.h"
#include "Object/Collectible/TownPickup.h"
#include "Object/Collectible/TownPond.h"
#include "Object/Furniture/TownFurniture.h"
#include "Town/Decoration/TownPathLayer.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Environment/TownIslandSubsystem.h"
#include "Town/Housing/TownRoomSubsystem.h"

namespace TownLayout
{
const FIntPoint Sides[]={{0,-1},{1,0},{0,1},{-1,0}};

template<typename Fn>
void Visit(const FTownFurnishing& Piece,Fn Function)
{
    const auto Size=Piece.Size();
    for (int32 Y=0;Y<Size.Y;++Y)
        for (int32 X=0;X<Size.X;++X)
            Function(Piece.Cell+FIntPoint(X,Y));
}

void Reserve(const ATownGrid& Grid,TSet<FIntPoint>& Cells,FVector Position,double Radius)
{
    FIntPoint Center;
    if (!Grid.WorldToCell(Position,Center)) return;
    const double Half=Grid.TileCm*.5;
    const int32 Reach=FMath::CeilToInt(Radius/Grid.TileCm)+1;
    for (int32 Y=-Reach;Y<=Reach;++Y)
        for (int32 X=-Reach;X<=Reach;++X)
        {
            const auto Cell=Center+FIntPoint(X,Y);
            const auto Delta=Grid.GetActorTransform().InverseTransformVector(Position-Grid.CellCenter(Cell)).GetAbs();
            if (FMath::Square(FMath::Max(0.,Delta.X-Half))+FMath::Square(FMath::Max(0.,Delta.Y-Half))
                < FMath::Square(Radius)) Cells.Add(Cell);
        }
}

UStaticMesh* Mesh(const TCHAR* Folder,FName Art)
{
    const FString Name=Art.ToString();
    return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/SubProject/%s/SM_%s.SM_%s"),Folder,*Name,*Name));
}

// The centered front step spans two columns. Keep both the threshold and the
// arrival point free, even when one end of a rotated piece crosses them.
bool AtDoor(FIntPoint Tile,FIntPoint Dimensions)
{
    return Tile.Y>=Dimensions.Y-2 && FMath::Abs(Tile.X*2+1-Dimensions.X)<=1;
}

FTransform Pose(const ATownGrid& Grid,const FTownFurnishing& Piece)
{
    const auto Far=Piece.Cell+Piece.Size()-FIntPoint(1,1);
    const FVector Center=(Grid.CellCenter(Piece.Cell)+Grid.CellCenter(Far))*.5;
    return FTransform(Grid.GetActorQuat()*FRotator(0,180+90*Piece.Turns,0).Quaternion(),Center,FVector(Grid.TileCm/100.f));
}
}

void UTownDecorationSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    auto* Housing=Collection.InitializeDependency<UTownRoomSubsystem>();
    Housing->FurnishRoom.BindUObject(this,&ThisClass::Enter);
    Housing->OnEmptied.AddUObject(this,&ThisClass::Leave);
}

void UTownDecorationSubsystem::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    ATownGrid* Grid=nullptr;
    bool bPreview=false;
    for (AActor* Actor : World.PersistentLevel->Actors)
    {
        if (auto* Door=Cast<ATownDoor>(Actor); Door && (Door->bExit || Door->bPassage)) bPreview=true;
        if (auto* Found=Cast<ATownGrid>(Actor)) Grid=Found;
    }
    if (!Grid) return;
    for (const auto& Spec : TownItems::Catalog())
        if (Spec.IsFurniture()) Meshes.Add(Spec.Id,TownLayout::Mesh(TEXT("Object/Furniture"),Spec.Art));
    InteriorPaint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SubProject/Core/Art/M_Interior.M_Interior"));
    if (bPreview)
    {
        Enter(TEXT("Preview"),Grid);
        return;
    }
    Island.Grid=Grid;
    Survey();
    for (FName Art : {FName("PathEarth"),FName("PathEarthEnd"),FName("PathEarthTurn"),
        FName("PathEarthFill"),FName("PathStone"),FName("PathDeck")})
        Meshes.Add(Art,TownLayout::Mesh(TEXT("Town/Decoration"),Art));
    Surface=World.SpawnActor<ATownPathLayer>();
}

void UTownDecorationSubsystem::Survey()
{
    auto* Grid=Island.Grid.Get();
    if (!Grid) return;
    Entrances.Reset();
    Water.Reset();
    for (AActor* Actor : GetWorld()->PersistentLevel->Actors)
    {
        if (auto* Door=Cast<ATownDoor>(Actor))
            TownLayout::Reserve(*Grid,Entrances,Door->Landing(),54.);
        if (auto* Stall=Cast<ATownStall>(Actor))
            TownLayout::Reserve(*Grid,Entrances,Stall->Landing(),54.);
        if (auto* Cafe=Cast<ATownCafe>(Actor))
        {
            for (const FVector& Place : Cafe->StaffLane()) TownLayout::Reserve(*Grid,Entrances,Place,40.);
            for (int32 I=0;I<ATownCafe::Seats;++I) TownLayout::Reserve(*Grid,Entrances,Cafe->CustomerSpot(I),40.);
        }
        if (auto* NPC=Cast<ATownServiceNPC>(Actor))
            for (const float Step : {0.f,100.f}) TownLayout::Reserve(*Grid,Entrances,NPC->GetActorLocation()+NPC->GetActorForwardVector()*Step,40.);
        if (auto* Start=Cast<APlayerStart>(Actor))
            TownLayout::Reserve(*Grid,Entrances,Start->GetActorLocation(),48.);
        if (auto* Pond=Cast<ATownPond>(Actor))
            TownLayout::Reserve(*Grid,Water,Pond->GetActorLocation(),
                (Pond->Point->Radius+25.)*Pond->GetActorScale3D().GetAbsMax());
    }
    const auto& River=GetWorld()->GetSubsystem<UTownIslandSubsystem>()->Plan().River;
    if (River.IsEmpty()) return;
    for (int32 Y=0;Y<Grid->Dimensions.Y;++Y)
        for (int32 X=0;X<Grid->Dimensions.X;++X)
        {
            const FIntPoint Cell(X,Y);
            if (River.IsWet(Cell) || River.IsBridge(Cell)) Water.Add(Cell);
            else if (River.IsBridgeEnd(Cell)) Entrances.Add(Cell);
        }
}

void UTownDecorationSubsystem::Deinitialize()
{
    if (auto* Housing=GetWorld()->GetSubsystem<UTownRoomSubsystem>())
    {
        Housing->FurnishRoom.Unbind();
        Housing->OnEmptied.RemoveAll(this);
    }
    OnChanged.Clear();
    for (auto& Pair : Rooms) Clear(Pair.Value,false);
    Rooms.Reset();
    Clear(Island,false);
    Unloaded.Reset();
    Gifts.Reset();
    Meshes.Reset();
    InteriorPaint=nullptr;
    Surface.Reset();
    Super::Deinitialize();
}

bool UTownDecorationSubsystem::Enter(FName Address,ATownGrid* Grid)
{
    if (bEditing || Rooms.Contains(Address) || !IsValid(Grid) || Address.IsNone()) return false;
    TGuardValue<bool> Lock(bEditing,true);
    FFloor Next;
    Next.Grid=Grid;
    Next.Address=Address;
    Next.RoomBounds=Grid->Dimensions;
    Next.bFrontStep=false;
    for (AActor* Actor : Grid->GetLevel()->Actors)
    {
        const auto* Door=Cast<ATownDoor>(Actor);
        if (!Door) continue;
        if (Door->bExit) Next.bFrontStep=true;
        if (Door->bPassage)
            for (const float Step : {45.f,110.f})
                TownLayout::Reserve(*Grid,Next.Doorways,Door->GetActorLocation()+Door->GetActorForwardVector()*Step,48.);
    }
    if (const auto* Saved=Unloaded.Find(Address))
    {
        if (!Settle(Next,Saved->Furniture)) return false;
        Next.bUseResidentFurniture=Saved->bUseResidentFurniture;
        Unloaded.Remove(Address);
    }
    FurnishHome(Next);
    Rooms.Add(Address,MoveTemp(Next));
    return true;
}

void UTownDecorationSubsystem::Leave(FName Address)
{
    auto* Room=Rooms.Find(Address);
    if (!Room) return;
    TGuardValue<bool> Lock(bEditing,true);
    Capture(*Room,Unloaded);
    Clear(*Room);
    Rooms.Remove(Address);
}

void UTownDecorationSubsystem::Capture(const FFloor& Room,TMap<FName,FTownRoomLayout>& Out)
{
    // No personal pieces means no record, just as before. An absent room gets its defaults on entry.
    if (Room.Pieces.Num()==Room.ResidentAnchors.Num()) return;
    auto& Saved=Out.Add(Room.Address);
    // During world teardown the streamed grid can already have been destroyed.
    Saved.Dimensions=Room.RoomBounds;
    Saved.bUseResidentFurniture=Room.bUseResidentFurniture;
    for (const auto& Pair : Room.Pieces)
        if (!Room.ResidentAnchors.Contains(Pair.Key)) Saved.Furniture.Add(Pair.Value);
}

void UTownDecorationSubsystem::FurnishHome(FFloor& Floor,const FFloor* Old)
{
    if (Floor.Address.IsNone() || (!Floor.bUseResidentFurniture && !Floor.Pieces.IsEmpty())) return;
    const auto Defaults=TownResidentInteriors::ForHome(Floor.Address);
    if (Defaults.IsEmpty()) return;
    Floor.bUseResidentFurniture=true;
    // Personal pieces always win, even if a later revision of the design would overlap them.
    for (const auto& Piece : Defaults)
    {
        if (Floor.Occupants.Contains(Piece.Cell) || CheckPiece(Floor,Piece,false,true)!=ETownEditResult::Ok) continue;
        if (auto* Visual=Build(Floor,Piece,Old))
        {
            Record(Floor,Piece,Visual);
            Floor.ResidentAnchors.Add(Piece.Cell);
        }
    }
}

UTownDecorationSubsystem::FFloor* UTownDecorationSubsystem::FloorOf(const ATownCharacterBase& User)
{
    const auto* Housing=GetWorld()->GetSubsystem<UTownRoomSubsystem>();
    return const_cast<FFloor*>(FloorAt(Housing->AddressOf(&User)));
}

bool UTownDecorationSubsystem::IsPending(const FFloor& Floor,FIntPoint Anchor) const
{
    const auto* Gift=Gifts.Find({Floor.Address,Anchor});
    return Gift && Gift->bPending;
}

const UTownDecorationSubsystem::FFloor& UTownDecorationSubsystem::Active() const
{
    const auto* Housing=GetWorld()->GetSubsystem<UTownRoomSubsystem>();
    const auto* Here=Housing ? FloorAt(Housing->CurrentAddress()) : nullptr;
    return Here ? *Here : Island;
}

bool UTownDecorationSubsystem::IsAvailable() const
{
    const auto* Housing=GetWorld()->GetSubsystem<UTownRoomSubsystem>();
    return ActiveGrid() && (IsIndoors() || Surface.IsValid()) && Housing && !Housing->IsChangingRooms() &&
        Housing->CurrentAddress()==Active().Address && Housing->CurrentGrid()==ActiveGrid();
}

UMaterialInterface* UTownDecorationSubsystem::FurnitureFinish() const
{
    return IsIndoors() ? InteriorPaint.Get() : nullptr;
}

bool UTownDecorationSubsystem::ValidUser(const ATownCharacterBase* User) const
{
    return IsValid(User) && User->GetWorld()==GetWorld() && User->IsPlayerControlled() && !User->IsVisitor() && !User->IsActorBeingDestroyed();
}

FTownFurnishing UTownDecorationSubsystem::At(FIntPoint Cell) const
{
    const auto* Anchor=Active().Occupants.Find(Cell);
    return Anchor ? Active().Pieces.FindChecked(*Anchor) : FTownFurnishing{};
}

FTownFurnishing UTownDecorationSubsystem::IslandPiece(FIntPoint Cell) const
{
    const auto* Anchor=Island.Occupants.Find(Cell);
    return Anchor ? Island.Pieces.FindChecked(*Anchor) : FTownFurnishing{};
}

TArray<FTownFurnishing> UTownDecorationSubsystem::Pieces(FName Address) const
{
    TArray<FTownFurnishing> Result;
    if (const auto* Floor=FloorAt(Address)) Floor->Pieces.GenerateValueArray(Result);
    return Result;
}

FTownFurnishing UTownDecorationSubsystem::PieceAt(FName Address,FIntPoint Cell) const
{
    const auto* Floor=FloorAt(Address);
    const auto* Anchor=Floor ? Floor->Occupants.Find(Cell) : nullptr;
    return Anchor ? Floor->Pieces.FindChecked(*Anchor) : FTownFurnishing{};
}

FTransform UTownDecorationSubsystem::PieceTransform(FName Address,const FTownFurnishing& Piece) const
{
    const auto* Floor=FloorAt(Address);
    const auto* Grid=Floor ? Floor->Grid.Get() : nullptr;
    return Grid ? TownLayout::Pose(*Grid,Piece) : FTransform::Identity;
}

AActor* UTownDecorationSubsystem::PieceActor(FName Address,FIntPoint Anchor) const
{
    const auto* Floor=FloorAt(Address);
    return Floor ? Floor->Visuals.FindRef(Anchor).Get() : nullptr;
}

bool UTownDecorationSubsystem::IsReserved(FName Address,FIntPoint Cell) const
{
    const auto* Floor=FloorAt(Address);
    return Floor && (Address.IsNone() ? Entrances.Contains(Cell) : InRoom(*Floor,Cell,false));
}

// A tile of a room that belongs to its doors or to something built in.
bool UTownDecorationSubsystem::InRoom(const FFloor& Floor,FIntPoint Tile,bool bRestore) const
{
    if (Floor.bFrontStep && TownLayout::AtDoor(Tile,Floor.RoomBounds)) return true;
    const auto* Fixture=Fixtures.Find(Floor.Address);
    return !bRestore && (Floor.Doorways.Contains(Tile) || (Fixture && Fixture->Contains(Tile)));
}

FTownFurnishing UTownDecorationSubsystem::FromActor(const AActor* Actor) const
{
    FIntPoint Cell;
    const auto* Grid=ActiveGrid();
    if (!IsValid(Actor) || !Actor->IsA<ATownFurniture>() || !Grid ||
        !Grid->WorldToCell(Actor->GetActorLocation(),Cell)) return {};
    const auto Piece=At(Cell);
    return Active().Visuals.FindRef(Piece.Cell).Get()==Actor ? Piece : FTownFurnishing{};
}

UStaticMesh* UTownDecorationSubsystem::FurnitureMesh(FName Item) const
{
    return Meshes.FindRef(Item);
}

FTransform UTownDecorationSubsystem::Pose(const FTownFurnishing& Piece) const
{
    return ActiveGrid() ? TownLayout::Pose(*ActiveGrid(),Piece) : FTransform::Identity;
}

bool UTownDecorationSubsystem::FreeSoil(FIntPoint Cell,bool bRestore,const APawn* Planter) const
{
    return (bRestore || (!Island.Occupants.Contains(Cell) && !Paths.Contains(Cell))) &&
        CheckSpace(Island,Cell,{1,1},true,bRestore,Planter)==ETownEditResult::Ok;
}

ETownEditResult UTownDecorationSubsystem::CheckSpace(const FFloor& Floor,FIntPoint Cell,FIntPoint Size,bool bFurniture,bool bRestore,const APawn* Planter) const
{
    using E=ETownEditResult;
    const auto* Grid=Floor.Grid.Get();
    // Where the player here is. Guests use the other places that are open.
    if (!Grid || (!bRestore && &Floor==&Active() && !IsAvailable())) return E::Unavailable;
    if (!Grid->IsInEditableBounds(Cell,Size)) return E::Outside;
    for (int32 Y=0;Y<Size.Y;++Y)
        for (int32 X=0;X<Size.X;++X)
        {
            const FIntPoint Tile=Cell+FIntPoint(X,Y);
            if (!Floor.Address.IsNone())
            {
                if (InRoom(Floor,Tile,bRestore)) return E::Reserved;
                continue;
            }
            if (!bRestore && GetWorld()->GetSubsystem<UTownGardenSubsystem>()->Contains(Tile)) return E::Planted;
            if (Water.Contains(Tile)) return E::Terrain;
            if (bFurniture && Entrances.Contains(Tile)) return E::Reserved;
        }

    const double Half=.5*Grid->TileCm;
    const FVector Center=(Grid->CellCenter(Cell)+Grid->CellCenter(Cell+Size-FIntPoint(1,1)))*.5;
    const FVector Extent(Half*Size.Y-.2,Half*Size.X-.2,85);
    const FQuat Frame=Grid->GetActorQuat();
    TArray<FOverlapResult> Hits;
    GetWorld()->OverlapMultiByObjectType(Hits,Center+FVector(0,0,86),Frame,
        FCollisionObjectQueryParams::AllObjects,FCollisionShape::MakeBox(Extent),
        FCollisionQueryParams(SCENE_QUERY_STAT(TownEdit),false,Grid));
    for (const auto& Hit : Hits)
    {
        auto* Actor=Hit.GetActor();
        if (!IsValid(Actor) || Actor->IsA<ATownFurniture>()) continue;
        if (Actor->IsA<APawn>())
        {
            if (bFurniture && !bRestore && Actor!=Planter) return E::Character;
            continue;
        }
        if (Actor->IsA<ATownPickup>())
        {
            if (bFurniture && !bRestore) return E::Pickup;
            continue;
        }
        if (Hit.Component.IsValid() && Hit.Component->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block)
            return E::Terrain;
    }
    // The final check also protects the landing spot of items still in flight.
    if (bEditing && bFurniture && !bRestore)
        for (TActorIterator<ATownPickup> It(GetWorld()); It; ++It)
        {
            if (!It->IsActorTickEnabled()) continue;
            const auto D=Frame.UnrotateVector(It->RestLocation()-Center).GetAbs();
            if (D.X<Extent.X+20 && D.Y<Extent.Y+20) return E::Pickup;
        }
    return E::Ok;
}

ETownEditResult UTownDecorationSubsystem::CheckPiece(const FFloor& Floor,const FTownFurnishing& Piece,bool bRotate,bool bRestore) const
{
    const FIntPoint Size=Piece.Size();
    if (Size.GetMin()<1 || !FurnitureMesh(Piece.Item)) return ETownEditResult::Unavailable;
    auto Result=CheckSpace(Floor,Piece.Cell,Size,true,bRestore);
    if (Result!=ETownEditResult::Ok) return Result;
    TownLayout::Visit(Piece,[&](FIntPoint Cell)
    {
        const auto* Other=Floor.Occupants.Find(Cell);
        if (Other && !(bRotate && *Other==Piece.Cell)) Result=ETownEditResult::Occupied;
    });
    return Result;
}

ETownEditResult UTownDecorationSubsystem::CanPlace(const FTownFurnishing& Piece) const
{
    return CheckPiece(Active(),Piece,false,false);
}

ATownFurniture* UTownDecorationSubsystem::Spawn(const FFloor& Floor,const FTownFurnishing& Piece) const
{
    if (!Floor.Grid.IsValid()) return nullptr;
    FActorSpawnParameters Params;
    Params.OverrideLevel=Floor.Grid->GetLevel();
    auto* Actor=GetWorld()->SpawnActor<ATownFurniture>(Params);
    if (Actor) Actor->Display(FurnitureMesh(Piece.Item),TownLayout::Pose(*Floor.Grid.Get(),Piece),
        Floor.Address.IsNone() ? nullptr : InteriorPaint.Get());
    if (Actor) Actor->Equip(Piece.Item);
    return Actor;
}

ATownFurniture* UTownDecorationSubsystem::Build(const FFloor& Floor,const FTownFurnishing& Piece,const FFloor* Old) const
{
    const auto* Known=Old ? Old->Pieces.Find(Piece.Cell) : nullptr;
    auto* Visual=Known && Known->Item==Piece.Item ? Old->Visuals.FindRef(Piece.Cell).Get() : nullptr;
    return IsValid(Visual) ? Visual : Spawn(Floor,Piece);
}

void UTownDecorationSubsystem::Spare(FFloor& Floor,const FFloor& Other)
{
    for (auto It=Floor.Visuals.CreateIterator();It;++It)
        if (It->Value.IsValid() && Other.Visuals.FindRef(It->Key)==It->Value) It.RemoveCurrent();
}

void UTownDecorationSubsystem::Replace(FFloor& Old,FFloor&& Next)
{
    for (const auto& Pair : Next.Pieces)
    {
        const auto* Known=Old.Pieces.Find(Pair.Key);
        auto* Visual=Next.Visuals.FindRef(Pair.Key).Get();
        // The same one, turned.
        if (Known && !(*Known==Pair.Value) && Visual && Old.Visuals.FindRef(Pair.Key)==Visual)
            Visual->Display(FurnitureMesh(Pair.Value.Item),TownLayout::Pose(*Next.Grid,Pair.Value),Next.Address.IsNone() ? nullptr : InteriorPaint.Get());
    }
    Spare(Old,Next);
    Clear(Old);
    Old=MoveTemp(Next);
}

void UTownDecorationSubsystem::Record(FFloor& Floor,const FTownFurnishing& Piece,ATownFurniture* Visual)
{
    Floor.Pieces.Add(Piece.Cell,Piece);
    TownLayout::Visit(Piece,[&](FIntPoint Cell){ Floor.Occupants.Add(Cell,Piece.Cell); });
    Floor.Visuals.Add(Piece.Cell,Visual);
    if (Visual) Visual->OnDestroyed.AddUniqueDynamic(this,&ThisClass::ReplaceVisual);
}

void UTownDecorationSubsystem::Forget(FFloor& Floor,FIntPoint Anchor,bool bDestroy)
{
    TownLayout::Visit(Floor.Pieces.FindChecked(Anchor),[&](FIntPoint Cell){ Floor.Occupants.Remove(Cell); });
    Floor.Pieces.Remove(Anchor);
    Gifts.Remove({Floor.Address,Anchor});
    if (auto* Visual=Floor.Visuals.FindRef(Anchor).Get())
    {
        Visual->OnDestroyed.RemoveDynamic(this,&ThisClass::ReplaceVisual);
        if (bDestroy) Visual->Destroy();
    }
    Floor.Visuals.Remove(Anchor);
}

void UTownDecorationSubsystem::Clear(FFloor& Floor,bool bDestroy)
{
    for (auto& Pair : Floor.Visuals)
        if (auto* Visual=Pair.Value.Get())
        {
            Visual->OnDestroyed.RemoveDynamic(this,&ThisClass::ReplaceVisual);
            if (bDestroy) Visual->Destroy();
        }
    Floor=FFloor{};
}

void UTownDecorationSubsystem::ReplaceVisual(AActor* Destroyed)
{
    // External actor removal must not delete an owned item or leave an invisible occupied tile.
    if (GetWorld()->bIsTearingDown) return;
    TArray<FFloor*> Floors={&Island};
    for (auto& Pair : Rooms) Floors.Add(&Pair.Value);
    for (FFloor* Floor : Floors)
        for (auto& Pair : Floor->Visuals)
        {
            if (Pair.Value.Get(true)!=Destroyed) continue;
            auto* New=Spawn(*Floor,Floor->Pieces.FindChecked(Pair.Key));
            Pair.Value=New;
            if (New) New->OnDestroyed.AddDynamic(this,&ThisClass::ReplaceVisual);
            return;
        }
}

int32 UTownDecorationSubsystem::Stored(const ATownCharacterBase* User,FName Item) const
{
    const auto* Storage=IsIndoors() && IsValid(User) && !User->IsVisitor() ? User->FindComponentByClass<UTownStorageComponent>() : nullptr;
    return Storage ? Storage->Count(Item) : 0;
}

int32 UTownDecorationSubsystem::Available(const ATownCharacterBase* User,FName Item) const
{
    return IsValid(User) ? User->Inventory->Count(Item)+Stored(User,Item) : 0;
}

ETownEditResult UTownDecorationSubsystem::CanTake(const ATownCharacterBase* User,const FTownFurnishing& Piece) const
{
    using E=ETownEditResult;
    if (!IsValid(User)) return E::Unavailable;
    if (Piece.Item.IsNone()) return E::Empty;
    if (Active().ResidentAnchors.Contains(Piece.Cell)) return E::ResidentOwned;
    if (IsPending(Active(),Piece.Cell)) return E::Unavailable;
    // Only the host knows whose it is and where there is room.
    if (User->IsVisitor()) return E::Ok;
    const auto* Storage=IsIndoors() ? User->FindComponentByClass<UTownStorageComponent>() : nullptr;
    return User->Inventory->CanAdd(Piece.Item) || (Storage && Storage->CanAdd(Piece.Item)) ? E::Ok : E::NoSpace;
}

ETownEditResult UTownDecorationSubsystem::Place(ATownCharacterBase* User,int32 Slot,const FTownFurnishing& Piece)
{
    using E=ETownEditResult;
    if (bEditing || !ValidUser(User)) return E::Unavailable;
    TGuardValue<bool> Lock(bEditing,true);
    const bool bStored=Slot==INDEX_NONE && Stored(User,Piece.Item)>0;
    if (Piece.Item.IsNone() || (!bStored && User->Inventory->GetSlot(Slot).Item!=Piece.Item)) return E::Missing;
    const auto Result=CanPlace(Piece);
    if (Result!=E::Ok) return Result;
    auto* Visual=Spawn(Active(),Piece);
    if (!Visual) return E::Unavailable;
    Record(Active(),Piece,Visual);
    if (!(bStored ? User->FindComponentByClass<UTownStorageComponent>()->TryRemove(Piece.Item) : User->Inventory->RemoveAt(Slot)))
    {
        Forget(Active(),Piece.Cell,true);
        return E::Missing;
    }
    OnChanged.Broadcast();
    return E::Ok;
}

ETownEditResult UTownDecorationSubsystem::PreviewRotation(FIntPoint Cell,FTownFurnishing& Rotated) const
{
    return CheckTurn(Active(),Cell,Rotated);
}

ETownEditResult UTownDecorationSubsystem::CheckTurn(const FFloor& Floor,FIntPoint Cell,FTownFurnishing& Rotated) const
{
    const auto* Anchor=Floor.Occupants.Find(Cell);
    Rotated=Anchor ? Floor.Pieces.FindChecked(*Anchor) : FTownFurnishing{};
    if (Rotated.Item.IsNone()) return ETownEditResult::Empty;
    if (Floor.ResidentAnchors.Contains(Rotated.Cell)) return ETownEditResult::ResidentOwned;
    if (IsPending(Floor,Rotated.Cell)) return ETownEditResult::Unavailable;
    Rotated.Turns=(Rotated.Turns+1)%4;
    return CheckPiece(Floor,Rotated,true,false);
}

ETownEditResult UTownDecorationSubsystem::Rotate(FIntPoint Cell)
{
    using E=ETownEditResult;
    if (bEditing || !IsAvailable() || GetWorld()->GetNetMode()==NM_Client) return E::Unavailable;
    return Turn(Active(),Cell);
}

ETownEditResult UTownDecorationSubsystem::Turn(FFloor& Floor,FIntPoint Cell)
{
    using E=ETownEditResult;
    TGuardValue<bool> Lock(bEditing,true);
    FTownFurnishing Piece;
    const auto Result=CheckTurn(Floor,Cell,Piece);
    if (Result!=E::Ok) return Result;
    auto* Visual=Floor.Visuals.FindRef(Piece.Cell).Get();
    if (!IsValid(Visual)) return E::Unavailable;
    const TPair<FName,FIntPoint> Spot(Floor.Address,Piece.Cell);
    const auto* Known=Gifts.Find(Spot);
    const auto Gift=Known ? TOptional<FGift>(*Known) : TOptional<FGift>();
    Forget(Floor,Piece.Cell,false);
    Visual->Display(FurnitureMesh(Piece.Item),TownLayout::Pose(*Floor.Grid,Piece),Floor.Address.IsNone() ? nullptr : InteriorPaint.Get());
    Record(Floor,Piece,Visual);
    if (Gift) Gifts.Add(Spot,*Gift);
    FurnishHome(Floor);
    OnChanged.Broadcast();
    return E::Ok;
}

ETownEditResult UTownDecorationSubsystem::Take(ATownCharacterBase* User,FIntPoint Cell)
{
    using E=ETownEditResult;
    if (bEditing || !ValidUser(User) || !IsAvailable()) return E::Unavailable;
    TGuardValue<bool> Lock(bEditing,true);
    const auto Piece=At(Cell);
    const auto Result=CanTake(User,Piece);
    if (Result!=E::Ok) return Result;
    auto* Visual=Active().Visuals.FindRef(Piece.Cell).Get();
    Forget(Active(),Piece.Cell,false);
    if (!User->Inventory->TryAdd(Piece.Item) &&
        !(IsIndoors() && User->FindComponentByClass<UTownStorageComponent>()->TryAdd(Piece.Item)))
    {
        Record(Active(),Piece,Visual);
        return E::NoSpace;
    }
    if (IsValid(Visual)) Visual->Destroy();
    FurnishHome(Active());
    OnChanged.Broadcast();
    return E::Ok;
}

ETownEditResult UTownDecorationSubsystem::PlaceFor(ATownCharacterBase& Guest,const FTownFurnishing& Piece,FName& Address)
{
    using E=ETownEditResult;
    auto* Floor=FloorOf(Guest);
    if (bEditing || !Floor || !Guest.IsRemoteGuest()) return E::Unavailable;
    TGuardValue<bool> Lock(bEditing,true);
    if (Guest.Inventory->Count(Piece.Item)<1) return E::Missing;
    const auto Result=CheckPiece(*Floor,Piece,false,false);
    if (Result!=E::Ok) return Result;
    auto* Visual=Spawn(*Floor,Piece);
    if (!Visual) return E::Unavailable;
    Record(*Floor,Piece,Visual);
    Address=Floor->Address;
    Gifts.Add({Address,Piece.Cell},{&Guest,true});
    OnChanged.Broadcast();
    return E::Ok;
}

void UTownDecorationSubsystem::Settle(FName Address,FIntPoint Cell,bool bKeep)
{
    const TPair<FName,FIntPoint> Spot(Address,Cell);
    auto* Gift=Gifts.Find(Spot);
    if (!Gift || !Gift->bPending) return;
    Gift->bPending=false;
    if (bKeep) return;
    Gifts.Remove(Spot);
    if (auto* Floor=const_cast<FFloor*>(FloorAt(Address)))
    {
        TGuardValue<bool> Lock(bEditing,true);
        Forget(*Floor,Cell,true);
        FurnishHome(*Floor);
    }
    // The room has closed behind them.
    else if (auto* Saved=Unloaded.Find(Address))
    {
        Saved->Furniture.RemoveAll([&](const FTownFurnishing& Piece){ return Piece.Cell==Cell; });
        if (Saved->Furniture.IsEmpty()) Unloaded.Remove(Address);
    }
    OnChanged.Broadcast();
}

ETownEditResult UTownDecorationSubsystem::TakeFor(ATownCharacterBase& Guest,ATownCharacterBase& Host,FIntPoint Cell,FName& Item,bool& bOwn)
{
    using E=ETownEditResult;
    auto* Floor=FloorOf(Guest);
    auto* Storage=Host.FindComponentByClass<UTownStorageComponent>();
    if (bEditing || !Floor || !Storage || !Guest.IsRemoteGuest()) return E::Unavailable;
    TGuardValue<bool> Lock(bEditing,true);
    const auto* Anchor=Floor->Occupants.Find(Cell);
    if (!Anchor) return E::Empty;
    const auto Piece=Floor->Pieces.FindChecked(*Anchor);
    if (Floor->ResidentAnchors.Contains(Piece.Cell)) return E::ResidentOwned;
    if (IsPending(*Floor,Piece.Cell)) return E::Unavailable;
    const auto* Gift=Gifts.Find({Floor->Address,Piece.Cell});
    Item=Piece.Item;
    bOwn=Gift && Gift->Giver==&Guest;
    if (bOwn ? !Guest.Inventory->CanAdd(Item) : !Storage->CanAdd(Item)) return bOwn ? E::NoSpace : E::HostFull;
    Forget(*Floor,Piece.Cell,true);
    verify(bOwn ? Guest.Inventory->TryAdd(Item) : Storage->TryAdd(Item));
    FurnishHome(*Floor);
    OnChanged.Broadcast();
    return E::Ok;
}

ETownEditResult UTownDecorationSubsystem::RotateFor(const ATownCharacterBase& Guest,FIntPoint Cell)
{
    auto* Floor=FloorOf(Guest);
    return bEditing || !Floor || !Guest.IsRemoteGuest() ? ETownEditResult::Unavailable : Turn(*Floor,Cell);
}

ETownEditResult UTownDecorationSubsystem::PaintFor(const ATownCharacterBase& Guest,FIntPoint Cell,ETownPath Type)
{
    const bool bArt=Type==ETownPath::Grass || Meshes.FindRef(TownDecoration::PathArt(Type));
    if (bEditing || FloorOf(Guest)!=&Island || !Guest.IsRemoteGuest() || !bArt) return ETownEditResult::Unavailable;
    const auto Result=CheckSpace(Island,Cell,{1,1},false,false);
    return Result==ETownEditResult::Ok ? Pave(Cell,Type) : Result;
}

bool UTownDecorationSubsystem::GiveBack(ATownCharacterBase& Host,FName Item)
{
    auto* Storage=Host.FindComponentByClass<UTownStorageComponent>();
    if ((Storage && Storage->TryAdd(Item)) || Host.Inventory->TryAdd(Item)) return true;
    const auto* Grid=Island.Grid.Get();
    if (!Grid) return false;
    const FIntPoint First=Grid->EditableStart();
    for (int32 I=0;I<Grid->Editable.X*Grid->Editable.Y;++I)
    {
        const FTownFurnishing Piece{Item,First+FIntPoint(I%Grid->Editable.X,I/Grid->Editable.X),0};
        if (CheckPiece(Island,Piece,false,false)!=ETownEditResult::Ok) continue;
        auto* Visual=Spawn(Island,Piece);
        if (!Visual) return false;
        Record(Island,Piece,Visual);
        OnChanged.Broadcast();
        return true;
    }
    return false;
}

FIntPoint UTownDecorationSubsystem::RoomSize(FName Address) const
{
    if (const auto* Room=Rooms.Find(Address)) return Room->RoomBounds;
    const auto* Saved=Unloaded.Find(Address);
    return Saved ? Saved->Dimensions : FIntPoint::ZeroValue;
}

ETownEditResult UTownDecorationSubsystem::TakeFrom(ATownCharacterBase* User,FName Address,const TSet<FIntPoint>& Cells)
{
    using E=ETownEditResult;
    if (bEditing || !ValidUser(User) || Address.IsNone()) return E::Unavailable;
    TGuardValue<bool> Lock(bEditing,true);
    auto* Room=Rooms.Find(Address);
    auto* Saved=Room ? nullptr : Unloaded.Find(Address);
    TArray<FTownFurnishing> All;
    if (Room) Room->Pieces.GenerateValueArray(All);
    else if (Saved) All=Saved->Furniture;
    TArray<FTownFurnishing> Lifted;
    for (const auto& Piece : All)
    {
        bool bTouches=false;
        TownLayout::Visit(Piece,[&](FIntPoint Cell){ bTouches|=Cells.Contains(Cell); });
        if (!bTouches) continue;
        if (Room && Room->ResidentAnchors.Contains(Piece.Cell)) return E::ResidentOwned;
        if (const auto* Gift=Gifts.Find({Address,Piece.Cell}); Gift && Gift->bPending) return E::Unavailable;
        Lifted.Add(Piece);
    }
    if (Lifted.IsEmpty()) return E::Ok;
    auto* Spare=NewObject<UTownInventoryComponent>();
    verify(Spare->Restore(User->Inventory->Snapshot()));
    for (const auto& Piece : Lifted) if (!Spare->TryAdd(Piece.Item)) return E::NoSpace;
    for (const auto& Piece : Lifted)
    {
        if (Room) Forget(*Room,Piece.Cell,true);
        else Saved->Furniture.RemoveAll([&](const FTownFurnishing& Other){ return Other.Cell==Piece.Cell; });
        Gifts.Remove({Address,Piece.Cell});
    }
    if (Saved && Saved->Furniture.IsEmpty()) Unloaded.Remove(Address);
    if (Room) FurnishHome(*Room);
    verify(User->Inventory->Restore(Spare->Snapshot()));
    OnChanged.Broadcast();
    return E::Ok;
}

UStaticMesh* UTownDecorationSubsystem::PathMesh(FIntPoint Cell,ETownPath Type,FTransform& Transform) const
{
    const auto* Grid=IslandGrid();
    if (!Grid || Type==ETownPath::Grass) return nullptr;
    FName Art=TownDecoration::PathArt(Type);
    int32 Turns=0;
    if (Type==ETownPath::Earth)
    {
        // A cap connects north. A bend connects north and east. Rotate in quarter turns.
        bool Joined[4];
        int32 Count=0;
        for (int32 I=0;I<4;++I)
        {
            Joined[I]=Paths.Contains(Cell+TownLayout::Sides[I]);
            Count+=Joined[I];
        }
        if (Count>0) Art=TEXT("PathEarthFill");
        for (int32 I=0;I<4;++I)
        {
            if (!Joined[I]) continue;
            if (Count==1) { Art=TEXT("PathEarthEnd"); Turns=I; break; }
            if (Count==2 && Joined[(I+1)%4]) { Art=TEXT("PathEarthTurn"); Turns=I; break; }
        }
    }
    Transform=FTransform(Grid->GetActorQuat()*FRotator(0,90*Turns,0).Quaternion(),
        Grid->CellCenter(Cell),FVector(Grid->TileCm/100.f));
    return Meshes.FindRef(Art);
}

void UTownDecorationSubsystem::DrawPath(FIntPoint Cell)
{
    FTransform Transform=FTransform::Identity;
    auto* Mesh=PathMesh(Cell,Paths.FindRef(Cell),Transform);
    Surface->Display(Cell,Mesh,Transform);
}

ETownEditResult UTownDecorationSubsystem::CanPaint(FIntPoint Cell,ETownPath Type) const
{
    if (IsIndoors() || (Type!=ETownPath::Grass && !Meshes.FindRef(TownDecoration::PathArt(Type))))
        return ETownEditResult::Unavailable;
    return CheckSpace(Island,Cell,{1,1},false,false);
}

ETownEditResult UTownDecorationSubsystem::Paint(FIntPoint Cell,ETownPath Type)
{
    using E=ETownEditResult;
    if (bEditing || GetWorld()->GetNetMode()==NM_Client) return E::Unavailable;
    const auto Result=CanPaint(Cell,Type);
    return Result==E::Ok ? Pave(Cell,Type) : Result;
}

ETownEditResult UTownDecorationSubsystem::Pave(FIntPoint Cell,ETownPath Type)
{
    using E=ETownEditResult;
    TGuardValue<bool> Lock(bEditing,true);
    if (Type==IslandPath(Cell)) return E::Ok;
    if (Type==ETownPath::Grass) Paths.Remove(Cell);
    else Paths.Add(Cell,Type);
    DrawPath(Cell);
    for (const auto Side : TownLayout::Sides)
        if (IslandPath(Cell+Side)==ETownPath::Earth) DrawPath(Cell+Side);
    OnChanged.Broadcast();
    return E::Ok;
}

FTownIslandLayout UTownDecorationSubsystem::Snapshot() const
{
    FTownIslandLayout Layout;
    Island.Pieces.GenerateValueArray(Layout.Furniture);
    Layout.Paths=Paths;
    Layout.Rooms=Unloaded;
    for (const auto& Pair : Rooms) Capture(Pair.Value,Layout.Rooms);
    return Layout;
}

bool UTownDecorationSubsystem::ValidateRoom(FName Address,const FTownRoomLayout& Layout) const
{
    // No streaming, actor pointers or world-space transforms are needed for a closed house.
    const auto* Housing=GetWorld()->GetSubsystem<UTownRoomSubsystem>();
    if (!Housing->HasAddress(Address)) return false;
    const bool bFrontStep=!Housing->IsWing(Address);
    const auto Size=Layout.Dimensions;
    if (Size.GetMin()<=0 || Size.GetMax()>10000 || Layout.Furniture.Num()>Size.X*Size.Y) return false;
    TSet<FIntPoint> Used;
    for (const auto& Piece : Layout.Furniture)
    {
        const FIntPoint D=Piece.Size();
        if (D.GetMin()<=0 || !FurnitureMesh(Piece.Item) || Piece.Cell.GetMin()<0 ||
            Piece.Cell.X>Size.X-D.X || Piece.Cell.Y>Size.Y-D.Y) return false;
        bool bBlocked=false;
        TownLayout::Visit(Piece,[&](FIntPoint Cell)
        {
            bBlocked|=Used.Contains(Cell) || (bFrontStep && TownLayout::AtDoor(Cell,Size));
            Used.Add(Cell);
        });
        if (bBlocked) return false;
    }
    return true;
}

bool UTownDecorationSubsystem::Stage(FFloor& Floor,const TArray<FTownFurnishing>& Furniture,const FFloor* Old)
{
    for (const auto& Piece : Furniture)
    {
        if (CheckPiece(Floor,Piece,false,true)==ETownEditResult::Ok)
        {
            if (auto* Visual=Build(Floor,Piece,Old))
            {
                Record(Floor,Piece,Visual);
                continue;
            }
        }
        if (Old) Spare(Floor,*Old);
        Clear(Floor);
        return false;
    }
    return true;
}

bool UTownDecorationSubsystem::Settle(FFloor& Floor,const TArray<FTownFurnishing>& Furniture)
{
    // A room can gain fixtures after it was decorated. Only the pieces under them move, to the nearest gap.
    TArray<FTownFurnishing> Kept,Moved;
    for (const auto& Piece : Furniture)
        (CheckSpace(Floor,Piece.Cell,Piece.Size(),true,true)==ETownEditResult::Terrain ? Moved : Kept).Add(Piece);
    if (!Stage(Floor,Kept)) return false;
    const auto* Fixture=Fixtures.Find(Floor.Address);
    for (const auto& Piece : Moved)
    {
        FTownFurnishing Best;
        int32 Near=MAX_int32;
        for (int32 Y=0;Y<Floor.RoomBounds.Y;++Y)
            for (int32 X=0;X<Floor.RoomBounds.X;++X)
            {
                auto Next=Piece;
                Next.Cell={X,Y};
                const int32 Away=(Next.Cell-Piece.Cell).SizeSquared();
                if (Away>=Near) continue;
                bool bFree=true;
                TownLayout::Visit(Next,[&](FIntPoint Cell){ bFree&=!Floor.Doorways.Contains(Cell) && !(Fixture && Fixture->Contains(Cell)); });
                if (!bFree || CheckPiece(Floor,Next,false,true)!=ETownEditResult::Ok) continue;
                Best=Next;
                Near=Away;
            }
        if (Near==MAX_int32)
        {
            Clear(Floor);
            return false;
        }
        if (!Stage(Floor,{Best})) return false;
    }
    return true;
}

TArray<FName> UTownDecorationSubsystem::MakeRoom(FTownIslandLayout& Layout) const
{
    using E=ETownEditResult;
    TArray<FName> Lifted;
    const auto InTheWay=[](E Result){ return Result==E::Terrain || Result==E::Reserved; };
    for (int32 I=Layout.Furniture.Num()-1;I>=0;--I)
    {
        const auto Piece=Layout.Furniture[I];
        if (Piece.Size().GetMin()<1 || !InTheWay(CheckSpace(Island,Piece.Cell,Piece.Size(),true,true))) continue;
        Lifted.Add(Piece.Item);
        Layout.Furniture.RemoveAt(I);
    }
    for (auto It=Layout.Paths.CreateIterator();It;++It)
        if (InTheWay(CheckSpace(Island,It.Key(),{1,1},false,true))) It.RemoveCurrent();
    return Lifted;
}

FVector UTownDecorationSubsystem::ClearSpot(const FVector& Position) const
{
    const auto* Grid=Island.Grid.Get();
    FIntPoint Start;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(TownClearSpot),false,Grid);
    if (!Grid || !Grid->WorldToCell(Position,Start) || !GetWorld()->OverlapAnyTestByObjectType(Position+FVector(0,0,45),FQuat::Identity,
        FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeSphere(8.f),Params)) return Position;
    for (int32 R=1;R<8;++R)
        for (int32 Y=-R;Y<=R;++Y)
            for (int32 X=-R;X<=R;++X)
            {
                const FIntPoint Cell=Start+FIntPoint(X,Y);
                if (FMath::Max(FMath::Abs(X),FMath::Abs(Y))!=R || CheckSpace(Island,Cell,{1,1},false,true)!=ETownEditResult::Ok) continue;
                const FVector Center=Grid->CellCenter(Cell);
                return FVector(Center.X,Center.Y,Position.Z);
            }
    return Position;
}

bool UTownDecorationSubsystem::Restore(const FTownIslandLayout& Layout)
{
    if (bEditing || !IsAvailable() || !Island.Grid.IsValid() || !Surface.IsValid()) return false;
    TGuardValue<bool> Lock(bEditing,true);
    const int32 Max=Island.Grid->Editable.X*Island.Grid->Editable.Y;
    if (Layout.Paths.Num()>Max || Layout.Furniture.Num()>Max) return false;
    for (const auto& Pair : Layout.Rooms)
        if (!ValidateRoom(Pair.Key,Pair.Value)) return false;
    for (const auto& Pair : Layout.Paths)
        if (!Meshes.FindRef(TownDecoration::PathArt(Pair.Value)) ||
            CheckSpace(Island,Pair.Key,{1,1},false,true)!=ETownEditResult::Ok) return false;

    // What stays where it was keeps its actor, so nobody loses the bed they lie in because a chair was moved.
    // Commit only after both visible spaces could be built. Loading a save, even
    // from within a house, must never consume another item from the player's bag.
    FFloor Outside;
    TMap<FName,FFloor> Inside;
    Outside.Grid=Island.Grid;
    if (!Stage(Outside,Layout.Furniture,&Island)) return false;
    for (const auto& Pair : Rooms)
    {
        const auto& Room=Pair.Value;
        auto& Next=Inside.Add(Pair.Key);
        Next.Address=Room.Address;
        Next.Grid=Room.Grid;
        Next.RoomBounds=Room.RoomBounds;
        Next.Doorways=Room.Doorways;
        Next.bFrontStep=Room.bFrontStep;
        const auto* Saved=Layout.Rooms.Find(Pair.Key);
        if (!Saved || Stage(Next,Saved->Furniture,&Room))
        {
            Next.bUseResidentFurniture=Saved && Saved->bUseResidentFurniture;
            FurnishHome(Next,&Room);
            continue;
        }
        for (auto& Built : Inside)
        {
            Spare(Built.Value,Rooms.FindChecked(Built.Key));
            Clear(Built.Value);
        }
        Spare(Outside,Island);
        Clear(Outside);
        return false;
    }
    Gifts.Reset();
    Replace(Island,MoveTemp(Outside));
    for (auto& Pair : Rooms) Replace(Pair.Value,MoveTemp(Inside.FindChecked(Pair.Key)));
    Unloaded=Layout.Rooms;
    for (const auto& Pair : Rooms) Unloaded.Remove(Pair.Key);
    Surface->Clear();
    Paths=Layout.Paths;
    for (const auto& Pair : Paths) DrawPath(Pair.Key);
    return true;
}
