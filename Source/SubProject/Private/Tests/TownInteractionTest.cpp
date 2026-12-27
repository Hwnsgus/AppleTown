#include "Core/Interaction/TownInteractionSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "AbilitySystemComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "GameFramework/SpringArmComponent.h"
#include "Player/Input/TownController.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "Object/TownProp.h"
#include "Misc/Paths.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Tests/AutomationEditorCommon.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_InteractionTest, "Test.Interaction.Blocked");

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTownCheckInteractionPIE, FAutomationTestBase*, Test, double, Deadline);

bool FTownCheckInteractionPIE::Update()
{
    UWorld* World = GEditor->PlayWorld;
    if (!World || !World->HasBegunPlay())
    {
        if (FPlatformTime::Seconds() < Deadline) return false;
        Test->AddError(TEXT("PIE did not begin within 30 seconds"));
        return true;
    }
    auto* Manager = World->GetSubsystem<UTownInteractionSubsystem>();
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Player = World->SpawnActor<ATownPlayerCharacter>(FVector(0,0,500), FRotator::ZeroRotator, Params);
    auto* Resident = World->SpawnActor<ATownNPCCharacter>(FVector(140,0,500), FRotator::ZeroRotator, Params);
    auto* Other = World->SpawnActor<ATownNPCCharacter>(FVector(140,150,500), FRotator::ZeroRotator, Params);
    if (!Manager || !Player || !Resident || !Other)
    {
        Test->AddError(TEXT("Missing interaction participants"));
        return true;
    }

    UTownInteractionPoint* Point = Resident->TalkPoint;
    using E = ETownInteractionResult;
    Test->TestTrue(TEXT("Nearest"), Manager->FindNearest(Player) == Point);
    Test->TestTrue(TEXT("Reject self"), Manager->CheckInteraction(Resident, Point) == E::Invalid);
    Point->bEnabled = false;
    Test->TestFalse(TEXT("Disabled"), Manager->StartInteraction(Player, Point).IsValid());
    Point->bEnabled = true;
    Point->BlockedUserTags.AddTag(TAG_InteractionTest);
    Player->GetAbilitySystemComponent()->AddLooseGameplayTag(TAG_InteractionTest);
    Test->TestTrue(TEXT("Blocked"), Manager->CheckInteraction(Player, Point) == E::BlockedByTag);
    Player->GetAbilitySystemComponent()->RemoveLooseGameplayTag(TAG_InteractionTest);

    auto* PC = Cast<ATownController>(World->GetFirstPlayerController());
    Test->TestTrue(TEXT("Default controller"), PC && PC->GetPawn<ATownPlayerCharacter>());
    int32 Trees = 0, Ponds = 0;
    for (TActorIterator<ATownProp> It(World); It; ++It)
    {
        if (It->Point->Action == ETownAction::Tree) ++Trees;
        if (It->Point->Action == ETownAction::Fish) ++Ponds;
    }
    Test->TestTrue(TEXT("Prototype loaded"), Trees > 0 && Ponds == 1);
    if (PC)
    {
        PC->bBagOpen = true;
        PC->ToggleRod();
        Test->TestTrue(TEXT("Equip from bag"), PC->HasRod());
        PC->bBagOpen = true;
        PC->ToggleRod();
        Test->TestFalse(TEXT("Unequip from bag"), PC->HasRod());
    }
    const FRotator CameraRotation = Player->Boom->GetComponentRotation();
    Player->SetActorRotation(FRotator(0,180,0));
    Test->TestTrue(TEXT("Fixed view"), CameraRotation.Equals(Player->Boom->GetComponentRotation()));
    auto* ASC = Player->GetAbilitySystemComponent();
    auto Press = [ASC, this]()
    {
        Test->TestTrue(TEXT("Activate contextual ability"), ASC->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()));
    };
    const FRotator InitialFacing=Resident->GetActorRotation();
    Press();
    Test->TestTrue(TEXT("Talking"), ASC->HasMatchingGameplayTag(TownTags::Talking));
    Test->TestTrue(TEXT("Resident participates"),Resident->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Talking));
    Test->TestTrue(TEXT("Resident faces player"),Resident->GetActorForwardVector().X<-.9);
    Test->TestTrue(TEXT("Listener cannot start a second conversation"),Manager->CheckInteraction(Resident,Other->TalkPoint)==E::Busy);
    Press();
    Test->TestFalse(TEXT("Dialogue closed"), ASC->HasMatchingGameplayTag(TownTags::Talking));
    Test->TestFalse(TEXT("Resident released"),Resident->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Talking));
    Test->TestTrue(TEXT("Idle facing restored"),InitialFacing.Equals(Resident->GetActorRotation()));
    Point->Action = ETownAction::Fish;
    Test->TestTrue(TEXT("Rod required"), Manager->CheckInteraction(Player,Point) == E::NeedsRod);
    ASC->AddLooseGameplayTag(TownTags::Rod);
    Press();
    Test->TestTrue(TEXT("Ready"), ASC->HasMatchingGameplayTag(TownTags::Preparing));
    Press();
    Test->TestTrue(TEXT("Fishing"), ASC->HasMatchingGameplayTag(TownTags::Fishing));
    Press();
    Test->TestTrue(TEXT("Early reel ignored"), ASC->HasMatchingGameplayTag(TownTags::Fishing));
    Manager->CancelFor(Player);
    Test->TestFalse(TEXT("Fishing cleanup"), ASC->HasMatchingGameplayTag(TownTags::Fishing));
    Press();
    Manager->CancelFor(Player);
    Test->TestFalse(TEXT("Cancelled"), ASC->HasMatchingGameplayTag(TownTags::Preparing));
    ASC->RemoveLooseGameplayTag(TownTags::Rod);
    Point->Action = ETownAction::Tree;
    Press();
    Test->TestNull(TEXT("Tree immediately released"), Manager->ActivePoint(Player));
    Point->Action = ETownAction::Talk;
    const FGuid First = Manager->StartInteraction(Player, Point);
    Test->TestTrue(TEXT("Player start"), First.IsValid());
    Test->TestTrue(TEXT("Exclusive"), Manager->CheckInteraction(Other, Point) == E::Busy);
    Test->TestTrue(TEXT("Cancel"), Manager->CancelInteraction(First));
    const FGuid Second = Manager->StartInteraction(Other, Point);
    Test->TestFalse(TEXT("Stale ID"), Manager->CompleteInteraction(First));
    Test->TestTrue(TEXT("NPC completes"), Manager->CompleteInteraction(Second));
    Test->TestFalse(TEXT("Only once"), Manager->CompleteInteraction(Second));

    const FGuid Third = Manager->StartInteraction(Player, Point);
    Player->SetActorLocation(FVector(-500,0,500));
    Test->TestTrue(TEXT("Range"), Manager->CheckInteraction(Player, Point) == E::OutOfRange);
    Test->TestTrue(TEXT("Revalidate"), Third.IsValid() && !Manager->CompleteInteraction(Third));
    Player->SetActorLocation(FVector(0,0,500));
    const FGuid Fourth = Manager->StartInteraction(Player, Point);
    Resident->Destroy();
    Test->TestTrue(TEXT("Target removed"), Fourth.IsValid() && !Manager->CancelInteraction(Fourth));
    Other->SetActorLocation(FVector(130,0,500));
    const FGuid Fifth = Manager->StartInteraction(Player, Other->TalkPoint);
    Player->Destroy();
    Test->TestTrue(TEXT("User removed"), Fifth.IsValid() && !Manager->CancelInteraction(Fifth));
    Other->Destroy();
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownInteractionTest, "SubProject.Interaction.PIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownInteractionTest::RunTest(const FString& Parameters)
{
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir() / TEXT("SubProject/Town/Prototype/L_Town.umap"));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownCheckInteractionPIE(this, FPlatformTime::Seconds() + 30.0));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
