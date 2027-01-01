#include "Town/Harvest/TownNetSubsystem.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Engine/World.h"
#include "Object/Collectible/TownFireworks.h"
#include "TimerManager.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Environment/TownIslandSubsystem.h"
#include "Town/Harvest/TownField.h"

namespace TownNet
{
constexpr int32 Beetles=40;
constexpr int32 Total=88;
constexpr float Reach=150.f;

FVector Position(const UTownNetSubsystem::FFlight& Flight,int32 Id,double Seconds)
{
    const double T=Seconds+Id*2.73;
    if (Id<Beetles)
        return Flight.Center+FVector(16*FMath::Sin(1.5*T),24*FMath::Cos(T),65+20*FMath::Sin(2*T));
    const double Fall=FMath::Fmod(T,5.)/5.;
    return Flight.Center+FVector(16*FMath::Cos(T),28*FMath::Sin(T),152-143*Fall);
}
}

TArray<FName> UTownNetSubsystem::Season(FDateTime Date)
{
    using namespace TownItems;
    const int32 Month=Date.GetMonth();
    if (Month==12 || Month<=2) return {Snowflake};
    if (Month<=5) return {Petal};
    if (Month<=8) return Date.GetHour()>=18 ? TArray<FName>{Ember} : TArray<FName>{};
    return {MapleLeaf,GinkgoLeaf};
}

void UTownNetSubsystem::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    // A guest's computer only shows what the host tells.
    if (World.GetNetMode()==NM_Client) return;
    World.GetSubsystem<UTownInteractionSubsystem>()->ToolActions.Add(TownFieldTools::List()[3].Tag)
        .BindUObject(this,&ThisClass::Begin);
    World.GetSubsystem<UTownClockSubsystem>()->OnPhaseChanged.AddWeakLambda(this,[this](int32,ETownPhase){ Refresh(); });
    StartTimer=World.GetTimerManager().SetTimerForNextTick(this,&ThisClass::Refresh);
}

void UTownNetSubsystem::Clear()
{
    GetWorld()->GetTimerManager().ClearTimer(Animation);
    for (const auto& Pair : Flights) TownField::Hide(Pair.Value.Model);
    Flights.Reset();
    if (Fireworks.IsValid()) Fireworks->Destroy();
    Fireworks.Reset();
}

void UTownNetSubsystem::Deinitialize()
{
    GetWorld()->GetTimerManager().ClearTimer(StartTimer);
    Clear();
    Super::Deinitialize();
}

bool UTownNetSubsystem::Valid(const FTownNetRecord& Saved,int32 Today)
{
    if (Saved.Date==INDEX_NONE) return Saved.Caught.IsEmpty();
    if (Saved.Date<0 || Saved.Date>Today || Saved.Caught.Num()>TownNet::Total) return false;
    TSet<int32> Seen;
    for (int32 Id : Saved.Caught)
    {
        if (Id<0 || Id>=TownNet::Total || Seen.Contains(Id)) return false;
        Seen.Add(Id);
    }
    return true;
}

void UTownNetSubsystem::Restore(const FTownNetRecord& Saved)
{
    Record=Saved;
    Clear();
    Refresh();
}

void UTownNetSubsystem::Launch(int32 Id,FName Item,FIntPoint Cell)
{
    auto& Flight=Flights.Add(Id);
    Flight.Cell=Cell;
    Flight.Center=GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->IslandGrid()->CellCenter(Cell);
    Flight.Item=Item;
    Flight.Model=TownField::Show(GetWorld(),Flight.Center,TEXT("SM_")+TownItems::Find(Item)->Art.ToString());
}

void UTownNetSubsystem::Show(const TMap<int32,FFlight>& Airborne)
{
    const auto bSame=[](const FFlight* A,const FFlight& B){ return A && A->Item==B.Item && A->Cell==B.Cell; };
    for (auto It=Flights.CreateIterator();It;++It)
        if (!bSame(Airborne.Find(It->Key),It->Value))
        {
            TownField::Hide(It->Value.Model);
            It.RemoveCurrent();
        }
    bool bEmbers=false;
    for (const auto& Pair : Airborne) bEmbers|=Pair.Value.Item==TownItems::Ember;
    if (Fireworks.IsValid() && !bEmbers) Fireworks->Destroy();
    if (bEmbers && !Fireworks.IsValid())
    {
        Fireworks=GetWorld()->SpawnActor<ATownFireworks>();
        const auto* Grid=GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->IslandGrid();
        for (const auto& Pair : Airborne)
            if (Fireworks.IsValid() && Pair.Value.Item==TownItems::Ember) Fireworks->AddBurst(Grid->CellCenter(Pair.Value.Cell)+FVector(110,0,0));
    }
    for (const auto& Pair : Airborne)
        if (!Flights.Contains(Pair.Key) && TownItems::Find(Pair.Value.Item)) Launch(Pair.Key,Pair.Value.Item,Pair.Value.Cell);
    Animate();
    if (!GetWorld()->GetTimerManager().IsTimerActive(Animation))
        GetWorld()->GetTimerManager().SetTimer(Animation,this,&ThisClass::Animate,1.f/30.f,true);
}

void UTownNetSubsystem::Refresh()
{
    using namespace TownItems;
    auto* World=GetWorld();
    const auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    const auto* Grid=Layout->IslandGrid();
    if (!Grid) return;
    const auto Date=World->GetSubsystem<UTownClockSubsystem>()->Calendar();
    const int32 Now=TownField::Date(Date);
    const auto Seasonal=Season(Date);
    const bool bFireworks=Seasonal.Contains(Ember);
    if (Record.Date==Now && !Flights.IsEmpty() && Fireworks.IsValid()==bFireworks) return;
    Clear();
    if (Record.Date!=Now) Record={Now,{}};
    if (bFireworks) Fireworks=World->SpawnActor<ATownFireworks>();
    const FName Kinds[]={RhinoBeetle,StagBeetle,LonghornBeetle,JewelBeetle,FlowerBeetle};
    const auto First=Grid->EditableStart();
    TSet<FIntPoint> Used;
    auto Random=World->GetSubsystem<UTownIslandSubsystem>()->Stream(TEXT("Net"),Now);
    for (int32 Id=0;Id<(Seasonal.IsEmpty() ? TownNet::Beetles : TownNet::Total);++Id)
    {
        const FName Kind=Id<TownNet::Beetles ? Kinds[Id%UE_ARRAY_COUNT(Kinds)] : Seasonal[Id%Seasonal.Num()];
        for (int32 Try=0;Try<28;++Try)
        {
            const int32 X=Random.RandRange(0,Grid->Editable.X-1);
            const int32 Y=Random.RandRange(0,Grid->Editable.Y-1);
            const auto Cell=First+FIntPoint(X,Y);
            if (Used.Contains(Cell) || !Layout->FreeSoil(Cell,true)) continue;
            Used.Add(Cell);
            const FVector At=Grid->CellCenter(Cell);
            if (Fireworks.IsValid() && Kind==Ember) Fireworks->AddBurst(At+FVector(110,0,0));
            // Consume the same random numbers even for an already claimed find.
            if (Record.Caught.Contains(Id)) break;
            Launch(Id,Kind,Cell);
            break;
        }
    }
    Animate();
    World->GetTimerManager().SetTimer(Animation,this,&ThisClass::Animate,1.f/30.f,true);
}

void UTownNetSubsystem::Animate()
{
    const double Seconds=GetWorld()->GetSubsystem<UTownClockSubsystem>()->Elapsed();
    const auto* Layout=GetWorld()->GetSubsystem<UTownDecorationSubsystem>();
    if (Layout->IsIndoors()) return;
    if (Fireworks.IsValid()) Fireworks->Animate(Seconds);
    for (const auto& Pair : Flights)
    {
        auto* Model=Pair.Value.Model.Get();
        if (!Model) continue;
        const bool bBug=Pair.Key<TownNet::Beetles;
        const double T=Seconds+Pair.Key*2.73;
        const double Fall=FMath::Fmod(T,5.)/5.;
        const float Size=bBug ? 1.f : 1.4f*FMath::Clamp(FMath::Min(Fall,1-Fall)*10.,0.,1.);
        Model->SetActorScale3D(FVector(Size));
        Model->SetActorLocationAndRotation(TownNet::Position(Pair.Value,Pair.Key,Seconds),
            FRotator(bBug ? 10 : 28*FMath::Sin(T*2),bBug ? T*55 : 180+40*FMath::Cos(T),25*FMath::Sin(T*1.7)));
    }
}

FTownFieldAction UTownNetSubsystem::Begin(ATownCharacterBase* User)
{
    auto* World=GetWorld();
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    if (Layout->IsIndoors() || !Layout->IsAvailable()) return {};
    auto* Feedback=World->GetSubsystem<UTownFeedback>();
    const auto* Clock=World->GetSubsystem<UTownClockSubsystem>();
    const double Seconds=Clock->Elapsed();
    int32 Target=INDEX_NONE;
    double Best=TownNet::Reach;
    FVector Toward;
    for (const auto& Pair : Flights)
    {
        const auto Delta=TownNet::Position(Pair.Value,Pair.Key,Seconds)-User->GetActorLocation();
        const double Fall=FMath::Fmod(Seconds+Pair.Key*2.73,5.);
        if (Delta.Size2D()>=Best || !Layout->IslandPiece(Pair.Value.Cell).Item.IsNone() ||
            (Pair.Key>=TownNet::Beetles && (Fall<.15 || Fall>4.7))) continue;
        Best=Delta.Size2D();
        Target=Pair.Key;
        Toward=Delta;
    }
    if (Target==INDEX_NONE)
    {
        Feedback->Notify(FText::FromString(TEXT("갑충이나 떠다니는 물건에 가까이 가 보세요")),TEXT("Full"));
        return {};
    }
    const auto Item=Flights.FindChecked(Target).Item;
    if (!User->Inventory->CanAdd(Item))
    {
        Feedback->Notify(FText::FromString(TEXT("가방에 빈칸이 필요해요")),TEXT("Full"));
        return {};
    }
    if (!Toward.GetSafeNormal2D().IsNearlyZero()) User->SetActorRotation(Toward.GetSafeNormal2D().Rotation());
    Feedback->Play(TEXT("Cast"));
    return {.65f,[this,User,Layout,Feedback,Target,Item,Clock,Day=Record.Date](bool bFinish)
    {
        const auto* Flight=Flights.Find(Target);
        if (!bFinish || !Flight || Flight->Item!=Item || Record.Date!=Day || TownField::Date(Clock->Calendar())!=Day ||
            !Layout->IsAvailable() || Layout->IsIndoors() || !Layout->IslandPiece(Flight->Cell).Item.IsNone() ||
            (Target>=TownNet::Beetles && !Season(Clock->Calendar()).Contains(Item)) ||
            FVector::Dist2D(User->GetActorLocation(),TownNet::Position(*Flight,Target,Clock->Elapsed()))>TownNet::Reach+18) return false;
        FFlight Taken;
        Flights.RemoveAndCopyValue(Target,Taken);
        Record.Caught.Add(Target);
        if (!User->Inventory->TryAdd(Item))
        {
            Record.Caught.Remove(Target);
            Flights.Add(Target,Taken);
            Feedback->Notify(FText::FromString(TEXT("가방에 빈칸이 필요해요")),TEXT("Full"));
            return false;
        }
        TownField::Hide(Taken.Model);
        Feedback->Notify(FText::FromString(TownItems::Find(Item)->Name.ToString()+TEXT(" 채집 성공!")),TEXT("Catch"),Item);
        OnChanged.Broadcast();
        return true;
    }};
}
