#include "Town/Harvest/TownDigSubsystem.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Environment/TownIslandSubsystem.h"
#include "Town/Harvest/TownField.h"
#include "Town/Harvest/TownGardenSubsystem.h"
#include "Town/Museum/TownMuseumSubsystem.h"

namespace TownDig
{
constexpr int32 Count=12;

bool Exposed(const UTownDecorationSubsystem& Layout,FIntPoint Cell)
{
    return Layout.IslandPiece(Cell).Item.IsNone() && Layout.IslandPath(Cell)==ETownPath::Grass &&
        !Layout.GetWorld()->GetSubsystem<UTownGardenSubsystem>()->Contains(Cell);
}

// Short-lived debris is cosmetic and never part of the persistent pickup system.
struct FDebris
{
    TArray<TWeakObjectPtr<AActor>> Lumps;
    FVector Center;
    FTimerHandle Timer;
    double Start;

    void Animate(UWorld* World)
    {
        const float T=FMath::Clamp(float(World->GetTimeSeconds()-Start),0.f,1.f);
        for (int32 I=0;I<Lumps.Num();++I)
        {
            if (auto* Lump=Lumps[I].Get())
            {
                const float U=FMath::Clamp((T-.11f*(I%4))/.65f,0.f,1.f);
                const FVector Arc=FRotator(0,45*I,0).Vector()*(U*54)+FVector(0,0,4*U*(1-U)*(32+9*(I%3)));
                Lump->SetActorLocationAndRotation(Center+Arc,FRotator(U*320,I*45,0));
                Lump->SetActorScale3D(FVector(FMath::Max(0.f,FMath::Sin(U*PI))));
            }
        }
    }

    void Clear(UWorld* World)
    {
        World->GetTimerManager().ClearTimer(Timer);
        for (const auto Lump : Lumps) TownField::Hide(Lump);
    }
};
}

void UTownDigSubsystem::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    // What grows and lies on the host's island is not sent to guests yet.
    if (World.GetNetMode()==NM_Client) return;
    World.GetSubsystem<UTownInteractionSubsystem>()->ToolActions.Add(TownFieldTools::List()[2].Tag)
        .BindUObject(this,&ThisClass::Begin);
    World.GetSubsystem<UTownClockSubsystem>()->OnPhaseChanged.AddWeakLambda(this,[this](int32,ETownPhase){ Refresh(); });
    World.GetSubsystem<UTownDecorationSubsystem>()->OnChanged.AddUObject(this,&ThisClass::Draw);
    World.GetSubsystem<UTownGardenSubsystem>()->OnChanged.AddUObject(this,&ThisClass::Draw);
    StartTimer=World.GetTimerManager().SetTimerForNextTick(this,&ThisClass::Refresh);
}

void UTownDigSubsystem::Clear()
{
    for (const auto& Pair : Marks) TownField::Hide(Pair.Value);
    Marks.Reset();
    Buried.Reset();
}

void UTownDigSubsystem::Deinitialize()
{
    GetWorld()->GetTimerManager().ClearTimer(StartTimer);
    Clear();
    Super::Deinitialize();
}

bool UTownDigSubsystem::Valid(const FTownDigRecord& Saved,int32 Today) const
{
    if (Saved.Date==INDEX_NONE) return Saved.Taken.IsEmpty();
    if (Saved.Date<0 || Saved.Date>Today || Saved.Taken.Num()>TownDig::Count) return false;
    const auto* Grid=GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->IslandGrid();
    TSet<FIntPoint> Seen;
    for (const auto Cell : Saved.Taken)
    {
        if (!Grid || !Grid->IsInEditableBounds(Cell,{1,1}) || Seen.Contains(Cell)) return false;
        Seen.Add(Cell);
    }
    return true;
}

void UTownDigSubsystem::Refresh()
{
    if (Record.Date!=TownField::Today(GetWorld())) Restore({});
}

void UTownDigSubsystem::Restore(const FTownDigRecord& Saved)
{
    Clear();
    auto* World=GetWorld();
    const auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    const auto* Grid=Layout->IslandGrid();
    if (!Grid) return;
    const int32 Now=TownField::Today(World);
    Record=Saved.Date==Now ? Saved : FTownDigRecord{};
    Record.Date=Now;
    const auto Kinds=UTownMuseumSubsystem::Wanted(TEXT("Fossil"));
    auto Random=World->GetSubsystem<UTownIslandSubsystem>()->Stream(TEXT("Buried"),Now);
    const auto First=Grid->EditableStart();
    for (int32 Try=0;Try<256 && Buried.Num()<TownDig::Count && !Kinds.IsEmpty();++Try)
    {
        const int32 X=Random.RandRange(0,Grid->Editable.X-1);
        const int32 Y=Random.RandRange(0,Grid->Editable.Y-1);
        const auto Cell=First+FIntPoint(X,Y);
        // Actor positions and furniture must never change the next random draw.
        if (Buried.Contains(Cell) || !Layout->FreeSoil(Cell,true)) continue;
        Buried.Add(Cell,Kinds[Random.RandRange(0,Kinds.Num()-1)]);
    }
    Draw();
}

void UTownDigSubsystem::Draw()
{
    auto* Layout=GetWorld()->GetSubsystem<UTownDecorationSubsystem>();
    auto* Grid=Layout->IslandGrid();
    if (!Grid) return;
    for (const auto& Pair : Buried)
    {
        const auto Cell=Pair.Key;
        auto& Mark=Marks.FindOrAdd(Cell);
        const bool bVisible=TownDig::Exposed(*Layout,Cell);
        if (!bVisible) { TownField::Hide(Mark); Mark.Reset(); continue; }
        const FString Model=Record.Taken.Contains(Cell) ? TEXT("SM_FieldDug") : TEXT("SM_FieldSeam");
        if (!Mark.IsValid()) Mark=TownField::Show(GetWorld(),Grid->CellCenter(Cell),Model);
        else TownField::Change(Mark.Get(),Model);
    }
}

FTownFieldAction UTownDigSubsystem::Begin(ATownCharacterBase* User)
{
    Refresh();
    auto* World=GetWorld();
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    auto* Grid=Layout->IslandGrid();
    if (!Grid || !Layout->IsAvailable() || Layout->IsIndoors()) return {};
    auto* Feedback=World->GetSubsystem<UTownFeedback>();
    double Best=155.;
    FIntPoint Cell=FIntPoint::ZeroValue;
    FName Item;
    for (const auto& Pair : Buried)
    {
        const double Distance=FVector::Dist2D(User->GetActorLocation(),Grid->CellCenter(Pair.Key));
        if (Distance>=Best || Record.Taken.Contains(Pair.Key) || !TownDig::Exposed(*Layout,Pair.Key)) continue;
        Best=Distance;
        Cell=Pair.Key;
        Item=Pair.Value;
    }
    if (Item.IsNone())
    {
        Feedback->Notify(FText::FromString(TEXT("별 모양 흙자국에 더 가까이 가 보세요")),TEXT("Full"));
        return {};
    }
    if (!User->Inventory->CanAdd(Item))
    {
        Feedback->Notify(FText::FromString(TEXT("가방에 빈칸이 필요해요")),TEXT("Full"));
        return {};
    }
    const auto* Spec=TownItems::Find(Item);
    Feedback->Notify(FText::FromString(Spec->Name.ToString()+TEXT(" 발견!")),TEXT("Land"),Item);
    const auto Dust=MakeShared<TownDig::FDebris>();
    Dust->Center=Grid->CellCenter(Cell);
    Dust->Start=World->GetTimeSeconds();
    const FVector Direction=(Dust->Center-User->GetActorLocation()).GetSafeNormal2D();
    if (!Direction.IsNearlyZero()) User->SetActorRotation(Direction.Rotation());
    TownField::Change(Marks.FindRef(Cell).Get(),TEXT("SM_FieldDug"));
    for (int32 I=0;I<8;++I) Dust->Lumps.Add(TownField::Show(World,Dust->Center,TEXT("SM_FieldClod")));
    World->GetTimerManager().SetTimer(Dust->Timer,FTimerDelegate::CreateWeakLambda(this,[World,Dust]
        { Dust->Animate(World); }),.025f,true);
    return {1.3f,[this,User,World,Layout,Dust,Cell,Item,Day=Record.Date](bool bFinish)
    {
        Dust->Clear(World);
        if (!bFinish || Day!=TownField::Today(World) || Day!=Record.Date || Buried.FindRef(Cell)!=Item ||
            !Layout->IsAvailable() || Layout->IsIndoors() || Record.Taken.Contains(Cell) || !TownDig::Exposed(*Layout,Cell))
        {
            Draw();
            return false;
        }
        Record.Taken.Add(Cell);
        auto* FeedbackNow=World->GetSubsystem<UTownFeedback>();
        if (!User->Inventory->TryAdd(Item))
        {
            Record.Taken.Remove(Cell);
            Draw();
            FeedbackNow->Notify(FText::FromString(TEXT("가방에 빈칸이 필요해요")),TEXT("Full"));
            return false;
        }
        FeedbackNow->Notify(FText::FromString(TownItems::Find(Item)->Name.ToString()+TEXT(" 발굴 완료")),TEXT("Pickup"),Item);
        OnChanged.Broadcast();
        return true;
    }};
}
