#include "Town/Harvest/TownGardenSubsystem.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Decoration/TownEditPassComponent.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Harvest/TownField.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

void UTownGardenSubsystem::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    World.GetSubsystem<UTownClockSubsystem>()->OnPhaseChanged.AddUObject(this,&ThisClass::Refresh);
    // A guest's computer only shows what the host has planted.
    if (World.GetNetMode()==NM_Client) return;
    World.GetSubsystem<UTownInteractionSubsystem>()->ToolActions.Add(TownFieldTools::List()[1].Tag)
        .BindUObject(this,&ThisClass::Begin);
}

void UTownGardenSubsystem::Deinitialize()
{
    for (const auto& Pair : Visuals) TownField::Hide(Pair.Value);
    Visuals.Reset();
    Plants.Reset();
    Super::Deinitialize();
}

void UTownGardenSubsystem::Cycle()
{
    Choice=(Choice+1)%3;
    // The host plants for a guest, and has to know what.
    const auto* PC=GetWorld()->GetNetMode()==NM_Client ? GetWorld()->GetFirstPlayerController() : nullptr;
    if (auto* Pass=PC && PC->GetPawn() ? PC->GetPawn()->FindComponentByClass<UTownEditPassComponent>() : nullptr) Pass->ServerChoose(Choice);
}

FString UTownGardenSubsystem::Prompt() const
{
    static const TCHAR* Text[]={TEXT("묘목 심기"),TEXT("장미 심기"),TEXT("뽑기")};
    return FString(Text[Choice])+TEXT("    R  바꾸기");
}

int32 UTownGardenSubsystem::Stage(const FTownPlant& Plant,int32 Today)
{
    const int32 Age=Today-Plant.Planted;
    return Age<=0 ? 0 : Age<(Plant.Kind==TEXT("Rose") ? 2 : 4) ? 1 : 2;
}

TArray<FTownPlant> UTownGardenSubsystem::Snapshot() const
{
    TArray<FTownPlant> Result;
    Plants.GenerateValueArray(Result);
    return Result;
}

bool UTownGardenSubsystem::Valid(const TArray<FTownPlant>& Saved,int32 Today,const FTownIslandLayout& Layout) const
{
    const auto* Decoration=GetWorld()->GetSubsystem<UTownDecorationSubsystem>();
    const auto* Grid=Decoration->IslandGrid();
    if (!Grid || Saved.Num()>Grid->Editable.X*Grid->Editable.Y) return false;
    TSet<FIntPoint> Used;
    for (const auto& Plant : Saved)
    {
        if ((Plant.Kind!=TEXT("Rose") && Plant.Kind!=TEXT("Linden")) || Plant.Planted<0 || Plant.Planted>Today ||
            Used.Contains(Plant.Cell) || Layout.Paths.Contains(Plant.Cell) || !Decoration->FreeSoil(Plant.Cell,true)) return false;
        Used.Add(Plant.Cell);
    }
    if (!Used.IsEmpty())
        for (const auto& Piece : Layout.Furniture)
        {
            const auto Size=Piece.Size();
            for (int32 X=0;X<Size.X;++X)
                for (int32 Y=0;Y<Size.Y;++Y)
                    if (Used.Contains(Piece.Cell+FIntPoint(X,Y))) return false;
        }
    return true;
}

void UTownGardenSubsystem::Restore(const TArray<FTownPlant>& Saved)
{
    Plants.Reset();
    for (const auto& Plant : Saved) Plants.Add(Plant.Cell,Plant);
    for (auto It=Visuals.CreateIterator();It;++It)
        if (!Contains(It->Key))
        {
            TownField::Hide(It->Value);
            It.RemoveCurrent();
        }
    Refresh(0,ETownPhase::Any);
}

void UTownGardenSubsystem::Refresh(int32 Day,ETownPhase Phase)
{
    // Sleep can skip midnight and land directly in any phase.
    auto* Grid=GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->IslandGrid();
    if (!Grid) return;
    const int32 Now=TownField::Today(GetWorld());
    for (const auto& Pair : Plants)
    {
        const auto& Plant=Pair.Value;
        const FString Model=TEXT("SM_")+Plant.Kind.ToString()+FString::FromInt(Stage(Plant,Now));
        auto& Visual=Visuals.FindOrAdd(Pair.Key);
        if (!Visual.IsValid()) Visual=TownField::Show(GetWorld(),Grid->CellCenter(Pair.Key),Model);
        else TownField::Change(Visual.Get(),Model);
    }
}

FTownFieldAction UTownGardenSubsystem::Begin(ATownCharacterBase* User)
{
    if (!UTownEditPassComponent::Allows(User))
    {
        User->Tell(FText::FromString(TEXT("편집 권한이 없어 심거나 뽑을 수 없어요")),TEXT("Full"));
        return {};
    }
    auto* Layout=GetWorld()->GetSubsystem<UTownDecorationSubsystem>();
    auto* Grid=Layout->IslandGrid();
    if (!Grid || !TownField::IsOutside(*User)) return {};
    const auto* Pass=User->IsRemoteGuest() ? User->FindComponentByClass<UTownEditPassComponent>() : nullptr;
    const int32 Wanted=Pass ? Pass->Seed()%3 : Choice;
    // Project from the current cell center so a diagonal step always leaves that cell.
    FIntPoint Feet,Cell;
    if (!Grid->WorldToCell(User->GetActorLocation(),Feet) ||
        !Grid->WorldToCell(Grid->CellCenter(Feet)+User->GetActorForwardVector()*Grid->TileCm,Cell) || Cell==Feet) return {};
    const bool bRemove=Wanted==2;
    if (bRemove ? !Contains(Cell) : !Layout->FreeSoil(Cell,false,User))
    {
        User->Tell(FText::FromString(bRemove ? TEXT("앞에 직접 심은 식물이 없어요") : TEXT("한 칸 앞에 빈 풀밭이 필요해요")),TEXT("Full"));
        return {};
    }
    const FName Kind=Wanted==0 ? TEXT("Linden") : TEXT("Rose");
    return {.65f,[this,Layout,Cell,Kind,bRemove,User](bool bFinish)
    {
        // The host can take the permission back in the middle of it.
        if (!bFinish || !TownField::IsOutside(*User) || !UTownEditPassComponent::Allows(User)) return false;
        if (bRemove)
        {
            if (!Plants.Remove(Cell)) return false;
            TownField::Hide(Visuals.FindRef(Cell));
            Visuals.Remove(Cell);
        }
        else
        {
            if (!Layout->FreeSoil(Cell,false,User)) return false;
            Plants.Add(Cell,FTownPlant{Cell,Kind,TownField::Today(GetWorld())});
            Refresh(0,ETownPhase::Any);
        }
        User->Tell(FText::FromString(bRemove ? TEXT("식물을 뽑았어요") :
            Kind==TEXT("Rose") ? TEXT("장미를 심었어요") : TEXT("묘목을 심었어요")),TEXT("Leaves"));
        OnChanged.Broadcast();
        return true;
    }};
}
