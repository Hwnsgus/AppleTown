#pragma once

#include "Components/ActorComponent.h"
#include "TownEditPassComponent.generated.h"

class ATownCharacterBase;

enum class ETownEdit : uint8 { Take, Rotate, Paint };

// Whether one guest may change the host's island, and what they ask for. It only carries this.
// UTownGuestEditSubsystem reads it on both sides. It ends with the visit.
UCLASS()
class SUBPROJECT_API UTownEditPassComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UTownEditPassComponent();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // At home always. On a friend's island only with permission.
    static bool Allows(const ATownCharacterBase* User);
    ATownCharacterBase* User() const;
    bool IsAllowed() const { return bAllowed; }
    void Allow(bool bNow);

    // What this guest's spade does, by number. Known on the host's computer.
    int32 Seed() const { return Chosen; }
    UFUNCTION(Server,Reliable)
    void ServerChoose(uint8 Number);

    UFUNCTION(Server,Reliable)
    void ServerEdit(uint8 What,FIntPoint Cell,uint8 Path);
    UFUNCTION(Client,Reliable)
    void ClientEdited(uint8 What,uint8 Result,FName Item,bool bOwn);

private:
    UPROPERTY(ReplicatedUsing=OnRep_Allowed)
    bool bAllowed = false;
    uint8 Chosen = 0;
    UFUNCTION()
    void OnRep_Allowed();
};
