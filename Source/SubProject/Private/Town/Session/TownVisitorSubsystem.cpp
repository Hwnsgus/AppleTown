#include "Town/Session/TownVisitorSubsystem.h"
#include "Core/Character/TownCharacterBase.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Town/Decoration/TownEditPassComponent.h"
#include "Town/Session/TownSessionSubsystem.h"

TArray<FTownVisitor> UTownVisitorSubsystem::List() const
{
    TArray<FTownVisitor> Result;
    const auto* Session=GetWorld()->GetGameInstance()->GetSubsystem<UTownSessionSubsystem>();
    for (TActorIterator<ATownCharacterBase> It(GetWorld());It;++It)
    {
        const auto* State=It->IsRemoteGuest() ? It->GetPlayerState() : nullptr;
        if (State) Result.Add({State->GetPlayerId(),State->GetPlayerName(),UTownEditPassComponent::Allows(*It),
            Session->IsSendingHome(It->GetController<APlayerController>())});
    }
    Result.Sort([](const FTownVisitor& A,const FTownVisitor& B){ return A.Id<B.Id; });
    return Result;
}

ATownCharacterBase* UTownVisitorSubsystem::Find(int32 Id) const
{
    for (TActorIterator<ATownCharacterBase> It(GetWorld());It;++It)
        if (It->IsRemoteGuest() && It->GetPlayerState() && It->GetPlayerState()->GetPlayerId()==Id) return *It;
    return nullptr;
}

bool UTownVisitorSubsystem::AllowEditing(int32 Id,bool bNow) const
{
    const auto* Guest=Find(Id);
    auto* Pass=Guest ? Guest->FindComponentByClass<UTownEditPassComponent>() : nullptr;
    if (Pass) Pass->Allow(bNow);
    return Pass!=nullptr;
}

bool UTownVisitorSubsystem::SendHome(int32 Id) const
{
    const auto* Guest=Find(Id);
    auto* PC=Guest ? Guest->GetController<APlayerController>() : nullptr;
    return PC && AllowEditing(Id,false) && GetWorld()->GetGameInstance()->GetSubsystem<UTownSessionSubsystem>()->SendHome(*PC);
}
