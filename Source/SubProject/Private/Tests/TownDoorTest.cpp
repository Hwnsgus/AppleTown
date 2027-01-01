#include "Object/Building/TownDoorLeaf.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "AbilitySystemComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Editor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/AutomationTest.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Object/Building/TownDoor.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Tests/AutomationEditorCommon.h"
#include "Town/Housing/TownRoomSubsystem.h"

namespace TownDoorTest
{
struct FDay
{
    double Deadline=FPlatformTime::Seconds()+60;
    double Next=.4;
    int32 Phase=0;
    FVector Before=FVector::ZeroVector;
};
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTownUseDoors,FAutomationTestBase*,Test,TSharedPtr<TownDoorTest::FDay>,Day);

bool FTownUseDoors::Update()
{
    if (FPlatformTime::Seconds()>Day->Deadline)
    {
        Test->AddError(FString::Printf(TEXT("Doors timed out in phase %d"),Day->Phase));
        return true;
    }
    UWorld* World=GEditor->PlayWorld;
    if (!World || !World->HasBegunPlay() || World->GetTimeSeconds()<Day->Next) return false;
    auto* PC=World->GetFirstPlayerController();
    auto* Player=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    if (!Test->TestNotNull(TEXT("Player"),Player)) return true;
    auto* Rooms=World->GetSubsystem<UTownRoomSubsystem>();
    auto* Routines=World->GetSubsystem<UTownRoutineSubsystem>();
    auto* Actions=World->GetSubsystem<UTownInteractionSubsystem>();
    auto* Miso=World->GetSubsystem<UTownNeighborSubsystem>()->ResidentAt(TEXT("Miso"));
    const auto DoorOf=[&](FName Address)->ATownDoor*
    {
        for (TActorIterator<ATownDoor> It(World);It;++It)
            if (It->bExit==Address.IsNone() && !It->bPassage && (It->bExit || It->Address==Address)) return *It;
        return nullptr;
    };
    const auto Press=[&]{ return Player->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()); };
    const auto Stand=[&](const ATownDoor* Door)
    {
        FVector Place=Door->bExit ? Door->Point->GetComponentLocation()+FVector(79,0,0) : Door->Landing();
        if (!Door->bExit) Place.Z=92;
        Player->SetActorLocation(Place,false,nullptr,ETeleportType::TeleportPhysics);
        return Actions->FindNearest(Player)==Door->Point;
    };
    const auto Leaves=[&]
    {
        int32 Count=0;
        for (TActorIterator<ATownDoorLeaf> It(World);It;++It) ++Count;
        return Count;
    };
    const auto Wait=[&](float Seconds)
    {
        ++Day->Phase;
        Day->Next=World->GetTimeSeconds()+Seconds;
        return false;
    };
    auto* Shop=DoorOf(TEXT("Business"));
    auto* Home=DoorOf(TEXT("Miso"));
    if (Day->Phase<13 && !Test->TestTrue(TEXT("The doors of the village"),Shop && Home && Miso)) return true;
    switch (Day->Phase)
    {
    case 0:
    {
        int32 Fronts=0;
        for (TActorIterator<ATownDoor> It(World);It;++It)
        {
            ++Fronts;
            Test->TestEqual(It->GetName()+TEXT(" has a door that opens"),ATownDoorLeaf::Art(**It).Num(),2);
            const auto* Leaf=ATownDoorLeaf::Hold(**It,.5f);
            Test->TestTrue(TEXT("It takes the place of the building"),Leaf && !It->Model->IsVisible() && ATownDoorLeaf::Hold(**It,.1f)==Leaf);
        }
        Test->TestEqual(TEXT("One each, held twice or not"),Leaves(),Fronts);
        Test->TestTrue(TEXT("Its sound is there"),World->GetSubsystem<UTownFeedback>()->HasSound(TEXT("Door")));
        return Wait(.4f);
    }
    case 1:
        for (TActorIterator<ATownDoorLeaf> It(World);It;++It) Test->TestEqual(TEXT("Wide open"),It->Opening(),1.f);
        return Wait(.8f);
    case 2:
        Test->TestEqual(TEXT("All shut again"),Leaves(),0);
        for (TActorIterator<ATownDoor> It(World);It;++It) Test->TestTrue(TEXT("The building is back"),It->Model->IsVisible());
        // Nobody is at home, and there is no invitation.
        Routines->Start();
        Routines->Send(*Miso,ETownErrand::Stroll,true);
        Test->TestTrue(TEXT("At the locked door"),Stand(Home));
        Press();
        Test->TestFalse(TEXT("It stays shut"),Rooms->IsChangingRooms());
        Test->TestTrue(TEXT("But rattles"),ATownDoorLeaf::Find(*Home) && ATownDoorLeaf::Find(*Home)->Opening()==0.f);
        return Wait(.7f);
    case 3:
        Test->TestTrue(TEXT("Nothing left of the attempt"),Leaves()==0 && Home->Model->IsVisible());
        Test->TestTrue(TEXT("At the shop"),Stand(Shop));
        Day->Before=Player->GetActorLocation();
        Press();
        Test->TestTrue(TEXT("The shop opens"),Rooms->IsChangingRooms() && ATownDoorLeaf::Find(*Shop));
        // A second and a third F while the door swings.
        Press(); Press();
        Test->TestEqual(TEXT("Once"),Leaves(),1);
        return Wait(.3f);
    case 4:
    {
        const auto* Leaf=ATownDoorLeaf::Find(*Shop);
        Test->TestTrue(TEXT("Open before the picture is dark"),Leaf && Leaf->Opening()>.9f && Rooms->CurrentAddress().IsNone());
        Test->TestTrue(TEXT("The visitor walks up to it"),FVector::Dist2D(Player->GetActorLocation(),ATownDoorLeaf::Step(*Shop))+20.<
            FVector::Dist2D(Day->Before,ATownDoorLeaf::Step(*Shop)));
        return Wait(.1f);
    }
    case 5:
    {
        if (Rooms->IsChangingRooms()) return false;
        if (!Test->TestEqual(TEXT("Inside"),Rooms->CurrentAddress(),FName(TEXT("Business")))) return true;
        Day->Before=Player->GetActorLocation();
        return Wait(.9f);
    }
    case 6:
        Test->TestTrue(TEXT("Nobody is pushed on indoors"),FVector::Dist2D(Day->Before,Player->GetActorLocation())<3.);
        Test->TestTrue(TEXT("Shut behind the visitor"),Leaves()==0 && Shop->Model->IsVisible());
        Test->TestTrue(TEXT("At the way out"),Stand(DoorOf(NAME_None)));
        Press();
        return Wait(.05f);
    case 7:
    {
        if (Rooms->IsChangingRooms()) return false;
        const auto* Leaf=ATownDoorLeaf::Find(*Shop);
        Test->TestTrue(TEXT("Falls shut behind whoever comes out"),Rooms->CurrentAddress().IsNone() && Leaf && Leaf->Opening()>.5f);
        return Wait(1.f);
    }
    case 8:
        Test->TestEqual(TEXT("Shut"),Leaves(),0);
        // A neighbour comes home from two steps away.
        Miso->SetActorLocation(Home->Landing()*FVector(1,1,0)+FVector(-60,0,Miso->GetActorLocation().Z),false,nullptr,ETeleportType::TeleportPhysics);
        Test->TestTrue(TEXT("Miso sets out for home"),Routines->Send(*Miso,ETownErrand::Home) && !Miso->IsHidden());
        ++Day->Phase;
        return false;
    case 9:
        if (!ATownDoorLeaf::Find(*Home)) return false;
        Test->TestFalse(TEXT("The door opens before anybody is gone"),Miso->IsHidden());
        ++Day->Phase;
        return false;
    case 10:
        if (!Routines->IsHome(*Miso)) return false;
        Test->TestTrue(TEXT("In through an open door"),Miso->IsHidden() && ATownDoorLeaf::Find(*Home) && ATownDoorLeaf::Find(*Home)->Opening()>.9f);
        return Wait(1.f);
    case 11:
        Test->TestTrue(TEXT("Shut after Miso"),!ATownDoorLeaf::Find(*Home) && Home->Model->IsVisible());
        Test->TestTrue(TEXT("Out again"),Routines->SendTo(*Miso,ETownErrand::Stroll,Home->Landing()+Home->GetActorForwardVector()*300.) &&
            !Miso->IsHidden() && ATownDoorLeaf::Find(*Home));
        Test->TestTrue(TEXT("From the doorstep"),FVector::Dist2D(Miso->GetActorLocation(),ATownDoorLeaf::Step(*Home))<5.);
        return Wait(1.6f);
    case 12:
        Test->TestTrue(FString::Printf(TEXT("On the way, %s from %s"),*Miso->GetActorLocation().ToString(),*Home->Landing().ToString()),FVector::Dist2D(Miso->GetActorLocation(),ATownDoorLeaf::Step(*Home))>80.);
        // Skipped time shows nobody at the door.
        Routines->Send(*Miso,ETownErrand::Home,true);
        Test->TestTrue(TEXT("Nothing moves for an instant arrival"),Routines->IsHome(*Miso) && Miso->IsHidden());
        // A building that goes away while its door is open takes the door along.
        ATownDoorLeaf::Hold(*Shop,5.f);
        Shop->Destroy();
        Routines->Stop();
        return Wait(.1f);
    case 13:
        Test->TestEqual(TEXT("No door without its building"),Leaves(),0);
        return true;
    default: return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownDoorTest,"SubProject.Housing.LeafPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownDoorTest::RunTest(const FString& Parameters)
{
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/TEXT("SubProject/Town/Orchard/L_Orchard.umap"));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownUseDoors(this,MakeShared<TownDoorTest::FDay>()));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
