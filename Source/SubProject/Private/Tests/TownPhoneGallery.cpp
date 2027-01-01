// Disposable offscreen look at the phone, the book and the storage. Run in -game -TownNoSave.
#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AbilitySystemComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/GAS/TownRunAbility.h"
#include "GameFramework/SpringArmComponent.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Inventory/TownStorageComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Object/Building/TownDoor.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Decoration/TownDecorator.h"
#include "Player/Input/TownController.h"
#include "Player/Phone/TownPhoneView.h"
#include "Player/UI/TownHUD.h"
#include "TimerManager.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "Town/Museum/TownMuseumSubsystem.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

namespace TownPhoneGallery
{
void Stage(UWorld* World,int32 Step)
{
    using namespace TownItems;
    auto* PC=Cast<ATownController>(World->GetFirstPlayerController());
    auto* User=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    auto* HUD=PC ? Cast<ATownHUD>(PC->GetHUD()) : nullptr;
    if (!User || !HUD)
    {
        UE_LOG(LogTemp,Error,TEXT("PhoneGallery has no player"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    const auto Later=[World](float Delay,int32 Next)
    {
        FTimerHandle Handle;
        World->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(World,[World,Next]{ Stage(World,Next); }),Delay,false);
    };
#if WITH_EDITOR
    if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { Later(.4f,Step); return; }
#endif
    auto* Rooms=World->GetSubsystem<UTownRoomSubsystem>();
    if (HUD->IsLoadingVillage() || Rooms->IsChangingRooms()) { Later(.3f,Step); return; }
    int32 Width,Height;
    PC->GetViewportSize(Width,Height);
    const float Scale=FMath::Min(Width/1280.f,Height/720.f);
    const auto Snap=[&](const TCHAR* Name)
    {
        const auto Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("PhoneGallery"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/(FString(Name)+TEXT(".png")),true,false);
        Later(.4f,Step+1);
    };
    // Goes through the drawn hit box, so a covered or missing button is reported.
    const auto Click=[&](FName Button)
    {
        const auto* Box=HUD->GetHitBoxWithName(Button);
        if (!Box) { UE_LOG(LogTemp,Error,TEXT("PhoneGallery step %d has no button %s"),Step,*Button.ToString()); }
        else PC->ClickBag(Button);
        Later(.3f,Step+1);
    };
    const auto App=[](ETownPhoneApp Id){ return FName(TEXT("PhoneApp"),int32(Id)+1); };
    const auto Key=[&](FKey K,EInputEvent Event)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,Event,FPlatformTime::Cycles64()));
    };
    const auto Kind=[](const TCHAR* Prefix,FName Item){ return FName(Prefix,int32(Find(Item)-TownItems::Catalog().GetData())+1); };
    switch (Step)
    {
    case 0: PC->TestPointer=FVector2D(-1,-1); Later(.8f,40); break;
    case 40:
        User->Boom->TargetArmLength=405;
        User->Boom->TargetOffset.Z=0;
        User->SetActorRotation(FRotator(0,164,0));
        PC->TogglePhone(); Later(.3f,41); break;
    case 41: Click(FName(TEXT("PhoneTool"),2)); break;
    case 42: Snap(TEXT("Spade")); break;
    case 43: PC->TogglePhone(); Later(.3f,44); break;
    case 44: Click(FName(TEXT("PhoneTool"),3)); break;
    case 45: Snap(TEXT("Loupe")); break;
    case 46: PC->TogglePhone(); Later(.3f,47); break;
    case 47: Click(FName(TEXT("PhoneTool"),4)); break;
    case 48: Snap(TEXT("Net")); break;
    case 49: PC->TogglePhone(); Later(.3f,50); break;
    case 50: Click(FName(TEXT("PhoneTool"),4)); break;
    case 51:
        Key(EKeys::LeftShift,IE_Pressed);
        Key(EKeys::D,IE_Pressed);
        Later(.32f,52); break;
    case 52:
        if (!User->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Running) || User->GetVelocity().Size2D()<=340.f)
            UE_LOG(LogTemp,Error,TEXT("PhoneGallery could not run"));
        Snap(TEXT("Run")); break;
    case 53:
        Key(EKeys::D,IE_Released);
        Key(EKeys::LeftShift,IE_Released);
        User->Boom->TargetArmLength=1180;
        User->Boom->TargetOffset.Z=46;
        PC->TestPointer=FVector2D(Width*.5,Height*.5);
        Key(EKeys::RightMouseButton,IE_Pressed);
        PC->TestPointer=FVector2D(Width*.7,Height*.45);
        Later(.4f,54); break;
    case 54:
        if (User->Boom->TargetOffset.Size2D()<100. || User->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Running))
            UE_LOG(LogTemp,Error,TEXT("PhoneGallery could not pan or stop"));
        Snap(TEXT("Pan")); break;
    case 55:
        Key(EKeys::RightMouseButton,IE_Released);
        PC->TestPointer=FVector2D(-1,-1);
        Later(1.3f,56); break;
    case 56:
        if (User->Boom->TargetOffset.Size2D()>.2)
            UE_LOG(LogTemp,Error,TEXT("PhoneGallery camera did not return"));
        Later(.4f,1); break;
    case 1: Snap(TEXT("Village")); break;
    case 2: Click(TEXT("Phone")); break;
    case 3: PC->TestPointer=FVector2D((640+108)*Scale*Width/(1280*Scale),Height*.5f-20*Scale); Later(.3f,4); break;
    case 4: Snap(TEXT("Phone")); break;
    case 5: PC->TestPointer=FVector2D(-1,-1); Click(App(ETownPhoneApp::Gifts)); break;
    case 6: Snap(TEXT("PhoneGifts")); break;
    case 7:
        for (const FName Item : {Apple,Peach,Cherry,Persimmon,Koi,Minnow,FossilEgg,FossilAmber,FossilTooth,Branch,Flower}) User->Inventory->TryAdd(Item,2);
        World->GetSubsystem<UTownMuseumSubsystem>()->Restore({Apple,Peach,FossilEgg});
        Click(App(ETownPhoneApp::Book)); break;
    case 8: Snap(TEXT("BookFurniture")); break;
    case 9: Click(FName(TEXT("CatalogChapter"),2)); break;
    case 10: Snap(TEXT("BookFruit")); break;
    case 11: Click(FName(TEXT("CatalogChapter"),4)); break;
    case 12: Snap(TEXT("BookFossil")); break;
    case 13: Click(TEXT("CatalogClose")); break;
    case 14: Click(App(ETownPhoneApp::Storage)); break;
    case 15: Snap(TEXT("StorageAway")); break;
    case 16:
        PC->TogglePhone();
        for (TActorIterator<ATownDoor> It(World);It;++It)
            if (It->Address==TEXT("Player") && !It->bExit) User->SetActorLocation(It->Landing(),false,nullptr,ETeleportType::TeleportPhysics);
        User->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass());
        Later(2.f,17); break;
    case 17:
        for (const FName Item : Furniture()) if (Furniture().Find(Item)%3==0) User->Storage->TryAdd(Item,2);
        PC->TogglePhone(); Later(.3f,18); break;
    case 18: Click(App(ETownPhoneApp::Storage)); break;
    case 19: Click(FName(TEXT("PhoneSlot"),User->Inventory->FindSlot(Sofa)+1)); break;
    case 20: Click(TEXT("PhoneMoveAll")); break;
    case 21: Click(Kind(TEXT("PhoneKind"),Sofa)); break;
    case 22: Snap(TEXT("Storage")); break;
    case 23: Click(TEXT("PhoneBack")); break;
    case 24: Click(App(ETownPhoneApp::Decorate)); break;
    case 25: PC->TestPointer=FVector2D(-1,-1); Click(Kind(TEXT("BuildItem"),TownItems::Furniture()[0])); break;
    case 26: Later(.6f,27); break;
    case 27: Snap(TEXT("RoomBoth")); break;
    case 28: Click(FName(TEXT("TraySource"),3)); break;
    case 29: Snap(TEXT("RoomStorage")); break;
    case 30: PC->Decorator()->Finish(); PC->ToggleBag(); Later(.4f,31); break;
    case 31: Snap(TEXT("Bag")); break;
    default:
        UE_LOG(LogTemp,Display,TEXT("PhoneGallery finished"));
        FPlatformMisc::RequestExit(false);
    }
}

FAutoConsoleCommandWithWorld Gallery(TEXT("Town.PhoneGallery"),TEXT("Capture the phone in -game -TownNoSave."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (GIsEditor || !World || World->WorldType!=EWorldType::Game || !World->GetMapName().EndsWith(TEXT("L_Orchard")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) return;
        Stage(World,0);
    }));
}
#endif
