#include "Town/Harvest/TownDigSubsystem.h"
#include "AbilitySystemComponent.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/GAS/TownFieldAbility.h"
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
}

// Short-lived debris is cosmetic and never part of the persistent pickup system.
struct FTownDebris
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

void UTownDigSubsystem::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    World.GetSubsystem<UTownDecorationSubsystem>()->OnChanged.AddUObject(this,&ThisClass::Draw);
    World.GetSubsystem<UTownGardenSubsystem>()->OnChanged.AddUObject(this,&ThisClass::Draw);
    // A guest's computer only shows what the host tells.
    if (World.GetNetMode()==NM_Client)
    {
        World.GetSubsystem<UTownInteractionSubsystem>()->OnToolSwung.AddUObject(this,&ThisClass::OnSwung);
        return;
    }
    World.GetSubsystem<UTownInteractionSubsystem>()->ToolActions.Add(TownFieldTools::List()[2].Tag)
        .BindUObject(this,&ThisClass::Begin);
    World.GetSubsystem<UTownClockSubsystem>()->OnPhaseChanged.AddWeakLambda(this,[this](int32,ETownPhase){ Refresh(); });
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

void UTownDigSubsystem::Show(const TMap<FIntPoint,FName>& Sites,const TArray<FIntPoint>& Taken)
{
    if (!Buried.OrderIndependentCompareEqual(Sites))
    {
        Clear();
        Buried=Sites;
    }
    Record.Date=TownField::Today(GetWorld());
    Record.Taken=Taken;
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

bool UTownDigSubsystem::Target(const ATownCharacterBase& User,FIntPoint& Cell) const
{
    const auto* Layout=GetWorld()->GetSubsystem<UTownDecorationSubsystem>();
    const auto* Grid=Layout->IslandGrid();
    double Best=155.;
    bool bFound=false;
    for (const auto& Pair : Buried)
    {
        const double Distance=Grid ? FVector::Dist2D(User.GetActorLocation(),Grid->CellCenter(Pair.Key)) : Best;
        if (Distance>=Best || Record.Taken.Contains(Pair.Key) || !TownDig::Exposed(*Layout,Pair.Key)) continue;
        Best=Distance;
        Cell=Pair.Key;
        bFound=true;
    }
    return bFound;
}

TSharedRef<FTownDebris> UTownDigSubsystem::Scatter(FIntPoint Cell)
{
    auto* World=GetWorld();
    const auto Dust=MakeShared<FTownDebris>();
    Dust->Center=World->GetSubsystem<UTownDecorationSubsystem>()->IslandGrid()->CellCenter(Cell);
    Dust->Start=World->GetTimeSeconds();
    TownField::Change(Marks.FindRef(Cell).Get(),TEXT("SM_FieldDug"));
    for (int32 I=0;I<8;++I) Dust->Lumps.Add(TownField::Show(World,Dust->Center,TEXT("SM_FieldClod")));
    World->GetTimerManager().SetTimer(Dust->Timer,FTimerDelegate::CreateWeakLambda(this,[World,Dust]
        { Dust->Animate(World); }),.025f,true);
    return Dust;
}

// It lies down when the digging is done, or given up.
void UTownDigSubsystem::Settle(TSharedRef<FTownDebris> Dust,TWeakObjectPtr<ATownCharacterBase> User)
{
    FTimerHandle Next;
    GetWorld()->GetTimerManager().SetTimer(Next,FTimerDelegate::CreateWeakLambda(this,[this,Dust,User]
    {
        if (User.IsValid() && User->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::UsingTool) &&
            GetWorld()->GetTimeSeconds()-Dust->Start<1.3)
        {
            Settle(Dust,User);
            return;
        }
        Dust->Clear(GetWorld());
        Draw();
    }),.05f,false);
}

// The same dust on the computer of somebody who watches.
void UTownDigSubsystem::OnSwung(ATownCharacterBase* User)
{
    FIntPoint Cell;
    if (!User || TownFieldTools::Equipped(*User->GetAbilitySystemComponent())!=2 || !Target(*User,Cell)) return;
    const auto Dust=Scatter(Cell);
    Settle(Dust,User);
}

FTownFieldAction UTownDigSubsystem::Begin(ATownCharacterBase* User)
{
    Refresh();
    auto* World=GetWorld();
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    auto* Grid=Layout->IslandGrid();
    if (!Grid || !TownField::IsOutside(*User)) return {};
    FIntPoint Cell=FIntPoint::ZeroValue;
    FName Item;
    if (Target(*User,Cell)) Item=Buried.FindChecked(Cell);
    else
    {
        User->Tell(FText::FromString(TEXT("별 모양 흙자국에 더 가까이 가 보세요")),TEXT("Full"));
        return {};
    }
    if (!User->Inventory->CanAdd(Item))
    {
        User->Tell(FText::FromString(TEXT("가방에 빈칸이 필요해요")),TEXT("Full"));
        return {};
    }
    const auto* Spec=TownItems::Find(Item);
    User->TellDoing(FText::FromString(Spec->Name.ToString()+TEXT(" 발견!")),TEXT("Land"),Item);
    const auto Dust=Scatter(Cell);
    User->Face(Dust->Center-User->GetActorLocation());
    return {1.3f,[this,User,World,Layout,Dust,Cell,Item,Day=Record.Date](bool bFinish)
    {
        Dust->Clear(World);
        if (!bFinish || Day!=TownField::Today(World) || Day!=Record.Date || Buried.FindRef(Cell)!=Item ||
            !TownField::IsOutside(*User) || Record.Taken.Contains(Cell) || !TownDig::Exposed(*Layout,Cell))
        {
            Draw();
            return false;
        }
        Record.Taken.Add(Cell);
        if (!User->Inventory->TryAdd(Item))
        {
            Record.Taken.Remove(Cell);
            Draw();
            User->Tell(FText::FromString(TEXT("가방에 빈칸이 필요해요")),TEXT("Full"));
            return false;
        }
        User->Tell(FText::FromString(TownItems::Find(Item)->Name.ToString()+TEXT(" 발굴 완료")),TEXT("Pickup"),Item);
        OnChanged.Broadcast();
        return true;
    }};
}
