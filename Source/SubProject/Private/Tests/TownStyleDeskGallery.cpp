// Disposable offscreen look at the page for one's own look. Run in -game -TownNoSave, with "long" for a long list of stand-ins,
// "final" for the full game list, or "parts" for the parts that have been imported for a trial. "welcome" answers the first questions of a real start,
// in a folder of its own under Saved/DecorQA, and "quit" leaves before the name.
#include "TownStyleSample.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AbilitySystemComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Object/Building/TownDoor.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Customization/TownStyleDesk.h"
#include "Player/Customization/TownStyleSubsystem.h"
#include "Player/Input/TownController.h"
#include "Player/Phone/TownPhoneView.h"
#include "Player/UI/TownHUD.h"
#include "TimerManager.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

namespace TownStyleDeskGallery
{
struct FShot
{
    const TCHAR* Press;
    // For a pick, its place among the shapes or the colors that are shown.
    int32 Number;
    // Empty takes no picture.
    const TCHAR* Name;
};

// What lies in the trial folder. Empty when there is nothing.
TArray<FTownStyleOption> Trial()
{
    TArray<FTownStyleOption> List;
    const FString Root=TEXT("/Game/SubProject/Player/CustomizationTrial/");
    const auto Parts=[&](ETownStyleKind Kind,const TCHAR* Name,const TCHAR* Art,const TCHAR* Proof=TEXT(""))
    {
        for (int32 I=1;I<20;++I)
        {
            const FString Mesh=Root+FString::Printf(TEXT("%s_%02d"),Art,I);
            if (!FPackageName::DoesPackageExist(Mesh+Proof)) continue;
            const FString Extra=Kind==ETownStyleKind::Hair ? Root+FString::Printf(TEXT("Hairs_Hat/SM_Hair_%02d_Hat"),I) :
                Kind==ETownStyleKind::Outfit ? Root+TEXT("Limbs/SM_Player_Forearm") : FString();
            List.Add({Kind,*FString::Printf(TEXT("Trial%d.%d"),int32(Kind),I),FText::FromString(FString::Printf(TEXT("%s %d"),Name,I)),
                Kind==ETownStyleKind::Hat && I==4 ? ETownStyleFrom::Shop : ETownStyleFrom::Start,Mesh,Extra});
        }
    };
    Parts(ETownStyleKind::Face,TEXT("얼굴"),TEXT("Faces/SM_Face"));
    Parts(ETownStyleKind::Hair,TEXT("머리"),TEXT("Hairs/SM_Hair"));
    Parts(ETownStyleKind::Eyes,TEXT("눈"),TEXT("Eyes/SM_Eyes"));
    Parts(ETownStyleKind::Brows,TEXT("눈썹"),TEXT("Brows/SM_Brows"));
    Parts(ETownStyleKind::Nose,TEXT("코"),TEXT("Noses/SM_Nose"));
    Parts(ETownStyleKind::Mouth,TEXT("입"),TEXT("Mouths/SM_Mouth"));
    Parts(ETownStyleKind::Blush,TEXT("볼"),TEXT("Blushes/SM_Blush"));
    Parts(ETownStyleKind::Hat,TEXT("모자"),TEXT("Hats/SM_Hat"));
    Parts(ETownStyleKind::Outfit,TEXT("옷"),TEXT("Outfits/SM_Outfit"),TEXT("_Body"));
    if (List.IsEmpty()) return List;
    List.Add({ETownStyleKind::Hat,TEXT("Trial.NoHat"),INVTEXT("모자 없음"),ETownStyleFrom::Start});
    const auto Colors=[&](ETownStyleKind Kind,std::initializer_list<uint32> Codes)
    {
        int32 I=0;
        for (const uint32 Code : Codes)
            List.Add({Kind,*FString::Printf(TEXT("Trial%d.%d"),int32(Kind),++I),FText::FromString(FString::Printf(TEXT("색 %d"),I)),ETownStyleFrom::Start,{},{},
                FColor(uint8(Code>>16),uint8(Code>>8),uint8(Code))});
    };
    Colors(ETownStyleKind::Skin,{0xffc393,0xffdac2,0xffbfb2,0xe3a272,0xc97f4d,0xa65f37,0x80472a,0x5e3320});
    Colors(ETownStyleKind::HairColor,{0x693a35,0x2c2633,0x9c5633,0xe5b254,0xf2e4c9,0xc9463d,0xe67f3c,0xea8ea2,0x549e8a,0x4a6fa8});
    Colors(ETownStyleKind::EyeColor,{0x824427,0x312736,0xd98b2b,0x3b8a64,0x3a7db8,0x7b5eb5,0xc94d66,0x52b5b0});
    Colors(ETownStyleKind::BlushColor,{0xf37f72,0xff8fa3,0xe35249,0xf29e4c,0xc75d88});
    Colors(ETownStyleKind::HatColor,{0xe15442,0xf0c24b,0x3f8f7b,0x486b99,0xf2e3c2,0x8f6499});
    Colors(ETownStyleKind::TopColor,{0x257e87,0x2c5c78,0xd9584a,0xe8b143,0x5f965c,0xf0e1c4});
    Colors(ETownStyleKind::BottomColor,{0x2c5c78,0x257e87,0xd9584a,0xe8b143,0x5f965c,0xf0e1c4});
    return List;
}

// Evening, so that the picture also shows whether the colors stay true.
const FShot Long[]={
    {TEXT("Clothes"),2,nullptr},{TEXT("Phone"),0,TEXT("Phone")},{TEXT("PhoneApp"),int32(ETownPhoneApp::Style)+1,TEXT("Face")},
    {TEXT("StyleTab"),2,TEXT("Hair")},{TEXT("StylePick"),2,nullptr},{TEXT("StyleColor"),4,nullptr},{TEXT("StylePick"),4,TEXT("HairPicked")},{TEXT("StyleHat"),0,TEXT("HairHat")},
    {TEXT("StyleNext"),int32(ETownStyleKind::HairColor)+1,TEXT("HairColors")},{TEXT("StyleTab"),3,TEXT("Eyes")},{TEXT("StyleTab"),4,TEXT("Brows")},
    {TEXT("StyleTab"),5,TEXT("Nose")},{TEXT("StyleTab"),6,TEXT("Mouth")},{TEXT("StyleTab"),7,TEXT("Blush")},{TEXT("StyleRight"),0,nullptr},{TEXT("StyleRight"),0,TEXT("Turned")},{TEXT("StyleRandom"),0,TEXT("Random")},
    {TEXT("StyleSave"),0,TEXT("Saved")},{TEXT("Welcome"),0,TEXT("First")},{TEXT("StyleCancel"),0,nullptr},
    {TEXT("Home"),0,nullptr},{TEXT("Phone"),0,nullptr},{TEXT("PhoneApp"),int32(ETownPhoneApp::Style)+1,TEXT("Indoors")}};
const FShot Short[]={
    {TEXT("Phone"),0,nullptr},{TEXT("PhoneApp"),int32(ETownPhoneApp::Style)+1,TEXT("Plain")},{TEXT("StyleTab"),2,TEXT("PlainHair")},
    {TEXT("StyleCancel"),0,TEXT("PlainClosed")}};

// Every tile and color of this page can be clicked, and no two buttons share a spot.
void Inspect(const ATownController& PC,const ATownHUD& HUD,const TCHAR* Name)
{
    const auto* Desk=PC.StyleDesk();
    int32 Width,Height;
    PC.GetViewportSize(Width,Height);
    TSet<FName> Found;
    for (int32 Y=2;Y<Height;Y+=5) for (int32 X=2;X<Width;X+=5)
    {
        TArray<const FHUDHitBox*> Boxes;
        HUD.GetHitBoxesAtCoordinates(FVector2D(X,Y),Boxes);
        for (const auto* Box : Boxes) Found.Add(Box->GetName());
        if (Boxes.Num()>1) { UE_LOG(LogTemp,Error,TEXT("StyleDeskGallery %s: %s lies over %s"),Name,*Boxes[0]->GetName().ToString(),*Boxes[1]->GetName().ToString()); return; }
    }
    auto Kinds=Desk->Tab().Colors;
    Kinds.Add(Desk->Tab().Shape);
    int32 Seen=0;
    for (const auto Kind : Kinds) for (const int32 Line : Desk->Shown(Kind))
    {
        ++Seen;
        if (!Found.Contains(FName(TEXT("StylePick"),Line+1))) { UE_LOG(LogTemp,Error,TEXT("StyleDeskGallery %s: line %d is not on the screen"),Name,Line); }
    }
    for (const TCHAR* Each : {TEXT("StyleSave"),TEXT("StyleCancel"),TEXT("StylePlain"),TEXT("StyleRandom"),TEXT("StyleLeft"),TEXT("StyleRight")})
        if (!Found.Contains(Each)) { UE_LOG(LogTemp,Error,TEXT("StyleDeskGallery %s: no %s"),Name,Each); }
    UE_LOG(LogTemp,Display,TEXT("StyleDeskGallery %s: %d lines, %d buttons"),Name,Seen,Found.Num());
}

void Stage(UWorld* World,bool bLong,int32 Step)
{
    auto* PC=Cast<ATownController>(World->GetFirstPlayerController());
    auto* HUD=PC ? Cast<ATownHUD>(PC->GetHUD()) : nullptr;
    const auto Later=[World,bLong](float Delay,int32 Next)
    {
        FTimerHandle Handle;
        World->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(World,[World,bLong,Next]{ Stage(World,bLong,Next); }),Delay,false);
    };
#if WITH_EDITOR
    if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { Later(.4f,Step); return; }
#endif
    if (!HUD || !PC->GetPawn() || HUD->IsLoadingVillage() || World->GetSubsystem<UTownRoomSubsystem>()->IsChangingRooms()) { Later(.3f,Step); return; }
    const TConstArrayView<FShot> Shots=bLong ? TConstArrayView<FShot>(Long) : TConstArrayView<FShot>(Short);
    const int32 Index=Step/2;
    if (!Step)
    {
        PC->TestPointer=FVector2D(-1,-1);
        World->GetSubsystem<UTownClockSubsystem>()->Restore(9000.,FDateTime(2026,10,5));
    }
    if (!Shots.IsValidIndex(Index))
    {
        UE_LOG(LogTemp,Display,TEXT("StyleDeskGallery finished"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    const auto& Shot=Shots[Index];
    if (Step%2==0)
    {
        FName Button(Shot.Press,Shot.Number);
        if (PC->IsStyling() && (Button.GetComparisonIndex()==FName(TEXT("StylePick")).GetComparisonIndex() || Button.GetComparisonIndex()==FName(TEXT("StyleColor")).GetComparisonIndex()))
        {
            const auto& Tab=PC->StyleDesk()->Tab();
            const bool bColor=Button.GetComparisonIndex()==FName(TEXT("StyleColor")).GetComparisonIndex();
            const auto Lines=PC->StyleDesk()->Shown(bColor ? Tab.Colors[0] : Tab.Shape);
            Button=FName(TEXT("StylePick"),Lines[FMath::Min(Shot.Number,Lines.Num())-1]+1);
        }
        if (Button.GetComparisonIndex()==FName(TEXT("Clothes")).GetComparisonIndex())
        {
            // This number of every kind of clothes, as if it had come with the island.
            auto* User=PC->GetPawn<ATownPlayerCharacter>();
            FTownStyle Style;
            int32 Number[int32(ETownStyleKind::Count)]={};
            for (const auto& Option : TownStyles::Options())
                if (TownStyles::IsClothes(Option.Kind) && ++Number[int32(Option.Kind)]<=Shot.Number) Style.At(Option.Kind)=Option.Id;
            // Show the on/off button even when the second hat means no hat.
            if (TownStyles::TestOptions().IsEmpty()) Style.Hat=NAME_None;
            World->GetSubsystem<UTownStyleSubsystem>()->Restore(*User,Style);
        }
        else if (Button==TEXT("Welcome")) PC->StyleDesk()->Open(PC,true);
        else if (Button==TEXT("Home"))
        {
            auto* User=PC->GetPawn<ATownPlayerCharacter>();
            for (TActorIterator<ATownDoor> It(World);It;++It)
                if (It->Address==TEXT("Player") && !It->bExit) User->SetActorLocation(It->Landing(),false,nullptr,ETeleportType::TeleportPhysics);
            User->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass());
            Later(2.5f,Step+1);
            return;
        }
        else if (!HUD->GetHitBoxWithName(Button) && !Button.ToString().StartsWith(TEXT("StyleNext"))) { UE_LOG(LogTemp,Error,TEXT("StyleDeskGallery has no button %s"),*Button.ToString()); }
        else PC->ClickBag(Button);
        Later(Shot.Name ? 2.f : .3f,Step+1);
        return;
    }
    if (PC->IsStyling()) Inspect(*PC,*HUD,Shot.Name ? Shot.Name : Shot.Press);
    if (Shot.Name)
    {
        const auto Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("StyleDeskGallery"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/(FString(Shot.Name)+TEXT(".png")),true,false);
    }
    Later(.4f,Step+1);
}

void Arrive(UWorld* World,bool bQuit,bool bToday,bool bNamed,int32 Waited)
{
    auto* PC=Cast<ATownController>(World->GetFirstPlayerController());
    const auto* HUD=PC ? Cast<ATownHUD>(PC->GetHUD()) : nullptr;
    const bool bReady=HUD && PC->GetPawn() && !HUD->IsLoadingVillage();
    if (bReady && PC->IsNaming() && !bQuit)
    {
        PC->ClickBag(FName(TEXT("NameIdea"),1));
        PC->ClickBag(TEXT("NameDone"));
        bNamed=true;
    }
    if (bReady && ++Waited==8)
    {
        if (bToday && (!bNamed || !PC->IsStyling() || !PC->StyleDesk()->IsFirst()))
        {
            UE_LOG(LogTemp,Error,TEXT("StyleDeskGallery expected the first style page after naming"));
        }
        UE_LOG(LogTemp,Display,TEXT("StyleDeskGallery welcome: %s, %s"),bNamed ? TEXT("asked for the name") : PC->IsNaming() ? TEXT("left before the name") : TEXT("the name is known"),
            bToday && PC->StyleDesk()->HasChoice(*PC->GetPawn<ATownPlayerCharacter>())==PC->IsStyling() ? TEXT("the page follows the list") :
            !PC->IsStyling() ? TEXT("the page stays closed") : PC->StyleDesk()->IsFirst() ? TEXT("the page has opened") : TEXT("the page is open as from the phone"));
        PC->ClickBag(TEXT("StyleCancel"));
        FString Clothes;
        const auto Style=UTownStyleSubsystem::Chosen(PC->GetPawn<ATownPlayerCharacter>());
        for (int32 I=0;I<int32(ETownStyleKind::Count);++I) Clothes+=TEXT(" ")+Style.At(ETownStyleKind(I)).ToString();
        UE_LOG(LogTemp,Display,TEXT("StyleDeskGallery wears:%s"),*Clothes);
    }
    if (Waited==10)
    {
        if (PC->IsStyling()) { UE_LOG(LogTemp,Error,TEXT("StyleDeskGallery welcome: it has opened again")); }
        UE_LOG(LogTemp,Display,TEXT("StyleDeskGallery finished"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    FTimerHandle Handle;
    World->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(World,[=]{ Arrive(World,bQuit,bToday,bNamed,Waited); }),.5f,false);
}

bool IsDisposable() { return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()).Contains(TEXT("/Saved/DecorQA/")); }

// The clothes of a new island are drawn before any command runs, so the long list has to be there from the beginning.
const bool bCrowded=[]
{
    if (!FParse::Param(FCommandLine::Get(),TEXT("TownStyleCrowd")) || !IsDisposable()) return false;
    TownStyles::TestOptions()=TownStyleTest::Crowd();
    return true;
}();

FAutoConsoleCommandWithWorldAndArgs Gallery(TEXT("Town.StyleDeskGallery"),TEXT("Capture the page for one's own look in -game -TownNoSave."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* World)
    {
        if (GIsEditor || !World || World->WorldType!=EWorldType::Game || !World->GetMapName().EndsWith(TEXT("L_Orchard"))) return;
        if ((Args.Contains(TEXT("welcome")) || Args.Contains(TEXT("quit"))) && IsDisposable())
        {
            if (!Args.Contains(TEXT("today")) && !bCrowded) { UE_LOG(LogTemp,Error,TEXT("StyleDeskGallery: start with -TownStyleCrowd")); }
            Arrive(World,Args.Contains(TEXT("quit")),Args.Contains(TEXT("today")),false,0);
            return;
        }
        if (!FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) return;
        const bool bParts=Args.Contains(TEXT("parts")),bLong=bParts || Args.Contains(TEXT("long"));
        if (bParts) TownStyles::TestOptions()=Trial();
        else if (bLong) TownStyles::TestOptions()=TownStyleTest::Crowd();
        if (bLong && TownStyles::TestOptions().IsEmpty()) { UE_LOG(LogTemp,Error,TEXT("StyleDeskGallery: no parts in the trial folder")); }
        Stage(World,bLong || Args.Contains(TEXT("final")),0);
    }));
}
#endif
