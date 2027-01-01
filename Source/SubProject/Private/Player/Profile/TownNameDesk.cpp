#include "Player/Profile/TownNameDesk.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Player/Input/TownController.h"
#include "Player/UI/TownNameField.h"
#include "Town/Save/TownOrchardSave.h"
#include "Town/Session/TownNameSubsystem.h"

#define LOCTEXT_NAMESPACE "TownNameDesk"

TConstArrayView<const TCHAR*> UTownNameDesk::Ideas()
{
    static const TCHAR* const All[]={TEXT("토리"),TEXT("보리"),TEXT("하루"),TEXT("모카")};
    return All;
}

void UTownNameDesk::Deinitialize()
{
    Holder.Reset();
    Super::Deinitialize();
}

void UTownNameDesk::Open(ATownController* PC)
{
    const auto* Player=PC ? PC->GetPawn<ATownCharacterBase>() : nullptr;
    if (IsOpen() || !Player || PC->GetLocalPlayer()!=GetLocalPlayer()) return;
    Holder=PC;
    const FString Name=UTownNameSubsystem::Chosen(Player);
    bFirst=Name.IsEmpty();
    GetLocalPlayer()->GetSubsystem<UTownNameField>()->Begin(Name,LOCTEXT("Hint","이름을 써 주세요"),
        FSimpleDelegate::CreateUObject(this,&ThisClass::Submit),FSimpleDelegate::CreateUObject(this,&ThisClass::Cancel));
    PC->GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Bag"),1.1f);
}

void UTownNameDesk::AskOnce(ATownController* PC)
{
    const auto* Player=PC->GetPawn<ATownCharacterBase>();
    // Only where the answer can be kept. Pictures and tests have no save and are not interrupted.
    if (IsOpen() || !Player || GIsAutomationTesting || !UTownNameSubsystem::Chosen(Player).IsEmpty() ||
        !PC->GetWorld()->GetSubsystem<UTownOrchardSaveSubsystem>()->IsKeeping()) return;
    PC->PutAway();
    Open(PC);
}

void UTownNameDesk::Close()
{
    if (!IsOpen()) return;
    Holder.Reset();
    GetLocalPlayer()->GetSubsystem<UTownNameField>()->Finish();
}

void UTownNameDesk::Cancel()
{
    auto* PC=Holder.Get();
    if (!PC) return;
    if (!bFirst) { Close(); return; }
    PC->GetWorld()->GetSubsystem<UTownFeedback>()->Notify(LOCTEXT("First","먼저 이름을 정해 주세요."),TEXT("Full"));
    GetLocalPlayer()->GetSubsystem<UTownNameField>()->Focus();
}

void UTownNameDesk::Submit()
{
    auto* PC=Holder.Get();
    auto* Player=PC ? PC->GetPawn<ATownCharacterBase>() : nullptr;
    if (!Player) return;
    auto* World=PC->GetWorld();
    auto* Field=GetLocalPlayer()->GetSubsystem<UTownNameField>();
    auto* Feedback=World->GetSubsystem<UTownFeedback>();
    const FString Typed=Field->Text().TrimStartAndEnd();
    const bool bLong=Typed.Len()>UTownNameSubsystem::Limit;
    if (bLong || !World->GetSubsystem<UTownNameSubsystem>()->Choose(*Player,Typed))
    {
        // What was typed stays, so it can be changed.
        Feedback->Notify(bLong ? LOCTEXT("Long","이름은 10자까지 쓸 수 있어요.") : LOCTEXT("Blank","이름을 먼저 써 주세요."),TEXT("Full"));
        Field->Focus();
        return;
    }
    Feedback->Notify(FText::Format(bFirst ? LOCTEXT("Hello","{0} 님, 반가워요!") : LOCTEXT("Changed","이제 {0} 님이라고 부를게요."),
        FText::FromString(UTownNameSubsystem::Chosen(Player))),TEXT("Catch"));
    Close();
}

void UTownNameDesk::Click(FName Button)
{
    const int32 Index=Button.GetNumber()-1;
    auto* Field=GetLocalPlayer()->GetSubsystem<UTownNameField>();
    if (Button==TEXT("NameDone")) Submit();
    else if (Button==TEXT("NameCancel")) Cancel();
    else if (Button==TEXT("NameFocus")) Field->Focus();
    else if (Button.GetComparisonIndex()==FName(TEXT("NameIdea")).GetComparisonIndex() && Ideas().IsValidIndex(Index)) Field->Fill(Ideas()[Index]);
}
#undef LOCTEXT_NAMESPACE
