#pragma once

#include "GameplayTagContainer.h"
#include "Core/Interaction/TownFieldTools.h"
#include "Subsystems/WorldSubsystem.h"
#include "TownInteractionSubsystem.generated.h"

enum class ETownAction : uint8;
class UTownInteractionPoint;
class ATownCharacterBase;

// World-specific handlers perform inventory transactions without Core depending on concrete props.
DECLARE_DELEGATE_RetVal_ThreeParams(bool, FTownResolveItem, ATownCharacterBase*, UTownInteractionPoint*, FGuid);
DECLARE_DELEGATE_RetVal_TwoParams(bool, FTownUseDoor, ATownCharacterBase*, UTownInteractionPoint*);
DECLARE_DELEGATE_ThreeParams(FTownAskHost, ATownCharacterBase*, UTownInteractionPoint*, int32);
DECLARE_DELEGATE_TwoParams(FTownTellHost, ATownCharacterBase*, int32);
DECLARE_DELEGATE_RetVal_OneParam(bool, FTownIsHeld, const ATownCharacterBase*);
DECLARE_MULTICAST_DELEGATE_OneParam(FTownToolSwung, ATownCharacterBase*);
DECLARE_MULTICAST_DELEGATE_FourParams(FTownFishingStage, FGuid, ATownCharacterBase*, UTownInteractionPoint*, FGameplayTag);

UENUM(BlueprintType)
enum class ETownInteractionResult : uint8
{
    Available, Invalid, Disabled, Busy, BlockedByTag, OutOfRange, Obstructed, NeedsRod
};

UCLASS()
class SUBPROJECT_API UTownInteractionSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Interaction")
    void Advance(ATownCharacterBase* User);
    // The next step of what somebody is doing. False when they are doing nothing.
    bool AdvanceSession(ATownCharacterBase* User);
    // The same for a guest who has chosen this on their own computer. They are told why it did not work.
    void AdvanceTo(ATownCharacterBase* User,UTownInteractionPoint* Point);

    UFUNCTION(BlueprintCallable, Category="Interaction")
    bool CancelFor(ATownCharacterBase* User);

    UFUNCTION(BlueprintPure, Category="Interaction")
    UTownInteractionPoint* ActivePoint(ATownCharacterBase* User) const;

    // Different for every session, so a new talk with the same person can be told apart.
    FGuid ActiveId(ATownCharacterBase* User) const;

    // Rechecks distance, sight and tags for the session in progress.
    ETownInteractionResult CheckActive(ATownCharacterBase* User) const { return Validate(User,ActivePoint(User)); }

    TMap<FGameplayTag,FTownStartTool> ToolActions;
    FTownResolveItem ResolveItem;
    FTownUseDoor UseDoor;
    FTownFishingStage OnFishingStage;

    // On a guest's computer every step is a question to the host, and the answer comes back through Mirror.
    // Every message to the host has a number. The answer says which was the last one it has heard,
    // so an answer from before we changed our mind can be told apart, however late it comes.
    FTownAskHost AskHost;
    FTownTellHost StopHost;
    FTownTellHost SwungHost;
    void Mirror(ATownCharacterBase* User,FGuid Id,UTownInteractionPoint* Point,FGameplayTag State,bool bBite,int32 HeardSoFar);
    int32 Messages() const { return Sent; }
    // The host said this before it knew that the guest here had changed their mind.
    bool IsPast(int32 HeardSoFar) const { return HeardSoFar<Stopped; }
    // Whether a guest has to wait before starting anything new.
    FTownIsHeld IsHeld;
    UTownInteractionPoint* PointAt(ETownAction Action,const FVector& Place) const;
    FGameplayTag ActiveState(ATownCharacterBase* User) const;
    // A guest's computer learns here that somebody has started to use their tool.
    FTownToolSwung OnToolSwung;
    bool HasBite(ATownCharacterBase* User) const;
    bool ToggleRod(ATownCharacterBase* User);
    bool ToggleTool(ATownCharacterBase* User, int32 Index);
    bool SwingTool(ATownCharacterBase* User);
    void StopTool(ATownCharacterBase* User);
    FText GetPrompt(ATownCharacterBase* User) const;
    bool NeedsRodHint(ATownCharacterBase* User) const;

    void RegisterPoint(UTownInteractionPoint* Point);
    void UnregisterPoint(UTownInteractionPoint* Point);
    void RemoveUser(ATownCharacterBase* User);
    virtual void Deinitialize() override;

    UFUNCTION(BlueprintCallable, Category="Interaction")
    UTownInteractionPoint* FindNearest(ATownCharacterBase* User) const;

    UFUNCTION(BlueprintCallable, Category="Interaction")
    ETownInteractionResult CheckInteraction(ATownCharacterBase* User, UTownInteractionPoint* Point) const;

    // A valid ID means the start was accepted. OnStarted may finish synchronously.
    UFUNCTION(BlueprintCallable, Category="Interaction")
    FGuid StartInteraction(ATownCharacterBase* User, UTownInteractionPoint* Point);

    // Returns true only for a successful completion. Failed validation cancels the session.
    UFUNCTION(BlueprintCallable, Category="Interaction")
    bool CompleteInteraction(FGuid InteractionId);

    UFUNCTION(BlueprintCallable, Category="Interaction")
    bool CancelInteraction(FGuid InteractionId);

private:
    struct FSession
    {
        TWeakObjectPtr<ATownCharacterBase> User;
        TWeakObjectPtr<UTownInteractionPoint> Point;
        TWeakObjectPtr<ATownCharacterBase> Listener;
        FRotator ListenerFacing = FRotator::ZeroRotator;
        FGameplayTag State;
        FTimerHandle BiteTimer;
        bool bBite = false;
        bool bResolving = false;
    };

    TSet<TWeakObjectPtr<UTownInteractionPoint>> Points;
    TMap<FGuid, FSession> Sessions;
    ETownInteractionResult Validate(ATownCharacterBase* User, UTownInteractionPoint* Point) const;
    void SignalBite(FGuid Id);
    // Somebody in reach who is taken up by another person.
    bool TellBusy(ATownCharacterBase* User,const UTownInteractionPoint* Only) const;
    // On a guest's computer, the numbers of the last messages of each kind and of the last one the host has answered.
    int32 Sent = 0;
    int32 Asked = 0;
    int32 Swung = 0;
    int32 Stopped = 0;
    int32 Heard = 0;
    void Stop(ATownCharacterBase* User);
    bool EndSession(FGuid Id, bool bComplete);
};
