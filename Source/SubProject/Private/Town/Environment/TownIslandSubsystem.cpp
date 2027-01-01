#include "Town/Environment/TownIslandSubsystem.h"
#include "Core/Character/TownCharacterBase.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/Parse.h"
#include "NPC/Personality/TownResidentData.h"
#include "NPC/Service/TownServiceNPC.h"
#include "Object/Building/TownCafe.h"
#include "Object/Building/TownDoor.h"
#include "Object/Building/TownStall.h"
#include "Object/Collectible/TownAppleTree.h"
#include "Object/Collectible/TownPond.h"
#include "Object/Landscape/TownRiver.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Housing/TownRoomSubsystem.h"

bool UTownIslandSubsystem::Survey()
{
    if (Ground.IsValid()) return true;
    Village.Reset();
    People.Reset();
    TArray<FPlaced> Wild;
    for (AActor* Actor : GetWorld()->PersistentLevel->Actors)
    {
        if (!IsValid(Actor)) continue;
        if (auto* Grid=Cast<ATownGrid>(Actor); Grid && Grid->Beach>0) Ground=Grid;
        FPlaced Spot{Actor,Actor->GetActorTransform(),{}};
        const auto Add=[&](FName Id,ETownSite Kind,FIntPoint Size)
        {
            Spot.Site={Id,Kind,Size};
            Village.Add(Spot);
        };
        const auto Plot=[](const FVector& Half){ return FIntPoint(FMath::CeilToInt(Half.Y/50.),FMath::CeilToInt(Half.X/50.)); };
        if (auto* Door=Cast<ATownDoor>(Actor))
        {
            static const FName Shops[]={TEXT("Business"),TEXT("Museum"),TEXT("Boutique"),TEXT("Office"),TEXT("Player")};
            if (!Door->bExit && !Door->bPassage && !Door->Address.IsNone())
                Add(Door->Address,MakeArrayView(Shops).Contains(Door->Address) ? ETownSite::Public : ETownSite::Home,Plot(Door->HalfSize));
        }
        else if (auto* Stall=Cast<ATownStall>(Actor)) Add(TEXT("Stall"),ETownSite::Public,Plot(Stall->HalfSize));
        else if (Actor->IsA<ATownCafe>()) Add(TEXT("Cafe"),ETownSite::Public,{5,3});
        else if (Actor->IsA<ATownPond>()) Add(TEXT("Pond"),ETownSite::Pond,{5,5});
        else if (auto* Fruit=Cast<ATownAppleTree>(Actor)) Add(Fruit->TreeId,ETownSite::Fruit,{1,1});
        else if (auto* Scenery=Cast<ATownScenery>(Actor); Scenery && Scenery->HalfSize.X>0) Wild.Add(Spot);
        else if (Actor->IsA<ATownNPCCharacter>() || Actor->IsA<APlayerStart>()) People.Add(Spot);
    }
    Wild.Sort([](const FPlaced& A,const FPlaced& B)
    {
        const FVector P=A.Home.GetLocation(),Q=B.Home.GetLocation();
        return P.X!=Q.X ? P.X<Q.X : P.Y<Q.Y;
    });
    for (int32 I=0;I<Wild.Num();++I)
    {
        Wild[I].Site={FName(*FString::Printf(TEXT("Wild%02d"),I)),ETownSite::Tree,{1,1}};
        Village.Add(Wild[I]);
    }
    return Ground.IsValid();
}

TArray<FTownSite> UTownIslandSubsystem::Wanted()
{
    TArray<FTownSite> Result;
    if (Survey()) for (const auto& Spot : Village) Result.Add(Spot.Site);
    return Result;
}

bool UTownIslandSubsystem::Restore(int32 Seed)
{
    if (!IsValidSeed(Seed)) return false;
    if (Seed==Value) return true;
    // A room opened on its own has no island to arrange.
    if (!Survey()) { Value=Seed; return true; }
    FTownIslandPlan Next;
    if (Seed>0 && !Next.Make(Seed,{Ground->Dimensions,Ground->Editable,Ground->Beach},Wanted()))
    {
        UE_LOG(LogTemp,Warning,TEXT("No walkable island grows from seed %d"),Seed);
        return false;
    }
    Value=Seed;
    Current=MoveTemp(Next);
    Arrange();
    return true;
}

void UTownIslandSubsystem::Discover()
{
    int32 Chosen=0;
    if (FParse::Value(FCommandLine::Get(),TEXT("IslandSeed="),Chosen) && Restore(Chosen)) return;
    for (int32 Try=0;Try<8;++Try)
        if (Restore(FMath::Max(1,int32(GetTypeHash(FGuid::NewGuid())&MAX_int32)))) return;
}

void UTownIslandSubsystem::Arrange()
{
    const double Tile=Ground->TileCm;
    if (Water.IsValid()) Water->Destroy();
    for (const auto& Spot : Village)
    {
        if (!Spot.Actor.IsValid()) continue;
        auto Place=Spot.Home;
        if (Value>0)
        {
            const auto At=Current.Sites.FindChecked(Spot.Site.Id);
            FVector Middle=(Ground->CellCenter(At)+Ground->CellCenter(At+Spot.Site.Size-FIntPoint(1,1)))*.5;
            Middle.Z=Spot.Home.GetLocation().Z;
            Place.SetLocation(Middle);
        }
        Move(*Spot.Actor,Place);
    }
    if (Value>0)
    {
        auto* River=GetWorld()->SpawnActor<ATownRiver>();
        River->Flow(*Ground,Current.River);
        Water=River;
    }
    FTransform Arrival=FTransform::Identity;
    for (const auto& Spot : People)
    {
        // Residents of a visited island are placed by its host.
        if (!Spot.Actor.IsValid() || !Spot.Actor->HasAuthority()) continue;
        auto Place=Spot.Home;
        if (Value>0)
        {
            FVector Where=Ground->CellCenter(Current.Square);
            if (Spot.Actor->IsA<ATownServiceNPC>()) Where=Ground->CellCenter(Current.Square+FIntPoint(-4,-1));
            else if (const auto* Resident=Cast<ATownNPCCharacter>(Spot.Actor.Get()); Resident && Resident->Resident)
                for (const auto& House : Village)
                    if (const auto* Door=Cast<ATownDoor>(House.Actor.Get()); Door && Door->Address==Resident->Resident->Address)
                        Where=Door->Landing()+Door->GetActorForwardVector()*Tile;
            Where.Z=Spot.Home.GetLocation().Z;
            Place.SetLocation(Where);
        }
        if (Spot.Actor->IsA<APlayerStart>())
        {
            Move(*Spot.Actor,Place);
            Arrival=Place;
        }
        else Spot.Actor->SetActorTransform(Place,false,nullptr,ETeleportType::TeleportPhysics);
    }
    GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->Survey();
    if (GetWorld()->GetSubsystem<UTownRoomSubsystem>()->CurrentAddress().IsNone())
        for (TActorIterator<ATownCharacterBase> It(GetWorld());It;++It)
            if (It->IsPlayerControlled() && It->HasAuthority()) It->TeleportTo(Arrival.GetLocation(),It->GetActorRotation());
}

void UTownIslandSubsystem::Move(AActor& Actor,const FTransform& Place)
{
    if (Actor.GetActorTransform().Equals(Place,.01)) return;
    // The level keeps its scenery static. Lift that only for the move, parents first.
    TInlineComponentArray<USceneComponent*> Parts(&Actor);
    Parts.StableSort([](const USceneComponent& A,const USceneComponent& B)
    {
        const auto Depth=[](const USceneComponent* C){ int32 N=0; while ((C=C->GetAttachParent())!=nullptr) ++N; return N; };
        return Depth(&A)<Depth(&B);
    });
    TArray<EComponentMobility::Type> Before;
    for (auto* Part : Parts)
    {
        Before.Add(Part->Mobility);
        Part->SetMobility(EComponentMobility::Movable);
    }
    Actor.SetActorTransform(Place,false,nullptr,ETeleportType::TeleportPhysics);
    for (int32 I=0;I<Parts.Num();++I) Parts[I]->SetMobility(Before[I]);
}

FRandomStream UTownIslandSubsystem::Stream(int32 Seed,const TCHAR* Purpose,int32 Day)
{
    return FRandomStream(int32(HashCombineFast(HashCombineFast(uint32(Seed),FCrc::StrCrc32(Purpose)),uint32(Day))));
}
