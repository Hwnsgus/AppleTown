#include "Town/Harvest/TownHarvestSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownGuestSubsystem.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Engine/World.h"
#include "Object/Collectible/TownAppleTree.h"
#include "Object/Collectible/TownCoast.h"
#include "Object/Collectible/TownFishingLine.h"
#include "Object/Collectible/TownPickup.h"
#include "Town/Decoration/TownGuestEditSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "EngineUtils.h"

#define LOCTEXT_NAMESPACE "TownHarvest"

void UTownHarvestSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    auto* Manager = Collection.InitializeDependency<UTownInteractionSubsystem>();
    Manager->ResolveItem.BindUObject(this,&ThisClass::Resolve);
    Manager->OnFishingStage.AddUObject(this,&ThisClass::OnFishingStage);
    Collection.InitializeDependency<UTownGuestSubsystem>()->PutBack.BindWeakLambda(this,[this](ATownCharacterBase* User,FName Item)
    {
        // Furniture does not lie about.
        if (!TownItems::IsPickup(Item)) GetWorld()->GetSubsystem<UTownGuestEditSubsystem>()->GiveBack(Item);
        else if (!SpawnItem(Item,User->GetActorLocation(),Landing(User,User->GetActorForwardVector()*94,Item)))
            UE_LOG(LogTemp,Error,TEXT("%s could not be put back"),*Item.ToString());
    });
}

void UTownHarvestSubsystem::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    for (TActorIterator<ATownGrid> It(&World);It;++It)
    {
        // Only the island has a beach.
        if (It->Beach<=0) continue;
        if (auto* Coast=World.SpawnActor<ATownCoast>(It->GetActorLocation(),It->GetActorRotation()))
            Coast->Surround(FVector2D(It->WalkableSize().Y,It->WalkableSize().X)*.5*It->TileCm);
        break;
    }
}

void UTownHarvestSubsystem::Deinitialize()
{
    if (auto* Manager = GetWorld()->GetSubsystem<UTownInteractionSubsystem>())
    {
        Manager->ResolveItem.Unbind();
        Manager->OnFishingStage.RemoveAll(this);
    }
    Lines.Reset();
    Super::Deinitialize();
}

void UTownHarvestSubsystem::OnFishingStage(FGuid Id, ATownCharacterBase* User, UTownInteractionPoint* Point, FGameplayTag State)
{
    if (State != TownTags::Fishing || !IsValid(User) || !IsValid(Point))
    {
        if (auto* Line = Lines.FindRef(Id).Get()) Line->Destroy();
        Lines.Remove(Id);
        return;
    }
    if (auto* Line = Lines.FindRef(Id).Get())
    {
        if (GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->HasBite(User)) Line->Tug();
        return;
    }
    FVector Center = Point->GetComponentLocation();
    Center.Z = Point->GetOwner()->GetActorLocation().Z;
    const FVector Near = (User->GetActorLocation()-Center).GetSafeNormal2D();
    const FVector Water = Center+Near*(Point->Radius*.43f)+FVector(0,0,8);
    if (auto* Line = GetWorld()->SpawnActor<ATownFishingLine>(Water,FRotator::ZeroRotator))
    {
        Lines.Add(Id,Line);
        Line->CastFrom(User,Water);
    }
}

ATownPickup* UTownHarvestSubsystem::SpawnItem(FName Item, const FVector& Origin,
    const FVector& End, float Delay, bool bInstant)
{
    if (!TownItems::IsPickup(Item) || End.ContainsNaN()) return nullptr;
    auto* Drop = GetWorld()->SpawnActor<ATownPickup>(Origin,FRotator::ZeroRotator);
    if (Drop)
    {
        Drop->Release(Item,End,Delay,bInstant);
        if (!bInstant) OnWorldItemsChanged.Broadcast();
    }
    return Drop;
}

FVector UTownHarvestSubsystem::Landing(ATownCharacterBase* User, const FVector& Offset, FName Item,
    TConstArrayView<FVector> Reserved) const
{
    // Fan out from the collector so a trunk, a fence or the shoreline can't trap the item.
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ItemDrop),false,User);
    const FVector Center = User->GetActorLocation();
    const float Height = TownItems::IsFruit(Item) ? 16.f : 12.f;
    for (float Scale : {1.f, .62f, 0.f})
    {
        for (float Angle : {0.f, 36.f, -36.f, 72.f, -72.f, 108.f, -108.f, 144.f, -144.f, 180.f})
        {
            const FVector Goal = Center + Offset.RotateAngleAxis(Angle,FVector::UpVector)*Scale;
            if (Scale>0.f && Reserved.ContainsByPredicate([Goal](const FVector& Other)
                { return FVector::DistSquared2D(Goal,Other) < 60.f*60.f; })) continue;
            if (GetWorld()->SweepTestByChannel(Center,Goal,FQuat::Identity,ECC_Pawn,
                FCollisionShape::MakeSphere(18.f),Query)) continue;
            FHitResult Hit;
            if (!GetWorld()->LineTraceSingleByChannel(Hit,Goal,Goal-FVector(0,0,260),ECC_Visibility,Query)
                || Hit.ImpactNormal.Z < .7 || Hit.bStartPenetrating) continue;
            const FVector End = Hit.ImpactPoint + FVector(0,0,Height);
            if (FVector::DistSquared(Center,End) <= FMath::Square(User->InteractionRange) &&
                !GetWorld()->LineTraceTestByChannel(Center,End,ECC_Visibility,Query)) return End;
        }
    }
    return Center - FVector(0,0,80.f-Height);
}

bool UTownHarvestSubsystem::Shake(ATownCharacterBase* User, ATownAppleTree* Tree)
{
    User->Hear(TEXT("Leaves"));
    if (!Tree) return true;
    const auto* Spec = TownItems::Find(Tree->Kind);
    if (!Spec || !TownItems::IsPickup(Tree->Kind)) return false;
    if (!Tree->IsRipe())
    {
        if (Tree->Remaining()<Tree->RegrowSeconds-1.5f)
            User->Tell(FText::Format(LOCTEXT("Growing","{0}|hpp(이,가) 다시 자라고 있어요."),Spec->Name),NAME_None,Tree->Kind);
        return true;
    }
    // The middle fruit rolls toward the camera so it stays visible in front of the shoes.
    TArray<FVector, TInlineAllocator<3>> Reserved;
    TArray<ATownPickup*> Pending;
    for (int32 i=0; i<Tree->Fruit.Num(); ++i)
    {
        const FVector Offset = i==1 ? FVector(-88,0,0) : FVector(-7,(i-1)*95,0);
        const FVector End = Landing(User,Offset,Tree->Kind,Reserved);
        Reserved.Add(End);
        auto* Piece = SpawnItem(Tree->Kind,Tree->Fruit[i]->GetComponentLocation(),End,.07f+i*.085f);
        if (!Piece)
        {
            for (auto* Spawned : Pending) Spawned->Destroy();
            return false;
        }
        Pending.Add(Piece);
    }
    Tree->SetRemaining(Tree->RegrowSeconds);
    return true;
}

bool UTownHarvestSubsystem::Give(ATownCharacterBase* User, FName Item, bool bFish)
{
    const auto* Spec = TownItems::Find(Item);
    if (!Spec) return false;
    if (User->Inventory->TryAdd(Item))
    {
        OnWorldItemsChanged.Broadcast();
        if (bFish) User->Hear(TEXT("Splash"),1.f,.6f);
        User->Tell(FText::Format(LOCTEXT("Added","{0}  +1"),Spec->Name),bFish ? TEXT("Catch") : TEXT("Pickup"),Item);
        return true;
    }
    // A full bag never deletes an apple or loses a fish.
    if (bFish)
    {
        const FVector Origin = User->GetActorLocation();
        const FVector End = Landing(User,-User->GetActorForwardVector()*94,Item);
        if (!SpawnItem(Item,Origin,End)) return false;
    }
    User->Tell(bFish ? LOCTEXT("FishFull","가방이 가득 차서 물고기를 옆에 놓았어요.")
                     : LOCTEXT("Full","가방이 가득 찼어요."),TEXT("Full"),Item);
    return bFish;
}

bool UTownHarvestSubsystem::Resolve(ATownCharacterBase* User, UTownInteractionPoint* Point, FGuid Id)
{
    switch (Point->Action)
    {
    case ETownAction::Tree:
        return Shake(User, Cast<ATownAppleTree>(Point->GetOwner()));
    case ETownAction::Pickup:
        if (auto* Drop = Cast<ATownPickup>(Point->GetOwner())) return Give(User, Drop->ItemId(),false);
        return false;
    case ETownAction::Fish:
    {
        const FName Fish = TownItems::Bite(Point->GetOwner()->IsA<ATownCoast>(),Id.A);
        const bool bFits = User->Inventory->CanAdd(Fish);
        if (!Give(User,Fish,true)) return false;
        if (bFits)
        {
            if (auto* Line = Lines.FindRef(Id).Get()) Line->Reel(Fish);
            Lines.Remove(Id);
        }
        return true;
    }
    default:
        return false;
    }
}

ATownPickup* UTownHarvestSubsystem::LayDown(ATownCharacterBase& User,FName Item)
{
    return SpawnItem(Item,User.GetActorLocation(),Landing(&User,User.GetActorForwardVector()*102,Item));
}

bool UTownHarvestSubsystem::PutDown(ATownCharacterBase* User,int32 Slot)
{
    if (!IsValid(User) || User->GetWorld()!=GetWorld() || User->IsVisitor()) return false;
    const FTownStack Stack = User->Inventory->GetSlot(Slot);
    if (!TownItems::IsPickup(Stack.Item)) return false;
    auto* Drop = LayDown(*User,Stack.Item);
    if (!Drop) return false;
    if (User->Inventory->RemoveAt(Slot)) return true;
    Drop->Destroy();
    return false;
}
#undef LOCTEXT_NAMESPACE
