#include "Core/GAS/TownFieldAbility.h"
#include "AbilitySystemComponent.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/GAS/TownRestAbility.h"
#include "Core/GAS/TownRunAbility.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace TownTags
{
    UE_DEFINE_GAMEPLAY_TAG(UsingTool,"State.Work.UsingTool");
}

UTownFieldAbility::UTownFieldAbility()
{
    InstancingPolicy=EGameplayAbilityInstancingPolicy::InstancedPerActor;
    // A guest's key press reaches the host, where the site, the bag and the time are checked.
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
    ActivationOwnedTags.AddTag(TownTags::UsingTool);
    for (const auto Tag : TArray<FGameplayTag>{TownTags::Talking,TownTags::Decorating,TownTags::Running,
        TownTags::Resting,TownTags::Asleep,TownTags::Preparing,TownTags::Fishing,TownTags::Finished})
        ActivationBlockedTags.AddTag(Tag);
}

void UTownFieldAbility::ActivateAbility(FGameplayAbilitySpecHandle Handle,const FGameplayAbilityActorInfo* Info,
    FGameplayAbilityActivationInfo Activation,const FGameplayEventData* Data)
{
    auto* User=Cast<ATownCharacterBase>(Info->AvatarActor.Get());
    auto* Actions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    // The last steps of a guest arrive a little late.
    const double Still=User && User->IsVisitor() ? 120. : 1.;
    if (User && User->IsPlayerControlled() && User->GetVelocity().Size2D()<Still && !Actions->ActivePoint(User) &&
        !(User->IsRemoteGuest() && Actions->IsHeld.IsBound() && Actions->IsHeld.Execute(User)))
    {
        const int32 Index=TownFieldTools::Equipped(*User->GetAbilitySystemComponent());
        if (Index>0)
        {
            Equipment=TownFieldTools::List()[Index].Tag;
            const auto* Start=Actions->ToolActions.Find(Equipment);
            if (Start && Start->IsBound() && CommitAbility(Handle,Info,Activation))
            {
                Origin=User->GetActorLocation();
                auto Task=Start->Execute(User);
                if (Task.Resolve)
                {
                    Resolve=MoveTemp(Task.Resolve);
                    Deadline=GetWorld()->GetTimeSeconds()+Task.Seconds;
                    GetWorld()->GetTimerManager().SetTimer(Timer,this,&ThisClass::Check,.04f,true);
                    return;
                }
            }
        }
    }
    EndAbility(Handle,Info,Activation,true,true);
}

void UTownFieldAbility::Check()
{
    auto* User=Cast<ATownCharacterBase>(GetAvatarActorFromActorInfo());
    if (!IsValid(User) || !User->IsPlayerControlled() || !User->GetActorLocation().Equals(Origin,User->IsVisitor() ? 25. : 3.) ||
        !User->GetAbilitySystemComponent()->HasMatchingGameplayTag(Equipment) ||
        User->GetAbilitySystemComponent()->HasAnyMatchingGameplayTags(ActivationBlockedTags) ||
        GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->ActivePoint(User))
    {
        K2_CancelAbility();
        return;
    }
    if (GetWorld()->GetTimeSeconds()>=Deadline)
    {
        auto Finish=MoveTemp(Resolve);
        const bool bSuccess=Finish(true);
        if (IsActive()) EndAbility(CurrentSpecHandle,CurrentActorInfo,CurrentActivationInfo,true,!bSuccess);
    }
}

void UTownFieldAbility::EndAbility(FGameplayAbilitySpecHandle Handle,const FGameplayAbilityActorInfo* Info,
    FGameplayAbilityActivationInfo Activation,bool bReplicate,bool bCancelled)
{
    if (GetWorld()) GetWorld()->GetTimerManager().ClearTimer(Timer);
    if (Resolve)
    {
        auto Abort=MoveTemp(Resolve);
        Abort(false);
    }
    Super::EndAbility(Handle,Info,Activation,bReplicate,bCancelled);
}
