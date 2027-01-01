#pragma once

#include "Engine/LocalPlayer.h"
#include "TownLocalPlayer.generated.h"

// The engine introduces a player with the name of their Windows account, which is often a real name.
// Nothing about the account leaves this computer. The host makes up a name instead.
UCLASS()
class SUBPROJECT_API UTownLocalPlayer : public ULocalPlayer
{
    GENERATED_BODY()
public:
    virtual FString GetNickname() const override { return {}; }
    virtual FString GetGameLoginOptions() const override;
    virtual FUniqueNetIdRepl GetPreferredUniqueNetId() const override { return {}; }
};
