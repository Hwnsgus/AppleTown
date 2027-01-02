// Disposable offscreen look at the clothes shop and the wardrobe on the phone. Run in -game -TownNoSave.
#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AbilitySystemComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "NPC/Service/TownServiceNPC.h"
#include "Object/Building/TownDoor.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Customization/TownStyleCatalog.h"
#include "Player/Customization/TownWardrobeComponent.h"
#include "Player/Customization/TownWardrobeDesk.h"
#include "Player/Input/TownController.h"
#include "Player/Phone/TownPhoneView.h"
#include "Player/Shopping/TownBoutiqueDesk.h"
#include "Player/UI/TownHUD.h"
#include "TimerManager.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

namespace TownBoutiqueGallery
{
struct FPress
{
    const TCHAR* Button;
    // For a pick, its place among what is shown.
    int32 Number;
    // Empty takes no picture.
    const TCHAR* Name;
};

const FPress Steps[]={
    {TEXT("Enter"),0,nullptr},{TEXT("Talk"),0,TEXT("Menu")},{TEXT("SvcJob"),int32(ETownService::BuyClothes)+1,TEXT("Display")},
    {TEXT("TailorPick"),1,nullptr},{TEXT("TailorPick"),4,TEXT("Buy")},{TEXT("TailorTrade"),0,TEXT("Bought")},{TEXT("Poor"),0,nullptr},{TEXT("TailorPick"),2,nullptr},
    {TEXT("TailorTrade"),0,TEXT("Poor")},{TEXT("TailorBack"),0,nullptr},{TEXT("Closet"),0,nullptr},{TEXT("SvcJob"),int32(ETownService::SellClothes)+1,TEXT("SellWorn")},
    {TEXT("TailorPick"),3,TEXT("Sell")},{TEXT("TailorNext"),0,TEXT("SellNext")},{TEXT("TailorLeave"),0,nullptr},
    {TEXT("Phone"),0,TEXT("Phone")},{TEXT("PhoneApp"),int32(ETownPhoneApp::Wardrobe)+1,TEXT("Outfits")},{TEXT("WearPick"),6,TEXT("OutfitPicked")},
    {TEXT("WearTab"),2,TEXT("Hats")},{TEXT("WearPick"),2,nullptr},{TEXT("WearNext"),0,TEXT("HatsNext")},{TEXT("WearSave"),0,TEXT("Worn")}};

// Every button is there, on the screen, and no two share a spot.
void Inspect(const ATownController& PC,const ATownHUD& HUD,const TCHAR* Name)
{
    int32 Width,Height;
    PC.GetViewportSize(Width,Height);
    TSet<FName> Found;
    for (int32 Y=2;Y<Height;Y+=5) for (int32 X=2;X<Width;X+=5)
    {
        TArray<const FHUDHitBox*> Boxes;
        HUD.GetHitBoxesAtCoordinates(FVector2D(X,Y),Boxes);
        for (const auto* Box : Boxes) Found.Add(Box->GetName());
        if (Boxes.Num()>1) { UE_LOG(LogTemp,Error,TEXT("BoutiqueGallery %s: %s lies over %s"),Name,*Boxes[0]->GetName().ToString(),*Boxes[1]->GetName().ToString()); return; }
    }
    const bool bShop=PC.BoutiqueDesk()->IsOpen();
    TArray<FName> Wanted;
    for (const int32 Number : bShop ? PC.BoutiqueDesk()->Shown() : PC.WardrobeDesk()->Shown()) Wanted.Add(FName(bShop ? TEXT("TailorPick") : TEXT("WearPick"),Number+1));
    if (bShop) Wanted.Append({TEXT("TailorBack"),TEXT("TailorLeave")});
    else Wanted.Append({FName(TEXT("WearTab"),1),FName(TEXT("WearTab"),2),TEXT("WearSave"),TEXT("WearCancel")});
    Wanted.Append({TEXT("StyleLeft"),TEXT("StyleRight")});
    for (const FName Each : Wanted) if (!Found.Contains(Each)) { UE_LOG(LogTemp,Error,TEXT("BoutiqueGallery %s: no %s"),Name,*Each.ToString()); }
    UE_LOG(LogTemp,Display,TEXT("BoutiqueGallery %s: %d buttons"),Name,Found.Num());
}

void Stage(UWorld* World,int32 Step)
{
    auto* PC=Cast<ATownController>(World->GetFirstPlayerController());
    auto* HUD=PC ? Cast<ATownHUD>(PC->GetHUD()) : nullptr;
    auto* User=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    const auto Later=[World](float Delay,int32 Next)
    {
        FTimerHandle Handle;
        World->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(World,[World,Next]{ Stage(World,Next); }),Delay,false);
    };
#if WITH_EDITOR
    if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { Later(.4f,Step); return; }
#endif
    if (!HUD || !User || HUD->IsLoadingVillage() || World->GetSubsystem<UTownRoomSubsystem>()->IsChangingRooms()) { Later(.3f,Step); return; }
    if (!Step)
    {
        PC->TestPointer=FVector2D(-1,-1);
        World->GetSubsystem<UTownClockSubsystem>()->Restore(9000.,FDateTime(2026,10,5));
        User->Wallet->Restore(2350);
    }
    const int32 Index=Step/2;
    if (Index>=UE_ARRAY_COUNT(Steps))
    {
        UE_LOG(LogTemp,Display,TEXT("BoutiqueGallery finished"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    const auto& Shot=Steps[Index];
    const FString Word=Shot.Button;
    const auto Press=[User]{ User->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()); };
    if (Step%2==0)
    {
        float Wait=Shot.Name ? 2.f : .4f;
        if (Word==TEXT("Enter"))
        {
            for (TActorIterator<ATownDoor> It(World);It;++It)
                if (It->Address==TEXT("Boutique") && !It->bExit) User->SetActorLocation(It->Landing(),false,nullptr,ETeleportType::TeleportPhysics);
            Press();
            Wait=2.5f;
        }
        else if (Word==TEXT("Talk"))
        {
            for (TActorIterator<ATownServiceNPC> It(World);It;++It)
                if (It->Services.Contains(ETownService::BuyClothes))
                {
                    FVector Place=It->GetActorLocation()+It->GetActorForwardVector()*165.;
                    Place.Z=User->GetActorLocation().Z;
                    User->SetActorLocation(Place,false,nullptr,ETeleportType::TeleportPhysics);
                }
            Press();
        }
        else if (Word==TEXT("Poor")) User->Wallet->Restore(40);
        else if (Word==TEXT("Closet"))
        {
            // Somebody who has been here often.
            int32 Turn=0;
            for (const auto& Shape : TownStyles::Options())
            {
                if (Shape.Art.IsEmpty() || (Shape.Kind!=ETownStyleKind::Hat && Shape.Kind!=ETownStyleKind::Outfit)) continue;
                const bool bHat=Shape.Kind==ETownStyleKind::Hat;
                TArray<FName> Colors,Seconds;
                for (const auto& Option : TownStyles::Options())
                {
                    if (Option.Kind==(bHat ? ETownStyleKind::HatColor : ETownStyleKind::TopColor)) Colors.Add(Option.Id);
                    if (Option.Kind==ETownStyleKind::BottomColor) Seconds.Add(Option.Id);
                }
                for (int32 I=0;I<(bHat ? 5 : 4);++I,++Turn)
                    User->Wardrobe->Add({Shape.Id,Colors[(bHat ? I : Turn*2+I)%Colors.Num()],bHat ? FName() : Seconds[(Turn+I*3+1)%Seconds.Num()]},Shape.Price);
            }
        }
        else
        {
            FName Button(Shot.Button,Shot.Number);
            if (Word==TEXT("TailorPick") || Word==TEXT("WearPick"))
            {
                const auto Shown=Word==TEXT("WearPick") ? PC->WardrobeDesk()->Shown() : PC->BoutiqueDesk()->Shown();
                if (Shown.IsValidIndex(Shot.Number-1)) Button=FName(Shot.Button,Shown[Shot.Number-1]+1);
            }
            if (!HUD->GetHitBoxWithName(Button)) { UE_LOG(LogTemp,Error,TEXT("BoutiqueGallery has no button %s"),*Button.ToString()); }
            else PC->ClickBag(Button);
        }
        Later(Wait,Step+1);
        return;
    }
    if (PC->IsStyling()) Inspect(*PC,*HUD,Shot.Name ? Shot.Name : Shot.Button);
    if (Shot.Name)
    {
        const auto Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("BoutiqueGallery"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/(FString(Shot.Name)+TEXT(".png")),true,false);
    }
    Later(.4f,Step+1);
}

FAutoConsoleCommandWithWorldAndArgs Gallery(TEXT("Town.BoutiqueGallery"),TEXT("Capture the clothes shop and the wardrobe in -game -TownNoSave."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* World)
    {
        if (GIsEditor || !World || World->WorldType!=EWorldType::Game || !World->GetMapName().EndsWith(TEXT("L_Orchard")) || !FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) return;
        Stage(World,0);
    }));
}
#endif
