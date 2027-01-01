// Disposable offscreen look at a visit, from a guest's own window. Three processes, started by Tools/Dev/visit_gallery.ps1:
// the host and a friend without a picture, and the guest who takes the pictures. They wait for each other through empty files in -VisitStage.
#include "TownVisitParty.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Containers/Ticker.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Object/Collectible/TownAppleTree.h"
#include "Player/UI/TownHUD.h"
#include "ShaderCompiler.h"
#include "UnrealClient.h"

namespace TownVisitGallery
{
using namespace TownVisitTest;

struct FAct
{
    FString Name;
    TFunction<bool(double)> Do;
};

FWindow Me;
FString Folder;
TArray<FAct> Acts;
int32 Now=0;
double Since=0;

void Mark(const FString& Name) { FFileHelper::SaveStringToFile(TEXT("1"),*(Folder/Name)); }
bool Has(const FString& Name) { return IFileManager::Get().FileExists(*(Folder/Name)); }
void Act(const FString& Name,TFunction<bool(double)> Do) { Acts.Add({Name,MoveTemp(Do)}); }
void Await(const FString& Name) { Act(TEXT("wait for ")+Name,[Name](double){ return Has(Name); }); }
void Tell(const FString& Name) { Act(TEXT("tell ")+Name,[Name](double){ Mark(Name); return true; }); }
void Wait(double Seconds) { Act(TEXT("wait"),[Seconds](double Passed){ return Passed>Seconds; }); }
void Snap(const FString& Name)
{
    Act(TEXT("snap ")+Name,[Name](double)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("VisitGallery")/Name+TEXT(".png")),true,false);
        return true;
    });
    Wait(.25);
}
void Use() { Act(TEXT("use"),[](double){ Tap(Me,EKeys::F); return true; }); Wait(.15); }
void ThroughTo(const FString& Address)
{
    Act(TEXT("through to ")+Address,[Address](double)
    {
        const auto* Rooms=Me.Get<UTownRoomSubsystem>();
        return !Rooms->IsChangingRooms() && Rooms->CurrentAddress()==FName(*Address);
    });
}

bool Tick(float)
{
    if (!Me.World() || Me.World()->bIsTearingDown || !Me.PC()) return true;
    if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { Since=FPlatformTime::Seconds(); return true; }
    const double Time=FPlatformTime::Seconds();
    if (!Acts.IsValidIndex(Now))
    {
        UE_LOG(LogTemp,Display,TEXT("VisitGallery finished"));
        FPlatformMisc::RequestExit(false);
        return false;
    }
    if (Time-Since>90.)
    {
        UE_LOG(LogTemp,Error,TEXT("VisitGallery stuck at: %s"),*Acts[Now].Name);
        Mark(TEXT("failed"));
        FPlatformMisc::RequestExit(false);
        return false;
    }
    if (!Acts[Now].Do(Time-Since)) return !Has(TEXT("failed")) || (FPlatformMisc::RequestExit(false),false);
    UE_LOG(LogTemp,Display,TEXT("VisitGallery did: %s"),*Acts[Now].Name);
    ++Now;
    Since=Time;
    return true;
}

// The host puts everybody in place. Guest 0 is the friend, guest 1 takes the pictures.
ATownPlayerCharacter* Guest(int32 Index)
{
    TArray<ATownPlayerCharacter*> Found;
    for (TActorIterator<ATownPlayerCharacter> It(Me.World());It;++It) if (*It!=Me.Player() && It->GetPlayerState()) Found.Add(*It);
    Found.Sort([](const ATownPlayerCharacter& A,const ATownPlayerCharacter& B){ return A.GetPlayerState()->GetPlayerId()<B.GetPlayerState()->GetPlayerId(); });
    return Found.IsValidIndex(Index) ? Found[Index] : nullptr;
}

void Put(ACharacter* Who,FVector Place,float Yaw)
{
    Place.Z=Who->GetActorLocation().Z;
    Who->SetActorLocationAndRotation(Place,FRotator(0,Yaw,0),false,nullptr,ETeleportType::TeleportPhysics);
    if (auto* PC=Cast<APlayerController>(Who->GetController()); PC && !PC->IsLocalController()) PC->ClientSetLocation(Place,FRotator(0,Yaw,0));
}

void PutAt(ATownPlayerCharacter* Who,ETownAction Action,TFunctionRef<bool(const AActor&)> Suits,int32 Side=0)
{
    const auto* Point=StandAt(Me,*Who,Action,Suits,Side);
    if (!Point)
    {
        UE_LOG(LogTemp,Error,TEXT("VisitGallery found no place for action %d"),int32(Action));
        Mark(TEXT("failed"));
        return;
    }
    const FVector Place=Who->GetActorLocation();
    Put(Who,Place,(Point->GetComponentLocation()-Place).Rotation().Yaw);
}

void PutAtDoor(ATownPlayerCharacter* Who,FName Address,int32 Side=0)
{
    PutAt(Who,ETownAction::Door,[Address](const AActor& Owner)
        { const auto* Door=Cast<ATownDoor>(&Owner); return Door && !Door->bExit && !Door->bPassage && Door->Address==Address; },Side);
}

ATownNPCCharacter* Resident(const TCHAR* Id) { return Me.Get<UTownNeighborSubsystem>()->ResidentAt(Id); }

void Outside(const TCHAR* Id,FVector Place,float Yaw)
{
    auto* Who=Resident(Id);
    Me.Get<UTownRoutineSubsystem>()->Send(*Who,ETownErrand::Stroll,true);
    Who->Routine->Arrive(ETownStance::Idle,1e9,NAME_None);
    Put(Who,Place,Yaw);
}

void Host()
{
    Act(TEXT("open"),[](double Passed)
    {
        if (Passed<2. || Cast<ATownHUD>(Me.PC()->GetHUD())->IsLoadingVillage()) return false;
        int32 Port=17791;
        FParse::Value(FCommandLine::Get(),TEXT("VisitPort="),Port);
        Me.Get<UTownClockSubsystem>()->Restore(1300.,FDateTime(2026,10,5));
        return Me.Session()->Open(Port);
    });
    Tell(TEXT("open"));
    Await(TEXT("friend"));
    Await(TEXT("camera"));
    Act(TEXT("outdoors"),[](double)
    {
        const FVector Middle(-430,-60,0);
        Outside(TEXT("Miso"),Middle+FVector(150,-330,0),100);
        Outside(TEXT("Nari"),Middle+FVector(-60,330,0),-70);
        Outside(TEXT("Toto"),Middle+FVector(250,210,0),-150);
        Put(Me.Player(),Middle+FVector(150,-180,0),-90);
        Put(Guest(0),Middle+FVector(60,170,0),60);
        Put(Guest(1),Middle,0);
        return true;
    });
    Wait(1.);
    Tell(TEXT("outdoors"));
    // The host talks with Miso while the friend walks around.
    Act(TEXT("talk"),[](double)
    {
        auto* Miso=Resident(TEXT("Miso"));
        PutAt(Me.Player(),ETownAction::Talk,[Miso](const AActor& Owner){ return &Owner==Miso; });
        return true;
    });
    Wait(.3);
    Use();
    Wait(.6);
    Tell(TEXT("talking"));
    Await(TEXT("talking done"));
    Act(TEXT("to a tree"),[](double)
    {
        Me.Get<UTownInteractionSubsystem>()->CancelFor(Me.Player());
        ATownAppleTree* Tree=nullptr;
        PutAt(Guest(1),ETownAction::Tree,[&Tree](const AActor& Owner)
        {
            auto* Found=Cast<ATownAppleTree>(const_cast<AActor*>(&Owner));
            if (Found && Found->IsRipe()) Tree=Found;
            return Found && Found->IsRipe();
        },1);
        const FVector Side=Guest(1)->GetActorLocation();
        Put(Me.Player(),Side+FVector(-60,-170,0),30);
        Put(Guest(0),Side+FVector(-120,170,0),-20);
        return true;
    });
    Wait(.8);
    Tell(TEXT("tree"));
    Await(TEXT("tree done"));
    Act(TEXT("to the water"),[](double)
    {
        PutAt(Guest(1),ETownAction::Fish,[](const AActor&){ return true; },2);
        const FVector Side=Guest(1)->GetActorLocation();
        Put(Me.Player(),Side-Guest(1)->GetActorForwardVector()*150.+Guest(1)->GetActorRightVector()*120.,0);
        return true;
    });
    Wait(.8);
    Tell(TEXT("water"));
    Await(TEXT("water done"));
    Act(TEXT("to Miso"),[](double)
    {
        Me.Get<UTownRoutineSubsystem>()->Send(*Resident(TEXT("Miso")),ETownErrand::Home,true);
        PutAtDoor(Guest(0),TEXT("Miso"));
        const auto Place=Guest(0)->GetActorLocation();
        Put(Guest(1),Place+FVector(-180,-210,0),45);
        Put(Me.Player(),Place+FVector(-160,160,0),-30);
        return true;
    });
    Wait(.8);
    Tell(TEXT("door"));
    Await(TEXT("door seen"));
    Act(TEXT("camera to the door"),[](double){ PutAtDoor(Guest(1),TEXT("Miso")); return true; });
    Wait(.8);
    Tell(TEXT("camera at the door"));
    Await(TEXT("room seen"));
    Act(TEXT("camera to the exit"),[](double)
    {
        const auto* Level=Me.Get<UTownRoomSubsystem>()->GridOf(TEXT("Miso"))->GetLevel();
        PutAt(Guest(1),ETownAction::Door,[Level](const AActor& Owner){ return Owner.GetLevel()==Level; });
        return true;
    });
    Wait(.8);
    Tell(TEXT("camera at the exit"));
    Await(TEXT("room done"));
    Act(TEXT("own home"),[](double){ PutAtDoor(Me.Player(),TEXT("Player")); return true; });
    Wait(.3);
    Use();
    ThroughTo(TEXT("Player"));
    Act(TEXT("furnish"),[](double)
    {
        auto* Layout=Me.Get<UTownDecorationSubsystem>();
        const struct { FName Item; FIntPoint Cell; } Things[]={{TownItems::Sofa,{1,1}},{TownItems::Chair,{6,2}},{TownItems::Planter,{6,0}},{TownItems::Lamp,{0,1}},{TownItems::Shelf,{3,0}}};
        for (const auto& Thing : Things)
        {
            Me.Player()->Inventory->TryAdd(Thing.Item,1);
            Layout->Place(Me.Player(),Me.Player()->Inventory->FindSlot(Thing.Item),{Thing.Item,Thing.Cell,0});
        }
        return true;
    });
    Await(TEXT("camera outside"));
    Act(TEXT("camera to the host's door"),[](double){ PutAtDoor(Guest(1),TEXT("Player")); return true; });
    Wait(.8);
    Tell(TEXT("camera at home"));
    Await(TEXT("done"));
}

void Arrive(const TCHAR* Role)
{
    Await(TEXT("open"));
    // One after the other, so that the friend is the first guest.
    if (FCString::Strcmp(Role,TEXT("camera"))==0) Await(TEXT("friend"));
    Act(TEXT("join"),[](double Passed)
    {
        if (Passed<2. || Cast<ATownHUD>(Me.PC()->GetHUD())->IsLoadingVillage()) return false;
        int32 Port=17791;
        FParse::Value(FCommandLine::Get(),TEXT("VisitPort="),Port);
        return Me.Session()->Join(FString::Printf(TEXT("127.0.0.1:%d"),Port));
    });
    Act(TEXT("arrive"),[](double){ return Me.Away(); });
    Tell(Role);
}

void Friend()
{
    Arrive(TEXT("friend"));
    Await(TEXT("walk"));
    Act(TEXT("walks"),[](double){ Press(Me,EKeys::D,true); return true; });
    Wait(1.);
    Act(TEXT("stops"),[](double){ Press(Me,EKeys::D,false); return true; });
    Await(TEXT("door"));
    Use();
    ThroughTo(TEXT("Miso"));
    Tell(TEXT("friend inside"));
    Await(TEXT("done"));
}

void Camera()
{
    Arrive(TEXT("camera"));
    Await(TEXT("outdoors"));
    Wait(1.);
    Snap(TEXT("Outdoors"));
    Await(TEXT("talking"));
    Snap(TEXT("Talking"));
    Tell(TEXT("walk"));
    Wait(.5);
    Snap(TEXT("Walking"));
    Tell(TEXT("talking done"));
    Await(TEXT("tree"));
    Wait(.6);
    Snap(TEXT("TreePrompt"));
    Act(TEXT("use"),[](double){ Tap(Me,EKeys::F); return true; });
    Wait(.45);
    Snap(TEXT("Shaking"));
    Wait(.6);
    Snap(TEXT("Fruit"));
    Wait(.8);
    Act(TEXT("a rod"),[](double){ Me.Get<UTownInteractionSubsystem>()->ToggleTool(Me.Player(),0); return true; });
    Wait(.4);
    Tell(TEXT("tree done"));
    Await(TEXT("water"));
    Wait(.4);
    Use();
    Wait(.6);
    Use();
    Wait(1.4);
    Snap(TEXT("Fishing"));
    Act(TEXT("stop"),[](double)
    {
        auto* Actions=Me.Get<UTownInteractionSubsystem>();
        Actions->CancelFor(Me.Player());
        Actions->ToggleTool(Me.Player(),0);
        return true;
    });
    Wait(.5);
    Tell(TEXT("water done"));
    Await(TEXT("door"));
    Wait(.35);
    Snap(TEXT("DoorOpening"));
    Snap(TEXT("DoorEntering"));
    Await(TEXT("friend inside"));
    Tell(TEXT("door seen"));
    Await(TEXT("camera at the door"));
    Use();
    ThroughTo(TEXT("Miso"));
    Wait(1.2);
    Snap(TEXT("Together"));
    Wait(3.);
    Snap(TEXT("TogetherLater"));
    Tell(TEXT("room seen"));
    Await(TEXT("camera at the exit"));
    Use();
    ThroughTo(TEXT("None"));
    Tell(TEXT("room done"));
    Tell(TEXT("camera outside"));
    Await(TEXT("camera at home"));
    Use();
    ThroughTo(TEXT("Player"));
    Wait(1.2);
    Snap(TEXT("HostHome"));
    Wait(.6);
    Tell(TEXT("done"));
}

FAutoConsoleCommandWithWorldAndArgs Gallery(TEXT("Town.VisitGallery"),TEXT("host, friend or camera. Capture a visit in -game -TownNoSave."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* World)
    {
        if (GIsEditor || !World || World->WorldType!=EWorldType::Game || Args.Num()!=1 || !FParse::Param(FCommandLine::Get(),TEXT("TownNoSave")) ||
            !FParse::Value(FCommandLine::Get(),TEXT("VisitStage="),Folder)) return;
        Me.Game=World->GetGameInstance();
        Since=FPlatformTime::Seconds();
        if (Args[0]==TEXT("host")) Host(); else if (Args[0]==TEXT("friend")) Friend(); else Camera();
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Tick),.03f);
    }));
}
#endif
