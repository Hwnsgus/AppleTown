#include "NPC/Service/TownServiceManager.h"
#include "Business/Startup/TownBusinessSubsystem.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Engine/World.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Housing/TownLoanSubsystem.h"
#include "Town/Museum/TownMuseumSubsystem.h"
#include "Town/Shop/TownBoutiqueSubsystem.h"

bool UTownServiceManager::IsServing(ATownCharacterBase* User) const
{
    const auto* NPC=GetOuterATownServiceNPC();
    const auto* World=NPC->GetWorld();
    if (!World || !IsValid(User) || !User->IsPlayerControlled()) return false;
    const auto* Actions=World->GetSubsystem<UTownInteractionSubsystem>();
    return Actions->ActivePoint(User)==NPC->TalkPoint && Actions->CheckActive(User)==ETownInteractionResult::Available;
}

bool UTownServiceManager::Offers(ETownService Service) const
{
    return GetOuterATownServiceNPC()->Services.Contains(Service);
}

FText UTownServiceManager::Say(const AActor* User,FName Topic) const
{
    const auto* NPC=GetOuterATownServiceNPC();
    return NPC->Profile ? NPC->GetWorld()->GetSubsystem<UTownNeighborSubsystem>()->Line(*NPC->Profile,User,Topic) : FText::GetEmpty();
}

ETownBusinessResult UTownServiceManager::Found(ATownCharacterBase* User,FName Trade,const FString& Name) const
{
    if (!Serves(User,ETownService::Startup)) return ETownBusinessResult::NotHere;
    return User->GetWorld()->GetSubsystem<UTownBusinessSubsystem>()->Found(User,Trade,Name);
}

ETownRepayResult UTownServiceManager::Repay(ATownCharacterBase* User,int32 Amount) const
{
    if (!Serves(User,ETownService::HomeLoan)) return ETownRepayResult::Nothing;
    return User->GetWorld()->GetSubsystem<UTownLoanSubsystem>()->Repay(User,Amount);
}

ETownDonation UTownServiceManager::Donate(ATownCharacterBase* User,FName Item) const
{
    if (!Serves(User,ETownService::Museum)) return ETownDonation::Missing;
    return User->GetWorld()->GetSubsystem<UTownMuseumSubsystem>()->Donate(User,Item);
}

ETownClothResult UTownServiceManager::BuyCloth(ATownCharacterBase* User,const FTownCloth& Cloth) const
{
    if (!Serves(User,ETownService::BuyClothes)) return ETownClothResult::Closed;
    return User->GetWorld()->GetSubsystem<UTownBoutiqueSubsystem>()->Buy(User,Cloth);
}

ETownClothResult UTownServiceManager::SellCloth(ATownCharacterBase* User,const FTownCloth& Cloth) const
{
    if (!Serves(User,ETownService::SellClothes)) return ETownClothResult::Closed;
    return User->GetWorld()->GetSubsystem<UTownBoutiqueSubsystem>()->Sell(User,Cloth);
}

bool UTownServiceManager::Decorate(ATownCharacterBase* User) const
{
    if (!Serves(User,ETownService::Decorate) || !User->GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->IsAvailable()) return false;
    return User->GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->CancelFor(User);
}
