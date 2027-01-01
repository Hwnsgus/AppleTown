#include "Core/Character/TownCharacterBase.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Core/GAS/TownAttributeSet.h"
#include "Core/GAS/TownRunAbility.h"
#include "Core/GAS/TownRestAbility.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Player/Input/TownLookAround.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Engine.h"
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
    auto* Move=Player->GetCharacterMovement();
    Move->SetMovementMode(MOVE_Walking);
    const float BaseSpeed=Move->GetMaxSpeed();
    TestTrue(TEXT("Start running"),PlayerASC->TryActivateAbilityByClass(UTownRunAbility::StaticClass()));
    TestTrue(TEXT("Faster than walking"),Move->GetMaxSpeed()>BaseSpeed*1.5f);
    const float Fast=Move->GetMaxSpeed();
    PlayerASC->TryActivateAbilityByClass(UTownRunAbility::StaticClass());
    TestEqual(TEXT("No stacking"),Move->GetMaxSpeed(),Fast);
    PlayerASC->CancelAllAbilities();
    TestEqual(TEXT("Restore walking"),Move->GetMaxSpeed(),BaseSpeed);
    TestFalse(TEXT("Run tag removed"),PlayerASC->HasMatchingGameplayTag(TownTags::Running));
    PlayerASC->AddLooseGameplayTag(TownTags::Sitting);
    TestFalse(TEXT("Cannot run seated"),PlayerASC->TryActivateAbilityByClass(UTownRunAbility::StaticClass()));
    PlayerASC->RemoveLooseGameplayTag(TownTags::Sitting);
    for (const FString& Side : {FString(TEXT("L")),FString(TEXT("R"))})
    {
        auto Joint=[&](const TCHAR* Name){ return FindObject<UStaticMeshComponent>(Player,*(FString(Name)+Side)); };
        auto CheckLink=[&](const TCHAR* Name,const TCHAR* Parent)
        {
            auto* Piece=Joint(Name);
            TestTrue(Name,Piece && Piece->GetStaticMesh() && Piece->GetAttachParent()==Joint(Parent));
        };
        CheckLink(TEXT("Forearm"),TEXT("Arm"));
        CheckLink(TEXT("Shin"),TEXT("Leg"));
        CheckLink(TEXT("Foot"),TEXT("Shin"));
        if (auto* Shin=Joint(TEXT("Shin")))
        {
            const auto PeakBend=[&](float Rate)
            {
                Move->Velocity=FVector(Rate,0,0);
                double Peak=0.;
                for (int32 Frame=0;Frame<60;++Frame)
                {
                    Player->Tick(1.f/60);
                    if (Frame>=30) Peak=FMath::Max(Peak,-Shin->GetRelativeRotation().Pitch);
                }
                return Peak;
            };
            const double WalkBend=PeakBend(BaseSpeed);
            const double RunBend=PeakBend(Fast);
            TestTrue(TEXT("Knee flexion increases during a run"),WalkBend>20 && RunBend>WalkBend+30);
            TestTrue(TEXT("Knee settles after a stop"),PeakBend(0)<1.);
        }
    }
    auto* Pan=NewObject<UTownLookAround>(NewObject<ULocalPlayer>(GEngine));
    auto* Boom=CastChecked<ATownPlayerCharacter>(Player)->Boom.Get();
    const FVector Home=Boom->TargetOffset;
    Pan->Begin(Boom,FVector2D(25,25));
    Pan->Update(.1f,FVector2D(1200,1200),720);
    TestTrue(TEXT("Pan is bounded"),FMath::IsNearlyEqual((Boom->TargetOffset-Home).Size(),520.,.01));
    Pan->Release();
    for (int32 Frame=0;Frame<90;++Frame) Pan->Update(.016f,{},720);
    TestTrue(TEXT("Returns home"),!Pan->Active() && Home.Equals(Boom->TargetOffset));
    Pan->Begin(Boom,FVector2D::ZeroVector);
    Pan->Update(.016f,{},0);
    TestFalse(TEXT("Release on focus loss"),Pan->Active());
    TestTrue(TEXT("Another run after cancellation"),PlayerASC->TryActivateAbilityByClass(UTownRunAbility::StaticClass()));
    Player->Destroy();
    NPC->Destroy();
    return true;
}
#endif
