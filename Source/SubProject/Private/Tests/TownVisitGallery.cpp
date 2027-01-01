// Disposable offscreen look at a visit, from a guest's own window. Three processes, started by Tools/Dev/visit_gallery.ps1:
// the host and a friend without a picture, and the guest who takes the pictures. They wait for each other through empty files in -VisitStage.
#include "TownVisitParty.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Business/Cafe/TownCafeStaffSubsystem.h"
#include "Business/Cafe/TownCafeSubsystem.h"
#include "Business/Startup/TownBusinessSubsystem.h"
#include "Containers/Ticker.h"
#include "Core/Trade/TownDealSubsystem.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Object/Building/TownCafe.h"
#include "Object/Building/TownCounter.h"
#include "Object/Collectible/TownAppleTree.h"
#include "Player/Phone/TownPhoneView.h"
#include "Player/Profile/TownNameDesk.h"
#include "Player/Shopping/TownShopVisit.h"
#include "Player/Working/TownCafeShift.h"
#include "Player/UI/TownHUD.h"
#include "ShaderCompiler.h"
#include "Town/Decoration/TownEditPassComponent.h"
#include "Town/Decoration/TownGuestEditSubsystem.h"
#include "Town/Rest/TownRestSubsystem.h"
#include "Town/Session/TownNameSubsystem.h"
#include "Town/Session/TownVisitorSubsystem.h"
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
    if (FCString::Strcmp(Role,TEXT("friend"))!=0) Await(TEXT("friend"));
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

// The second set: the stall, the cafe and the host's own shop.
void HostShops()
{
    Act(TEXT("open"),[](double Passed)
    {
        if (Passed<2. || Cast<ATownHUD>(Me.PC()->GetHUD())->IsLoadingVillage()) return false;
        int32 Port=17791;
        FParse::Value(FCommandLine::Get(),TEXT("VisitPort="),Port);
        Me.Get<UTownClockSubsystem>()->Restore(6000.,FDateTime(2026,10,5));
        Me.Get<UTownBusinessSubsystem>()->Found(Me.Player(),TEXT("Bakery"),TEXT("몽실 빵집"));
        return Me.Session()->Open(Port);
    });
    Tell(TEXT("open"));
    Tell(TEXT("friend"));
    Await(TEXT("camera"));
    Act(TEXT("at the stall"),[](double)
    {
        for (auto* Someone : Me.Get<UTownNeighborSubsystem>()->Residents()) Me.Get<UTownRoutineSubsystem>()->Send(*Someone,ETownErrand::Home,true);
        PutAt(Guest(0),ETownAction::Shop,[](const AActor&){ return true; });
        PutAt(Me.Player(),ETownAction::Shop,[](const AActor&){ return true; },1);
        return true;
    });
    Wait(.8);
    Tell(TEXT("stall"));
    Await(TEXT("stall done"));
    Act(TEXT("somebody at the cafe"),[](double)
    {
        auto* Cafe=Me.Get<UTownCafeSubsystem>()->Building();
        auto* Staff=Me.Get<UTownCafeStaffSubsystem>();
        Staff->Restore(TEXT("Bomi"),0);
        Staff->Start();
        Put(Me.Player(),Cafe->CustomerSpot(2)+Cafe->GetActorForwardVector()*170.,200);
        return Me.Get<UTownRoutineSubsystem>()->SendTo(*Resident(TEXT("Bomi")),ETownErrand::Trade,Cafe->CustomerSpot(1),true);
    });
    Act(TEXT("on shift"),[](double){ return Me.Get<UTownCafeStaffSubsystem>()->IsOnShift(); });
    Act(TEXT("guest at the cafe"),[](double){ PutAt(Guest(0),ETownAction::Work,[](const AActor&){ return true; }); return true; });
    Act(TEXT("a customer"),[](double){ return Me.Get<UTownCafeSubsystem>()->Seat(*Resident(TEXT("Toto")),TEXT("AppleAde"))>0; });
    Wait(.8);
    Tell(TEXT("cafe"));
    Await(TEXT("cafe done"));
    Act(TEXT("to the bakery"),[](double){ PutAtDoor(Me.Player(),UTownBusinessSubsystem::Hall); return true; });
    Wait(.3);
    Use();
    ThroughTo(UTownBusinessSubsystem::Hall.ToString());
    Act(TEXT("a busy day"),[](double)
    {
        auto* Shop=Me.Get<UTownBusinessSubsystem>();
        if (!Shop->IsTrading() && Shop->Open(Me.Player())!=ETownBusinessResult::Ok) return false;
        Shop->Seat(*Resident(TEXT("Miso")),TEXT("Loaf"));
        Shop->Seat(*Resident(TEXT("Nari")),TEXT("Donut"));
        PutAtDoor(Guest(0),UTownBusinessSubsystem::Hall);
        return true;
    });
    Wait(.8);
    Tell(TEXT("bakery"));
    Await(TEXT("camera in the bakery"));
    Act(TEXT("serves"),[](double)
    {
        auto* Shop=Me.Get<UTownBusinessSubsystem>();
        for (const auto& Sale : TArray<FTownSale>(Shop->Sales())) if (Sale.Stage==ETownSaleStage::Waiting && Shop->Serve(Me.Player(),Sale.Id)==ETownBusinessResult::Ok) break;
        return true;
    });
    Wait(.5);
    Tell(TEXT("served"));
    Await(TEXT("line seen"));
    Act(TEXT("camera to the counter"),[](double){ PutAt(Guest(0),ETownAction::Counter,[](const AActor&){ return true; },1); return true; });
    Wait(.8);
    Tell(TEXT("counter"));
    Await(TEXT("done"));
}

void CameraShops()
{
    const auto Press=[](const TCHAR* Button,int32 Index){ Act(Button,[Button,Index](double){ Me.PC()->ClickBag(Index ? FName(Button,Index) : FName(Button)); return true; }); };
    const auto Paid=[]{ Act(TEXT("paid"),[](double){ return !Me.Get<UTownDealSubsystem>()->Asking(); }); Wait(.3); };
    Arrive(TEXT("camera"));
    Await(TEXT("stall"));
    Wait(.4);
    Act(TEXT("purse"),[](double)
    {
        Me.Player()->Wallet->Restore(1500);
        Me.Player()->Inventory->TryAdd(TownItems::Apple,7);
        Me.Player()->Inventory->TryAdd(TownItems::Shell,4);
        return true;
    });
    Use();
    Act(TEXT("looks"),[](double){ return Me.PC()->GetLocalPlayer()->GetSubsystem<UTownShopVisit>()->IsOpen(); });
    Wait(.3);
    Snap(TEXT("Stall"));
    Press(TEXT("ShopOffer"),1);
    Paid();
    Snap(TEXT("StallBought"));
    Press(TEXT("ShopSellTab"),0);
    Press(TEXT("ShopSlot"),2);
    Wait(.2);
    Snap(TEXT("StallSell"));
    Press(TEXT("ShopBuyTab"),0);
    Press(TEXT("Leave"),0);
    Tell(TEXT("stall done"));
    Await(TEXT("cafe"));
    Wait(.5);
    Snap(TEXT("Cafe"));
    Use();
    Act(TEXT("looks"),[](double){ return Me.PC()->GetLocalPlayer()->GetSubsystem<UTownCafeShift>()->IsOrdering(); });
    Wait(.3);
    Snap(TEXT("CafeMenu"));
    Press(TEXT("CafeBuy"),2);
    Act(TEXT("pouring"),[](double)
    {
        const auto* Mine=Me.Get<UTownCafeSubsystem>()->OrderOf(Me.Player());
        return Mine && Mine->Stage==ETownOrderStage::Pouring && Mine->Fill>.5f;
    });
    Snap(TEXT("CafePouring"));
    Paid();
    Snap(TEXT("CafePaid"));
    Tell(TEXT("cafe done"));
    Await(TEXT("bakery"));
    Use();
    ThroughTo(UTownBusinessSubsystem::Hall.ToString());
    Wait(1.);
    Tell(TEXT("camera in the bakery"));
    Await(TEXT("served"));
    Wait(.2);
    Snap(TEXT("FriendShopLine"));
    Tell(TEXT("line seen"));
    Await(TEXT("counter"));
    Use();
    Act(TEXT("looks"),[](double){ return Me.PC()->GetLocalPlayer()->GetSubsystem<UTownShopVisit>()->IsBrowsing(); });
    Wait(.3);
    Snap(TEXT("FriendShop"));
    Press(TEXT("GuestBuy"),2);
    Paid();
    Snap(TEXT("FriendShopBought"));
    Tell(TEXT("done"));
}

// The third set: the host's own screen with the list of visitors, while two friends are here.
void CameraVisitors()
{
    const auto Press=[](const TCHAR* Button,TFunction<int32()> Number){ Act(Button,[Button,Number](double){ Me.PC()->ClickBag(FName(Button,Number()+1)); return true; }); };
    const auto Id=[](int32 Index){ return [Index]{ return Me.Get<UTownVisitorSubsystem>()->List()[Index].Id; }; };
    Act(TEXT("open"),[](double Passed)
    {
        if (Passed<2. || Cast<ATownHUD>(Me.PC()->GetHUD())->IsLoadingVillage()) return false;
        int32 Port=17791;
        FParse::Value(FCommandLine::Get(),TEXT("VisitPort="),Port);
        Me.Get<UTownClockSubsystem>()->Restore(1300.,FDateTime(2026,10,5));
        return Me.Session()->Open(Port);
    });
    Tell(TEXT("open"));
    Act(TEXT("phone"),[](double){ Me.PC()->TogglePhone(); return true; });
    Press(TEXT("PhoneApp"),[]{ return int32(ETownPhoneApp::Visitors); });
    Wait(.3);
    Snap(TEXT("VisitorsNobody"));
    Act(TEXT("close"),[](double){ Me.PC()->TogglePhone(); return true; });
    Await(TEXT("friend"));
    Await(TEXT("guest"));
    Act(TEXT("together"),[](double)
    {
        const FVector Middle(-430,-60,0);
        Put(Me.Player(),Middle,0);
        Put(Guest(0),Middle+FVector(60,-170,0),60);
        Put(Guest(1),Middle+FVector(60,170,0),-60);
        return true;
    });
    Wait(1.);
    Act(TEXT("phone"),[](double){ Me.PC()->TogglePhone(); return true; });
    Wait(.3);
    Snap(TEXT("PhoneVisitors"));
    Press(TEXT("PhoneApp"),[]{ return int32(ETownPhoneApp::Visitors); });
    Wait(.3);
    Snap(TEXT("Visitors"));
    Press(TEXT("PhoneAllow"),Id(0));
    Wait(.3);
    Snap(TEXT("VisitorsAllowed"));
    Press(TEXT("PhoneKick"),Id(1));
    Wait(.3);
    Snap(TEXT("VisitorsKick"));
    Press(TEXT("PhoneKickYes"),Id(1));
    Act(TEXT("gone"),[](double){ return Me.Get<UTownVisitorSubsystem>()->List().Num()==1; });
    Wait(.2);
    Snap(TEXT("VisitorsOne"));
    Tell(TEXT("done"));
}

// The fourth: a guest who may decorate.
void HostEditing()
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
    Tell(TEXT("friend"));
    Await(TEXT("camera"));
    Act(TEXT("allowed"),[](double)
    {
        Put(Me.Player(),FVector(-430,-230,0),60);
        Put(Guest(0),FVector(-430,-60,0),0);
        return Me.Get<UTownVisitorSubsystem>()->AllowEditing(Me.Get<UTownVisitorSubsystem>()->List()[0].Id,true);
    });
    Await(TEXT("done"));
}

void CameraEditing()
{
    Arrive(TEXT("camera"));
    Act(TEXT("allowed"),[](double){ return UTownEditPassComponent::Allows(Me.Player()); });
    Wait(.4);
    Snap(TEXT("EditAllowed"));
    Act(TEXT("decorates"),[](double)
    {
        for (const FName Item : {TownItems::Bench,TownItems::Lamp,TownItems::Chair}) Me.Player()->Inventory->TryAdd(Item,2);
        Me.PC()->ClickBag(TEXT("Decorate"));
        return Me.PC()->IsDecorating() && Me.PC()->Decorator()->UseFurniture(TownItems::Bench);
    });
    Wait(1.);
    Act(TEXT("puts up a bench"),[](double)
    {
        // The nearest free lawn to the middle of the picture.
        const auto* Layout=Me.Get<UTownDecorationSubsystem>();
        const auto* Grid=Layout->IslandGrid();
        FTownFurnishing Best;
        double Near=1e9;
        for (int32 I=0;I<Grid->Editable.X*Grid->Editable.Y;++I)
        {
            const FTownFurnishing Piece{TownItems::Bench,Grid->EditableStart()+FIntPoint(I%Grid->Editable.X,I/Grid->Editable.X),0};
            const double Far=FVector::Dist2D(Grid->CellCenter(Piece.Cell),Me.Player()->GetActorLocation()+FVector(160,0,0));
            if (Far<Near && Layout->CanPlace(Piece)==ETownEditResult::Ok) { Near=Far; Best=Piece; }
        }
        return Me.Get<UTownGuestEditSubsystem>()->Place(*Me.Player(),Best)==ETownEditResult::Asked;
    });
    Act(TEXT("paid"),[](double){ return !Me.Get<UTownDealSubsystem>()->Asking(); });
    Wait(.35);
    Snap(TEXT("EditPlaced"));
    Tell(TEXT("done"));
}

// The fifth: names over the heads, on the host's screen. The sixth: a night with three people and one bed.
void Called(const TCHAR* Name)
{
    Act(TEXT("is called ")+FString(Name),[Name](double Passed){ return Passed>1. && Me.Player() && Me.Get<UTownNameSubsystem>()->Choose(*Me.Player(),Name); });
}

void Receive(double Hour,bool bFirstName)
{
    Act(TEXT("ready"),[](double Passed){ return Passed>2. && !Cast<ATownHUD>(Me.PC()->GetHUD())->IsLoadingVillage(); });
    if (bFirstName)
    {
        Act(TEXT("asked"),[](double){ Me.PC()->NameDesk()->Open(Me.PC()); return true; });
        Wait(.5);
        Snap(TEXT("NameFirst"));
        Act(TEXT("answers"),[](double){ Me.PC()->ClickBag(FName(TEXT("NameIdea"),1)); return true; });
        Wait(.2);
        Snap(TEXT("NameTyped"));
        Act(TEXT("done"),[](double){ Me.PC()->ClickBag(TEXT("NameDone")); return !Me.PC()->IsNaming(); });
        Wait(.4);
        Snap(TEXT("NameHello"));
    }
    else Called(TEXT("토리"));
    Act(TEXT("open"),[Hour](double)
    {
        int32 Port=17791;
        FParse::Value(FCommandLine::Get(),TEXT("VisitPort="),Port);
        Me.Get<UTownClockSubsystem>()->Restore(Hour,FDateTime(2026,10,5));
        return Me.Session()->Open(Port);
    });
    Tell(TEXT("open"));
    Await(TEXT("friend named"));
    Await(TEXT("guest named"));
}

void CameraNames()
{
    const FVector Middle(-430,-60,0);
    Receive(1300.,true);
    Act(TEXT("together"),[Middle](double)
    {
        Put(Me.Player(),Middle,0);
        Put(Guest(0),Middle+FVector(60,-170,0),60);
        Put(Guest(1),Middle+FVector(60,170,0),-60);
        Outside(TEXT("Miso"),Middle+FVector(190,-20,0),180);
        return true;
    });
    Wait(1.5);
    Snap(TEXT("NamesTogether"));
    Act(TEXT("close together"),[Middle](double)
    {
        Put(Guest(0),Middle+FVector(100,15,0),60);
        Put(Guest(1),Middle+FVector(-95,-10,0),-60);
        return true;
    });
    Wait(1.);
    Snap(TEXT("NamesCrowd"));
    Act(TEXT("talks"),[](double){ PutAt(Me.Player(),ETownAction::Talk,[](const AActor& Owner){ return &Owner==Resident(TEXT("Miso")); }); return true; });
    Wait(.3);
    Use();
    Wait(.8);
    Snap(TEXT("NamesTalking"));
    Act(TEXT("behind things"),[](double)
    {
        Me.Get<UTownInteractionSubsystem>()->CancelFor(Me.Player());
        // One behind the house, one behind a tree, seen from the south.
        PutAtDoor(Me.Player(),TEXT("Player"));
        const FVector Here=Me.Player()->GetActorLocation();
        const auto* Eye=Me.PC()->PlayerCameraManager.Get();
        const FVector Ahead=FVector(Eye->GetCameraRotation().Vector().X,Eye->GetCameraRotation().Vector().Y,0).GetSafeNormal();
        ATownDoor* Door=nullptr;
        for (TActorIterator<ATownDoor> It(Me.World());It;++It) if (!It->bExit && It->Address==TEXT("Player")) Door=*It;
        Put(Me.Player(),Here-Ahead*120.,Ahead.Rotation().Yaw);
        Put(Guest(0),Door->GetActorLocation()+Ahead*560.,0);
        ATownAppleTree* Tree=nullptr;
        for (TActorIterator<ATownAppleTree> It(Me.World());It;++It)
            if (!Tree || FVector::DistSquared2D(It->GetActorLocation(),Here)<FVector::DistSquared2D(Tree->GetActorLocation(),Here)) Tree=*It;
        Put(Guest(1),Tree->GetActorLocation()+Ahead*110.,0);
        return true;
    });
    Wait(1.5);
    Snap(TEXT("NamesBehind"));
    Act(TEXT("phone"),[](double){ Me.PC()->TogglePhone(); return true; });
    Wait(.4);
    Snap(TEXT("NamePhone"));
    Act(TEXT("rename"),[](double){ Me.PC()->ClickBag(TEXT("PhoneName")); return Me.PC()->IsNaming(); });
    Wait(.4);
    Snap(TEXT("NameChange"));
    Act(TEXT("close"),[](double){ Me.PC()->ClickBag(TEXT("NameCancel")); Me.PC()->TogglePhone(); return true; });
    Act(TEXT("home"),[](double)
    {
        PutAtDoor(Me.Player(),TEXT("Player"));
        return true;
    });
    Wait(.5);
    Use();
    ThroughTo(TEXT("Player"));
    Act(TEXT("they follow"),[](double)
    {
        PutAtDoor(Guest(0),TEXT("Player"));
        PutAtDoor(Guest(1),TEXT("Player"),1);
        return true;
    });
    Wait(.8);
    Tell(TEXT("enter"));
    Await(TEXT("friend inside"));
    Await(TEXT("guest inside"));
    Wait(1.);
    Snap(TEXT("NamesIndoors"));
    Tell(TEXT("done"));
}

void CameraNight()
{
    Receive(5200.,false);
    Act(TEXT("home"),[](double){ PutAtDoor(Me.Player(),TEXT("Player")); return true; });
    Wait(.5);
    Use();
    ThroughTo(TEXT("Player"));
    Act(TEXT("a bed"),[](double)
    {
        auto* Layout=Me.Get<UTownDecorationSubsystem>();
        const struct { FName Item; FIntPoint Cell; } Things[]={{TownItems::Bed,{3,1}},{TownItems::Lamp,{0,0}}};
        for (const auto& Thing : Things)
        {
            Me.Player()->Inventory->TryAdd(Thing.Item,1);
            const auto Result=Layout->Place(Me.Player(),Me.Player()->Inventory->FindSlot(Thing.Item),{Thing.Item,Thing.Cell,0});
            UE_LOG(LogTemp,Display,TEXT("VisitGallery placed %s: %d"),*Thing.Item.ToString(),int32(Result));
        }
        PutAtDoor(Guest(0),TEXT("Player"));
        PutAtDoor(Guest(1),TEXT("Player"),1);
        return true;
    });
    Wait(.8);
    Tell(TEXT("enter"));
    Await(TEXT("friend inside"));
    Await(TEXT("guest inside"));
    Wait(.5);
    const auto Beside=[](TFunction<ATownPlayerCharacter*()> Who,int32 Side)
    {
        Act(TEXT("beside the bed"),[Who,Side](double){ PutAt(Who(),ETownAction::Sleep,[](const AActor&){ return true; },Side); return true; });
        Wait(.8);
    };
    Beside([]{ return Guest(0); },0);
    Tell(TEXT("friend to bed"));
    Act(TEXT("one in bed"),[](double){ return Me.Get<UTownRestSubsystem>()->InBed()==1; });
    Wait(.6);
    Snap(TEXT("NightNotice"));
    Beside([]{ return Me.Player(); },2);
    Use();
    Act(TEXT("two in bed"),[](double){ return Me.Get<UTownRestSubsystem>()->InBed()==2; });
    Wait(.8);
    Snap(TEXT("NightWaiting"));
    Beside([]{ return Guest(1); },3);
    Tell(TEXT("guest to bed"));
    Act(TEXT("all in bed"),[](double){ return Me.Get<UTownRestSubsystem>()->InBed()==3; });
    Wait(.45);
    Snap(TEXT("NightAll"));
    Act(TEXT("asleep"),[](double){ return Me.Get<UTownRestSubsystem>()->IsAsleep(); });
    Act(TEXT("morning"),[](double Passed){ return Passed>.6 && !Me.Get<UTownRestSubsystem>()->IsAsleep(); });
    Wait(.9);
    Snap(TEXT("NightMorning"));
    Tell(TEXT("done"));
}

void Visitor(const TCHAR* Role,const TCHAR* Name,bool bNight)
{
    // Without a save a name does not travel, so it is chosen on arrival.
    Arrive(Role);
    Called(Name);
    Tell(FString(Role)+TEXT(" named"));
    Await(TEXT("enter"));
    Use();
    ThroughTo(TEXT("Player"));
    Tell(FString(Role)+TEXT(" inside"));
    if (bNight)
    {
        Await(FString(Role)+TEXT(" to bed"));
        Use();
    }
    Await(TEXT("done"));
}

FAutoConsoleCommandWithWorldAndArgs Gallery(TEXT("Town.VisitGallery"),TEXT("host, friend, camera, or host and camera with shops or editing, or friend, guest and camera with visitors, names or night. Capture a visit in -game -TownNoSave."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* World)
    {
        if (GIsEditor || !World || World->WorldType!=EWorldType::Game || Args.IsEmpty() || !FParse::Param(FCommandLine::Get(),TEXT("TownNoSave")) ||
            !FParse::Value(FCommandLine::Get(),TEXT("VisitStage="),Folder)) return;
        Me.Game=World->GetGameInstance();
        Since=FPlatformTime::Seconds();
        const FString Set=Args.Num()>1 ? Args[1] : FString();
        const bool bShops=Set==TEXT("shops");
        const bool bHost=Args[0]==TEXT("host");
        if (Set==TEXT("visitors"))
        {
            // Here the host takes the pictures.
            if (Args[0]==TEXT("camera")) CameraVisitors();
            else
            {
                Arrive(*Args[0]);
                Await(TEXT("done"));
            }
        }
        else if (Set==TEXT("names") || Set==TEXT("night"))
        {
            const bool bNight=Set==TEXT("night");
            if (Args[0]==TEXT("camera")) bNight ? CameraNight() : CameraNames();
            else Visitor(*Args[0],Args[0]==TEXT("friend") ? TEXT("보리") : TEXT("하늘바라기곰"),bNight);
        }
        else if (Set==TEXT("editing")) bHost ? HostEditing() : CameraEditing();
        else
        if (Args[0]==TEXT("host")) bShops ? HostShops() : Host(); else if (bShops) CameraShops(); else if (Args[0]==TEXT("friend")) Friend(); else Camera();
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Tick),.03f);
    }));
}
#endif
