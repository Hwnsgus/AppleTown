#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "AbilitySystemComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "Misc/AutomationTest.h"
#include "Object/Collectible/TownCoast.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Input/TownController.h"
#include "Tests/AutomationEditorCommon.h"
#include "Town/Environment/TownGrid.h"

DEFINE_LATENT_AUTOMATION_COMMAND_THREE_PARAMETER(FTownSeaRoute,FAutomationTestBase*,Test,TSharedRef<int32>,Step,double,Deadline);

bool FTownSeaRoute::Update()
{
    if (FPlatformTime::Seconds()>Deadline) { Test->AddError(FString::Printf(TEXT("Sea PIE timeout at %d"),*Step)); return true; }
    UWorld* World=GEditor->PlayWorld;
    if (!World || !World->HasBegunPlay() || World->GetTimeSeconds()<.35f) return false;
    auto* PC=Cast<ATownController>(World->GetFirstPlayerController());
    auto* User=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    if (!Test->TestNotNull(TEXT("Player"),User)) return true;
    auto* Manager=World->GetSubsystem<UTownInteractionSubsystem>();
    const auto Press=[&]{ User->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()); };
    const auto Catch=[&]
    {
        for (const auto& Slot : User->Inventory->Snapshot()) if (Slot.Item.ToString().StartsWith(TEXT("Fish."))) return Slot.Item;
        return FName();
    };
    const auto Stand=[&](FVector At){ At.Z=92; User->SetActorLocation(At,false,nullptr,ETeleportType::TeleportPhysics); };
    ATownGrid* Island=nullptr;
    for (TActorIterator<ATownGrid> It(World);It;++It) if (It->Beach>0) Island=*It;
    if (!Test->TestNotNull(TEXT("Island"),Island)) return true;
    const FVector2D Land=FVector2D(Island->WalkableSize().Y,Island->WalkableSize().X)*.5*Island->TileCm;
    if (*Step==0)
    {
        Stand({Land.X-42,30,0});
        Test->TestTrue(TEXT("The rod is asked for at the sea"),Manager->NeedsRodHint(User));
        Manager->ToggleRod(User);
        int32 Tried=0,Missed=0;
        const auto Try=[&](double X,double Y)
        {
            Stand({X,Y,0});
            ++Tried;
            const auto* Point=Manager->FindNearest(User);
            if (Point && Point->Action==ETownAction::Pickup) return;
            if (!Point || !Point->GetOwner()->IsA<ATownCoast>()) ++Missed;
        };
        for (const double Side : {-1.,1.})
        {
            for (double Y=-Land.Y+42;Y<Land.Y-42;Y+=55) Try(Side*(Land.X-42),Y);
            for (double X=-Land.X+42;X<Land.X-42;X+=55) Try(X,Side*(Land.Y-42));
        }
        Test->TestTrue(TEXT("The whole beach was walked"),Tried>500);
        Test->TestEqual(TEXT("No gap along the shore"),Missed,0);
        Stand({0,0,0});
        const auto* Inland=Manager->FindNearest(User);
        Test->TestTrue(TEXT("Not in the square"),!Inland || !Inland->GetOwner()->IsA<ATownCoast>());
        Stand({Land.X-42,30,0});
        auto* Spot=Manager->FindNearest(User);
        if (!Test->TestTrue(TEXT("At the sea"),Spot && Spot->GetOwner()->IsA<ATownCoast>())) return true;
        Spot->BiteDelay=.4f;
        Press(); Press();
        ++*Step;
        return false;
    }
    if (!Manager->HasBite(User)) return false;
    Press();
    const FName Fish=Catch();
    Test->TestTrue(TEXT("A sea fish"),TownItems::Find(Fish) && TownItems::Find(Fish)->bSea);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownSeaTest,"SubProject.Harvest.SeaPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownSeaTest::RunTest(const FString& Parameters)
{
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/TEXT("SubProject/Town/Orchard/L_Orchard.umap"));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownSeaRoute(this,MakeShared<int32>(0),FPlatformTime::Seconds()+40.));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
