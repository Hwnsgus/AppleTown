#include "Town/Rest/TownRestSubsystem.h"
#include "Camera/PlayerCameraManager.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Object/Collectible/TownAppleTree.h"
#include "TimerManager.h"

namespace
{
constexpr float SleepFade=.7f;
constexpr FLinearColor NightColor(.012f,.018f,.045f);
}

bool UTownRestSubsystem::IsChoosing(ATownCharacterBase* User) const
{
    const auto* Point=GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->ActivePoint(User);
    return !bAsleep && Point && Point->Action==ETownAction::Sleep;
}

bool UTownRestSubsystem::SleepUntil(ATownCharacterBase* User,ETownPhase Phase)
{
    auto* PC=User ? Cast<APlayerController>(User->GetController()) : nullptr;
    if (!PC || Phase>=ETownPhase::Any || !IsChoosing(User)) return false;
    // Completing validates the bed again. A bed collected in the meantime cancels the sleep.
    auto* Interactions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    if (Interactions->CheckActive(User)!=ETownInteractionResult::Available)
    {
        Interactions->CancelFor(User);
        return false;
    }
    Interactions->CancelFor(User);
    bAsleep=true;
    if (PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(0,1,SleepFade,NightColor,false,true);
    GetWorld()->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateUObject(this,&ThisClass::Wake,Phase),SleepFade+.5f,false);
    return true;
}

void UTownRestSubsystem::Wake(ETownPhase Phase)
{
    auto* Clock=GetWorld()->GetSubsystem<UTownClockSubsystem>();
    const double Skipped=Clock->SkipTo(Phase);
    for (TActorIterator<ATownAppleTree> Tree(GetWorld());Tree;++Tree)
        if (!Tree->IsRipe()) Tree->SetRemaining(Tree->Remaining()-float(Skipped));
    bAsleep=false;
    if (auto* PC=GetWorld()->GetFirstPlayerController(); PC && PC->PlayerCameraManager)
        PC->PlayerCameraManager->StartCameraFade(1,0,SleepFade,NightColor);
    GetWorld()->GetSubsystem<UTownFeedback>()->Notify(FText::Format(NSLOCTEXT("TownRest","Awake","잘 잤다! {0}일째 {1}|hpp(이에요,예요)."),
        Clock->Day(),UTownClockSubsystem::PhaseName(Clock->Phase())),TEXT("Chat"));
}

void UTownRestSubsystem::Deinitialize()
{
    GetWorld()->GetTimerManager().ClearTimer(Timer);
    Super::Deinitialize();
}
