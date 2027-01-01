#include "Town/Session/TownLocalPlayer.h"
#include "Engine/GameInstance.h"
#include "Town/Session/TownSessionSubsystem.h"

FString UTownLocalPlayer::GetGameLoginOptions() const
{
    const auto* Session=GetGameInstance() ? GetGameInstance()->GetSubsystem<UTownSessionSubsystem>() : nullptr;
    return Session ? Session->LoginOptions() : FString();
}
