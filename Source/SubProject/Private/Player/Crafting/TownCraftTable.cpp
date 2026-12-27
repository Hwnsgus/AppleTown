#include "Player/Crafting/TownCraftTable.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Crafting/TownCraftingSubsystem.h"
#include "Core/Crafting/TownRecipeBookComponent.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

ATownCharacterBase* UTownCraftTable::Worker() const
{
    const auto* PC=GetLocalPlayer()->GetPlayerController(GetWorld());
    return PC ? PC->GetPawn<ATownCharacterBase>() : nullptr;
}

bool UTownCraftTable::IsOpen() const
{
    auto* User=Worker();
    return User && User->GetWorld()->GetSubsystem<UTownCraftingSubsystem>()->IsAtBench(User);
}

int32 UTownCraftTable::Left(FName Item) const
{
    const auto* User=Worker();
    int32 Count=User ? User->Inventory->Count(Item) : 0;
    for (const FName Cell : Cells) Count-=Cell==Item;
    return Count;
}

void UTownCraftTable::Hold(FName Item)
{
    Hand=Hand==Item ? NAME_None : Item;
}

void UTownCraftTable::Touch(int32 Cell)
{
    if (Cell<0 || Cell>=FTownRecipe::Cells) return;
    auto& Place=Cells[Cell];
    if (Hand.IsNone() || Place==Hand) Place=NAME_None;
    else if (Left(Hand)>0) Place=Hand;
    else
    {
        Worker()->GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Full"));
        return;
    }
    Worker()->GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Sort"),1.12f,.6f);
}

void UTownCraftTable::Clear()
{
    for (auto& Cell : Cells) Cell=NAME_None;
}

bool UTownCraftTable::Show(FName Result)
{
    const auto* User=Worker();
    const auto* Book=User ? User->FindComponentByClass<UTownRecipeBookComponent>() : nullptr;
    const auto* Recipe=TownRecipes::Find(Result);
    if (!Book || !Recipe || !Book->Knows(Result)) return false;
    Cells=Recipe->Shape;
    Hand=NAME_None;
    return true;
}

bool UTownCraftTable::Craft()
{
    auto* User=Worker();
    if (!User) return false;
    auto* World=User->GetWorld();
    const auto Result=World->GetSubsystem<UTownCraftingSubsystem>()->Begin(User,Board());
    if (Result==ETownCraftResult::Ok) return true;
    auto* Feedback=World->GetSubsystem<UTownFeedback>();
    if (Result==ETownCraftResult::NoSpace) Feedback->Notify(NSLOCTEXT("TownCraft","Full","가방에 넣을 자리가 없어요."),TEXT("Full"));
    if (Result==ETownCraftResult::Missing) Feedback->Notify(NSLOCTEXT("TownCraft","Missing","재료가 모자라요."),TEXT("Full"));
    if (Result==ETownCraftResult::NoRecipe) Feedback->Notify(NSLOCTEXT("TownCraft","NoRecipe","아직 아무것도 안 돼요. 모양을 바꿔 볼까요?"),TEXT("Full"));
    return false;
}

void UTownCraftTable::Click(FName Button)
{
    if (!IsOpen()) return;
    const int32 Index=Button.GetNumber()-1;
    const auto Is=[&](const TCHAR* Name){ return Button.GetComparisonIndex()==FName(Name).GetComparisonIndex(); };
    if (Is(TEXT("CraftCell"))) Touch(Index);
    else if (Is(TEXT("CraftItem")) && TownItems::Catalog().IsValidIndex(Index)) Hold(TownItems::Catalog()[Index].Id);
    else if (Is(TEXT("CraftPrev"))) Page=(Page+PageCount()-1)%PageCount();
    else if (Is(TEXT("CraftNext"))) Page=(Page+1)%PageCount();
    else if (Is(TEXT("CraftRecipe")) && TownRecipes::All().IsValidIndex(Index) && Index/RecipesPerPage==Page)
        Show(TownRecipes::All()[Index].Result);
    else if (Is(TEXT("CraftClear"))) Clear();
    else if (Is(TEXT("CraftMake"))) Craft();
}
