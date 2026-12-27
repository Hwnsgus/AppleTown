#include "Core/Crafting/TownCraftingSubsystem.h"
#include "AbilitySystemComponent.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Crafting/TownCraftAbility.h"
#include "Core/Crafting/TownRecipeBookComponent.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "TownCrafting"

bool UTownCraftingSubsystem::IsAtBench(ATownCharacterBase* User) const
{
    const auto* Actions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    const auto* Point=IsValid(User) ? Actions->ActivePoint(User) : nullptr;
    return Point && Point->Action==ETownAction::Craft && Actions->CheckActive(User)==ETownInteractionResult::Available;
}

bool UTownCraftingSubsystem::IsWorking(const ATownCharacterBase* User) const
{
    return Jobs.ContainsByPredicate([&](const FJob& Job){ return Job.User==User; });
}

ETownCraftResult UTownCraftingSubsystem::Check(ATownCharacterBase* User,TConstArrayView<FName> Board) const
{
    using E=ETownCraftResult;
    if (!IsAtBench(User)) return E::NoBench;
    if (IsWorking(User)) return E::Busy;
    const auto* Recipe=TownRecipes::Match(Board);
    if (!Recipe) return E::NoRecipe;
    const auto Cost=Recipe->Cost();
    for (const auto& Part : Cost)
        if (User->Inventory->Count(Part.Item)<Part.Quantity) return E::Missing;
    return User->Inventory->CanExchange(Cost,Recipe->Output()) ? E::Ok : E::NoSpace;
}

ETownCraftResult UTownCraftingSubsystem::Begin(ATownCharacterBase* User,TConstArrayView<FName> Board)
{
    const auto Result=Check(User,Board);
    if (Result!=ETownCraftResult::Ok) return Result;
    auto* ASC=User->GetAbilitySystemComponent();
    if (!ASC->FindAbilitySpecFromClass(UTownCraftAbility::StaticClass()))
        ASC->GiveAbility(FGameplayAbilitySpec(UTownCraftAbility::StaticClass(),1));
    auto* Bench=GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->ActivePoint(User);
    FJob Job;
    Job.User=User;
    Job.Bench=Bench;
    Job.Recipe=TownRecipes::Match(Board);
    Job.Ended=ASC->OnAbilityEnded.AddUObject(this,&ThisClass::OnWorkEnded,TWeakObjectPtr<ATownCharacterBase>(User));
    Jobs.Add(Job);
    // Walking away, or collecting the bench, ends the session and with it the work.
    Bench->OnEnded.AddUniqueDynamic(this,&ThisClass::OnLeft);
    if (!ASC->TryActivateAbilityByClass(UTownCraftAbility::StaticClass()))
    {
        ASC->OnAbilityEnded.Remove(Job.Ended);
        Jobs.RemoveAll([&](const FJob& J){ return J.User==User; });
        return ETownCraftResult::Busy;
    }
    if (User->IsPlayerControlled()) GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Craft"));
    return ETownCraftResult::Ok;
}

void UTownCraftingSubsystem::OnLeft(AActor* User,UTownInteractionPoint* Point,FGuid Id,bool bCompleted)
{
    auto* Worker=Cast<ATownCharacterBase>(User);
    if (Worker && IsWorking(Worker))
        Worker->GetAbilitySystemComponent()->CancelAbility(GetMutableDefault<UTownCraftAbility>());
}

void UTownCraftingSubsystem::OnWorkEnded(const FAbilityEndedData& Data,TWeakObjectPtr<ATownCharacterBase> Worker)
{
    if (!Data.AbilityThatEnded || !Data.AbilityThatEnded->IsA<UTownCraftAbility>()) return;
    const int32 Index=Jobs.IndexOfByPredicate([&](const FJob& Job){ return Job.User==Worker; });
    if (Index==INDEX_NONE) return;
    const FJob Job=Jobs[Index];
    Jobs.RemoveAt(Index);
    auto* User=Worker.Get();
    if (!User) return;
    User->GetAbilitySystemComponent()->OnAbilityEnded.Remove(Job.Ended);
    // The bench or the materials can have gone while working. Then nothing is spent.
    if (Data.bWasCancelled || !IsAtBench(User) ||
        !User->Inventory->TryExchange(Job.Recipe->Cost(),Job.Recipe->Output())) return;

    auto* Book=User->FindComponentByClass<UTownRecipeBookComponent>();
    const bool bNew=Book && Book->Learn(Job.Recipe->Result);
    if (!User->IsPlayerControlled()) return;
    const FText Name=TownItems::Find(Job.Recipe->Result)->Name;
    GetWorld()->GetSubsystem<UTownFeedback>()->Notify(bNew ?
        FText::Format(LOCTEXT("Discovered","새 제작법 발견!  {0}"),Name) :
        FText::Format(LOCTEXT("Made","{0}  +{1}"),Name,Job.Recipe->Yield),bNew ? TEXT("Catch") : TEXT("Pickup"),Job.Recipe->Result);
}

void UTownCraftingSubsystem::Deinitialize()
{
    for (const auto& Job : Jobs)
        if (auto* User=Job.User.Get()) User->GetAbilitySystemComponent()->OnAbilityEnded.Remove(Job.Ended);
    Jobs.Reset();
    Super::Deinitialize();
}
#undef LOCTEXT_NAMESPACE
