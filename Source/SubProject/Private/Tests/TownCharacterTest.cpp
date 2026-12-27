#include "Core/Character/TownCharacterBase.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Core/GAS/TownAttributeSet.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Tests/AutomationEditorCommon.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownCharacterTest, "SubProject.GAS.Characters",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownCharacterTest::RunTest(const FString& Parameters)
{
    UWorld* World = FAutomationEditorCommonUtils::CreateNewMap();
    if (!TestNotNull(TEXT("World"), World)) return false;

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    ATownCharacterBase* Player = World->SpawnActor<ATownPlayerCharacter>(Params);
    ATownCharacterBase* NPC = World->SpawnActor<ATownNPCCharacter>(Params);
    if (!TestNotNull(TEXT("Player"), Player) || !TestNotNull(TEXT("NPC"), NPC)) return false;

    const FGameplayAttribute Speed = UTownAttributeSet::GetWorkSpeedMultiplierAttribute();
    for (ATownCharacterBase* Character : {Player, NPC})
    {
        Character->DispatchBeginPlay();
        UAbilitySystemComponent* ASC = Character->GetAbilitySystemComponent();
        if (!TestNotNull(TEXT("ASC"), ASC)) return false;
        if (!TestTrue(TEXT("Work attributes registered"), ASC->HasAttributeSetForAttribute(Speed))) return false;
        TestEqual(TEXT("Single ASC"), TInlineComponentArray<UAbilitySystemComponent*>(Character).Num(), 1);
        TestTrue(TEXT("Owner"), ASC->GetOwnerActor() == Character);
        TestTrue(TEXT("Avatar"), ASC->GetAvatarActor() == Character);
        TestEqual(TEXT("Default speed"), ASC->GetNumericAttribute(Speed), 1.f);
    }

    UAbilitySystemComponent* PlayerASC = Player->GetAbilitySystemComponent();
    PlayerASC->SetNumericAttributeBase(Speed, 2.f);
    TestEqual(TEXT("Modified speed"), PlayerASC->GetNumericAttribute(Speed), 2.f);
    TestEqual(TEXT("Independent NPC"), NPC->GetAbilitySystemComponent()->GetNumericAttribute(Speed), 1.f);
    PlayerASC->SetNumericAttributeBase(Speed, -1.f);
    TestEqual(TEXT("Lower bound"), PlayerASC->GetNumericAttribute(Speed), 0.f);
    Player->Destroy();
    NPC->Destroy();
    return true;
}
#endif
