#include "Core/Character/TownWalkComponent.h"
#include "GameFramework/Character.h"

namespace
{
class FTownMove : public FSavedMove_Character
{
public:
    bool bRan = false;

    virtual void Clear() override
    {
        FSavedMove_Character::Clear();
        bRan=false;
    }

    virtual void SetMoveFor(ACharacter* Owner,float Seconds,FVector const& Push,FNetworkPredictionData_Client_Character& Data) override
    {
        FSavedMove_Character::SetMoveFor(Owner,Seconds,Push,Data);
        bRan=CastChecked<UTownWalkComponent>(Owner->GetCharacterMovement())->IsRunning();
    }

    virtual bool CanCombineWith(const FSavedMovePtr& Next,ACharacter* Owner,float MaxDelta) const override
    {
        return bRan==static_cast<const FTownMove*>(Next.Get())->bRan && FSavedMove_Character::CanCombineWith(Next,Owner,MaxDelta);
    }

    virtual uint8 GetCompressedFlags() const override
    {
        return FSavedMove_Character::GetCompressedFlags() | (bRan ? FLAG_Custom_0 : 0);
    }
};

class FTownMoves : public FNetworkPredictionData_Client_Character
{
public:
    using FNetworkPredictionData_Client_Character::FNetworkPredictionData_Client_Character;
    virtual FSavedMovePtr AllocateNewMove() override { return MakeShared<FTownMove>(); }
};
}

float UTownWalkComponent::GetMaxSpeed() const
{
    return Super::GetMaxSpeed()*(bRunning && IsMovingOnGround() ? RunRate : 1.f);
}

void UTownWalkComponent::UpdateFromCompressedFlags(uint8 Flags)
{
    Super::UpdateFromCompressedFlags(Flags);
    bRunning=(Flags&FSavedMove_Character::FLAG_Custom_0)!=0;
}

bool UTownWalkComponent::ClientUpdatePositionAfterServerUpdate()
{
    // Replaying old moves must not leave their speed behind.
    TGuardValue<bool> Keep(bRunning,bRunning);
    return Super::ClientUpdatePositionAfterServerUpdate();
}

FNetworkPredictionData_Client* UTownWalkComponent::GetPredictionData_Client() const
{
    if (!ClientPredictionData) const_cast<UTownWalkComponent*>(this)->ClientPredictionData=new FTownMoves(*this);
    return ClientPredictionData;
}
