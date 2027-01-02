#pragma once

#include "Components/SceneComponent.h"
#include "GameplayTagContainer.h"
#include "TownInteractionPoint.generated.h"

class UTownInteractionPoint;

UENUM(BlueprintType)
enum class ETownAction : uint8 { Use, Talk, Tree, Fish, Pickup, Door, Sleep, Shop, Craft, Work, Look, Counter };

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FTownInteractionStarted, AActor*, User, UTownInteractionPoint*, Point, FGuid, InteractionId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FTownInteractionEnded, AActor*, User, UTownInteractionPoint*, Point, FGuid, InteractionId, bool, bCompleted);

// Describes one action at a world-space location on an actor.
UCLASS(ClassGroup=(Town), meta=(BlueprintSpawnableComponent))
class SUBPROJECT_API UTownInteractionPoint : public USceneComponent
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction")
    ETownAction Action = ETownAction::Use;

    // For a pond, measure from the shoreline rather than the centre of the water.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction", meta=(ClampMin="0",Units="cm"))
    float Radius = 0.f;

    // Zero keeps the character's normal reach. Doorways can have a closer activation zone.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interaction", meta=(ClampMin="0",Units="cm"))
    float ReachLimit = 0.f;

    double DistanceSquared(const FVector& From) const;
    FVector ClosestPoint(const FVector& From) const;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Fishing", meta=(ClampMin="0.1", Units="s"))
    float BiteDelay = 1.65f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction")
    FText DisplayName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction")
    FText Dialogue;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interaction")
    FText Prompt = NSLOCTEXT("TownInteraction", "Use", "사용하기");

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interaction")
    FGameplayTagContainer BlockedUserTags;

    // For the people who live here, not for guests from another island.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interaction")
    bool bHostOnly = false;

    // Shown to a guest who tries anyway.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interaction")
    FText HostOnlyReason = NSLOCTEXT("Town","NotForGuests","친구 섬에서는 쓸 수 없어요.");

    // Somebody who has time for everybody at once, like a shopkeeper.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interaction")
    bool bForEverybody = false;

    // What guests may use.
    bool IsShared() const { return !bHostOnly && Action!=ETownAction::Use; }
    // Any number of people at once. Everybody has a purse, a bag and a board of their own, and there is always room next to a bed.
    bool IsForEverybody() const
    {
        return bForEverybody || Action==ETownAction::Look || Action==ETownAction::Shop || Action==ETownAction::Craft || Action==ETownAction::Counter ||
            Action==ETownAction::Sleep || (Action==ETownAction::Work && !bHostOnly);
    }
    // Over as soon as it has begun.
    bool IsInstant() const { return Action==ETownAction::Tree || Action==ETownAction::Pickup || Action==ETownAction::Door; }

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction")
    bool bEnabled = true;

    UPROPERTY(BlueprintAssignable, Category="Interaction")
    FTownInteractionStarted OnStarted;

    UPROPERTY(BlueprintAssignable, Category="Interaction")
    FTownInteractionEnded OnEnded;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
};
