#include "Town/Session/TownSessionSubsystem.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownGuestSubsystem.h"
#include "Core/Trade/TownDealSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/PendingNetGame.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "IPAddress.h"
#include "Misc/NetworkVersion.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Save/TownOrchardSave.h"
#include "Town/Session/TownNameSubsystem.h"

#define LOCTEXT_NAMESPACE "TownSession"

namespace
{
const TCHAR* const CallerOption=TEXT("Visitor");
const TCHAR* const VersionOption=TEXT("Build");
const TCHAR* const KeyOption=TEXT("Door");
const TCHAR* const GameTitle=TEXT("AppleTown");
// Raise this when two games with the same save version no longer understand each other.
constexpr int32 TalkVersion=4;
const TCHAR* const AddressDriver=TEXT("/Script/OnlineSubsystemUtils.IpNetDriver");

// Which kind of connection the next world opens or joins with.
void UseDriver(const TCHAR* Driver)
{
    auto* Entry=GEngine->NetDriverDefinitions.FindByPredicate([](const FNetDriverDefinition& Each){ return Each.DefName==NAME_GameNetDriver; });
    if (Entry) Entry->DriverClassName=Entry->DriverClassNameFallback=FName(Driver);
}
}

void UTownSessionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    GEngine->OnNetworkFailure().AddUObject(this,&ThisClass::OnNetworkFailure);
    GEngine->OnTravelFailure().AddUObject(this,&ThisClass::OnTravelFailure);
    FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this,&ThisClass::OnArrived);
    UseLine(MakeTownSteamLine());
}

void UTownSessionSubsystem::Deinitialize()
{
    if (GEngine)
    {
        GEngine->OnNetworkFailure().RemoveAll(this);
        GEngine->OnTravelFailure().RemoveAll(this);
    }
    FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
    FTSTicker::RemoveTicker(Packing);
    FTSTicker::RemoveTicker(Doorbell);
    Line.Reset();
    Super::Deinitialize();
}

bool UTownSessionSubsystem::Open(int32 Number)
{
    return Listen(Number,AddressDriver);
}

bool UTownSessionSubsystem::Listen(int32 Number,const TCHAR* Driver)
{
    auto* World=GetWorld();
    if (!World || World->GetNetMode()!=NM_Standalone || Number<0 || Number>MAX_uint16 ||
        !World->GetSubsystem<UTownDecorationSubsystem>()->IslandGrid()) return false;
    FURL Url;
    Url.Port=Number;
    UseDriver(Driver);
    if (!World->Listen(Url)) return false;
    UE_LOG(LogTemp,Display,TEXT("The island is open on port %d"),Port());
    return true;
}

void UTownSessionSubsystem::UseLine(TUniquePtr<ITownFriendLine> New)
{
    Line=MoveTemp(New);
    if (!Line) return;
    Line->OnRoom=[this](bool bMade){ OnRoom(bMade); };
    Line->OnWindow=[this]{ if (GetWorld()) GetWorld()->GetTimerManager().ClearTimer(Patience); };
    Line->OnInvited=[this](const FTownRoomSign* Sign){ OnInvited(Sign); };
    Line->OnWay=[this](const FString& Address){ OnWay(Address); };
}

void UTownSessionSubsystem::Tell(const FText& Words) const
{
    if (GetWorld()) GetWorld()->GetSubsystem<UTownFeedback>()->Notify(Words,TEXT("Bag"));
}

FString UTownSessionSubsystem::Version()
{
    return FString::Printf(TEXT("%s-%d-%d"),*FNetworkVersion::GetProjectVersion(),UTownOrchardSave::CurrentVersion,TalkVersion);
}

bool UTownSessionSubsystem::CanInvite() const
{
    return GetWorld() && GetWorld()->GetNetMode()!=NM_Client;
}

void UTownSessionSubsystem::Invite()
{
    if (!CanInvite()) return;
    if (!Line || !Line->IsReady()) { Tell(LOCTEXT("NoSteam","스팀을 먼저 켜고 게임을 다시 시작해 주세요.")); return; }
    if (IsOpen())
    {
        if (bHasRoom) AskFriends();
        else if (OurKey.IsEmpty()) Tell(LOCTEXT("ByAddress","지금은 주소로 들어오는 섬이라 초대할 수 없어요."));
        return;
    }
    if (!Listen(DefaultPort,Line->Driver())) { Tell(LOCTEXT("NotOpen","섬을 열지 못했어요. 잠시 뒤에 다시 해 주세요.")); return; }
    OurKey=FGuid::NewGuid().ToString(EGuidFormats::Digits);
    Tell(LOCTEXT("Opening","친구를 부를 준비를 하고 있어요."));
    Line->MakeRoom({GameTitle,Version(),OurKey},MaxPeople);
}

void UTownSessionSubsystem::OnRoom(bool bMade)
{
    // Closed again in the meantime.
    if (!IsOpen() || OurKey.IsEmpty()) { Line->Depart(); return; }
    bHasRoom=bMade;
    if (bMade) { AskFriends(); return; }
    Close();
    Tell(LOCTEXT("NoRoom","스팀에 방을 만들지 못했어요. 잠시 뒤에 다시 해 주세요."));
}

void UTownSessionSubsystem::AskFriends()
{
    const auto Help=[this]{ Tell(LOCTEXT("NoWindow","초대 창이 안 보이면 스팀 친구 목록에서 친구를 골라 초대해 주세요.")); };
    if (!Line->AskFriends()) { Help(); return; }
    // Steam does not say when its window cannot be shown over the game.
    GetWorld()->GetTimerManager().SetTimer(Patience,FTimerDelegate::CreateWeakLambda(this,Help),3.f,false);
}

void UTownSessionSubsystem::OnInvited(const FTownRoomSign* Sign)
{
    auto* World=GetWorld();
    FTSTicker::RemoveTicker(Doorbell);
    Doorbell.Reset();
    if (!World || !World->HasBegunPlay())
    {
        // Between two maps, or while the game is still starting. Nobody could read an answer yet.
        Doorbell=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,[this,Kept=Sign ? *Sign : FTownRoomSign()](float)
        {
            if (!GetWorld() || !GetWorld()->HasBegunPlay()) return true;
            const FTownRoomSign Now=Kept;
            Doorbell.Reset();
            OnInvited(&Now);
            return false;
        }),.25f);
        return;
    }
    if (!Sign || Sign->Game!=GameTitle || Sign->Key.IsEmpty()) { Tell(LOCTEXT("BadInvitation","끝난 초대이거나 이 게임의 초대가 아니에요.")); return; }
    if (Sign->Version!=Version()) { Tell(LOCTEXT("Version","친구와 게임 버전이 달라요.")); return; }
    // Nobody is sent home because their host went out.
    if (IsOpen() && World->GetNetDriver()->ClientConnections.Num()) { Tell(LOCTEXT("HasGuests","지금 친구가 놀러 와 있어요. 친구가 돌아간 뒤에 다시 수락해 주세요.")); return; }
    TheirKey=Sign->Key;
    FTSTicker::RemoveTicker(Packing);
    Packing=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,[this](float){ return SetOut(); }),.25f);
}

bool UTownSessionSubsystem::SetOut()
{
    auto* World=GetWorld();
    const auto* Context=GetGameInstance()->GetWorldContext();
    if (!World || World->bIsTearingDown || !World->HasBegunPlay() || !Context || !Context->TravelURL.IsEmpty() || Context->PendingNetGame) return true;
    // Home first, from wherever we are.
    if (World->GetNetMode()==NM_Client)
    {
        if (!World->GetTimerManager().IsTimerActive(Leaving)) Leave();
        return true;
    }
    if (IsOpen()) { Close(); return true; }
    const auto* PC=GetGameInstance()->GetFirstLocalPlayerController(World);
    const auto* User=PC ? PC->GetPawn<ATownCharacterBase>() : nullptr;
    // Nobody leaves before their own island is there and they have a name.
    if (!User || World->GetTimeSeconds()<2. ||
        (World->GetSubsystem<UTownOrchardSaveSubsystem>()->IsKeeping() && UTownNameSubsystem::Chosen(User).IsEmpty())) return true;
    Packing.Reset();
    Tell(LOCTEXT("SetOut","친구의 섬으로 가고 있어요."));
    Line->Follow();
    return false;
}

void UTownSessionSubsystem::OnWay(const FString& Address)
{
    // The player has accepted another invitation in the meantime. That one is next.
    if (Packing.IsValid()) return;
    if (!Address.IsEmpty() && !TheirKey.IsEmpty() && Go(Address,Line->Driver())) return;
    TheirKey.Reset();
    Line->Depart();
    Tell(LOCTEXT("NoAnswer","친구의 섬에 연결하지 못했어요."));
}

void UTownSessionSubsystem::GiveUpRoom()
{
    if (!Line || TheirKey.IsEmpty() || Packing.IsValid()) return;
    TheirKey.Reset();
    Line->Depart();
}

void UTownSessionSubsystem::OnArrived(UWorld* World)
{
    // At home again, for whatever reason. The friend's room is not ours any more.
    if (!World || World->GetGameInstance()!=GetGameInstance() || World->GetNetMode()!=NM_Standalone || !Line || Packing.IsValid()) return;
    TheirKey.Reset();
    Line->Depart();
}

void UTownSessionSubsystem::Close()
{
    if (!IsOpen() || GetWorld()->GetTimerManager().IsTimerActive(Closing)) return;
    GetWorld()->GetSubsystem<UTownGuestSubsystem>()->SetClosing(true);
    // Long enough for a slow connection to confirm, or to repeat what was lost.
    CloseBy=GetWorld()->GetTimeSeconds()+2.;
    Finish();
}

void UTownSessionSubsystem::Finish()
{
    auto* World=GetWorld();
    auto* Guests=World->GetSubsystem<UTownGuestSubsystem>();
    if (IsOpen() && (Guests->Underway() || World->GetSubsystem<UTownDealSubsystem>()->Underway()) && World->GetTimeSeconds()<CloseBy)
    {
        World->GetTimerManager().SetTimer(Closing,this,&ThisClass::Finish,.05f,false);
        return;
    }
    if (IsOpen()) GEngine->ShutdownWorldNetDriver(World);
    if (!OurKey.IsEmpty() && Line) Line->Depart();
    OurKey.Reset();
    bHasRoom=false;
    World->GetTimerManager().ClearTimer(Patience);
    Guests->SetClosing(false);
}

bool UTownSessionSubsystem::SendHome(APlayerController& Guest)
{
    auto* World=GetWorld();
    const auto* User=Guest.GetPawn<ATownCharacterBase>();
    if (!IsOpen() || !User || !User->IsRemoteGuest() || IsSendingHome(&Guest)) return false;
    if (const auto* Id=Callers.Find(&Guest)) Unwelcome.Add(*Id);
    World->GetSubsystem<UTownGuestSubsystem>()->SetLeaving(*User);
    Going.Add({&Guest,World->GetTimeSeconds()});
    World->GetTimerManager().SetTimer(Escort,this,&ThisClass::SeeOff,.05f,true);
    return true;
}

bool UTownSessionSubsystem::IsSendingHome(const APlayerController* Guest) const
{
    return Going.ContainsByPredicate([&](const FGoing& Entry){ return Guest && Entry.Guest.Get()==Guest; });
}

void UTownSessionSubsystem::SeeOff()
{
    auto* World=GetWorld();
    for (int32 I=Going.Num()-1;I>=0;--I)
    {
        auto& Entry=Going[I];
        auto* Guest=Entry.Guest.Get();
        const auto* User=Guest ? Guest->GetPawn<ATownCharacterBase>() : nullptr;
        const double Passed=World->GetTimeSeconds()-Entry.Since;
        if (!User || !IsOpen()) { Going.RemoveAt(I); continue; }
        const bool bBusy=World->GetSubsystem<UTownGuestSubsystem>()->Underway(User) || World->GetSubsystem<UTownDealSubsystem>()->Underway(User);
        if (!Entry.bTold && (!bBusy || Passed>2.))
        {
            // Their own game goes home, and keeps everything in order on the way.
            Guest->ClientWasKicked(LOCTEXT("SentHome","친구가 오늘은 그만 놀자고 했어요."));
            Entry.bTold=true;
            Entry.Since=World->GetTimeSeconds();
        }
        // A game that does not listen.
        else if (Entry.bTold && Passed>3.)
        {
            World->GetAuthGameMode()->GameSession->KickPlayer(Guest,FText::GetEmpty());
            Going.RemoveAt(I);
        }
    }
    if (Going.IsEmpty()) World->GetTimerManager().ClearTimer(Escort);
}

FString UTownSessionSubsystem::LoginOptions() const
{
    return FString::Printf(TEXT("%s=%s?%s=%s?%s=%s"),CallerOption,*Me.ToString(EGuidFormats::Digits),VersionOption,*Version(),KeyOption,*TheirKey);
}

FString UTownSessionSubsystem::Refusal(const FString& Options) const
{
    const FString Id=UGameplayStatics::ParseOption(Options,CallerOption);
    if (UGameplayStatics::ParseOption(Options,VersionOption)!=Version()) return TEXT("Other version");
    // Without the key somebody knows our Steam number but has not been in our room.
    if (Id.IsEmpty() || Unwelcome.Contains(Id) || UGameplayStatics::ParseOption(Options,KeyOption)!=OurKey) return TEXT("Not welcome");
    return FString();
}

void UTownSessionSubsystem::Remember(const APlayerController& Guest,const FString& Options)
{
    for (auto It=Callers.CreateIterator();It;++It) if (!It->Key.IsValid()) It.RemoveCurrent();
    Callers.Add(&Guest,UGameplayStatics::ParseOption(Options,CallerOption));
}

bool UTownSessionSubsystem::IsOpen() const
{
    return GetWorld() && GetWorld()->GetNetMode()==NM_ListenServer;
}

int32 UTownSessionSubsystem::Arriving() const
{
    const auto* Driver=IsOpen() ? GetWorld()->GetNetDriver() : nullptr;
    if (!Driver) return 0;
    for (auto It=Doorway.CreateIterator();It;++It) if (!It->Key.IsValid()) It.RemoveCurrent();
    const double Now=FPlatformTime::Seconds();
    int32 Count=0;
    for (const UNetConnection* Guest : Driver->ClientConnections)
    {
        // Past the door, and no character yet. A game that never finishes loading is not waited for.
        if (!Guest || Guest->PlayerController || Guest->GetConnectionState()!=USOCK_Open || Guest->ClientLoginState!=EClientLoginState::Welcomed) continue;
        Count+=Now-Doorway.FindOrAdd(Guest,Now)<ArrivalLimit;
    }
    return Count;
}

int32 UTownSessionSubsystem::Port() const
{
    auto* Driver=GetWorld() ? GetWorld()->GetNetDriver() : nullptr;
    const auto Address=Driver ? Driver->GetLocalAddr() : nullptr;
    return Address.IsValid() ? Address->GetPort() : 0;
}

bool UTownSessionSubsystem::Join(const FString& Address)
{
    const FString Clean=Address.TrimStartAndEnd();
    auto* World=GetWorld();
    auto* PC=World ? GetGameInstance()->GetFirstLocalPlayerController(World) : nullptr;
    // An address only. Anything else would be read as a map or as options.
    for (const TCHAR C : Clean)
        if (!FChar::IsAlnum(C) && C!=TEXT('.') && C!=TEXT(':') && C!=TEXT('-')) return false;
    if (!PC || Clean.IsEmpty() || World->GetNetMode()!=NM_Standalone) return false;
    TheirKey.Reset();
    return Go(Clean,AddressDriver);
}

bool UTownSessionSubsystem::Go(const FString& Address,const TCHAR* Driver)
{
    auto* World=GetWorld();
    auto* PC=World ? GetGameInstance()->GetFirstLocalPlayerController(World) : nullptr;
    const FURL Url(nullptr,*Address,TRAVEL_Absolute);
    if (!PC || World->GetNetMode()!=NM_Standalone || !Url.Valid || Url.Host.IsEmpty()) return false;
    UseDriver(Driver);
    Pending=FText::GetEmpty();
    if (!Me.IsValid()) Me=World->GetSubsystem<UTownOrchardSaveSubsystem>()->VisitorId();
    PC->ClientTravel(Address,TRAVEL_Absolute);
    return true;
}

void UTownSessionSubsystem::Leave(const FText& Reason)
{
    auto* World=GetWorld();
    if (!World || World->GetNetMode()!=NM_Client) return;
    Pending=Reason;
    LeaveBy=World->GetTimeSeconds()+1.5;
    Part();
}

void UTownSessionSubsystem::Part()
{
    auto* World=GetWorld();
    if (!World || World->GetNetMode()!=NM_Client) return;
    // What we have paid for should reach the host's till.
    if (World->GetSubsystem<UTownDealSubsystem>()->IsTelling() && World->GetTimeSeconds()<LeaveBy)
    {
        World->GetTimerManager().SetTimer(Leaving,this,&ThisClass::Part,.05f,false);
        return;
    }
    GEngine->HandleDisconnect(World,World->GetNetDriver());
}

FText UTownSessionSubsystem::TakeNotice()
{
    return MoveTemp(Pending);
}

bool UTownSessionSubsystem::IsKnocking(const UNetDriver* Driver) const
{
    const auto* Context=GetGameInstance()->GetWorldContext();
    return Driver && Context && Context->PendingNetGame && Context->PendingNetGame->GetNetDriver()==Driver;
}

void UTownSessionSubsystem::OnNetworkFailure(UWorld* World,UNetDriver* Driver,ENetworkFailure::Type Type,const FString& Error)
{
    // Several windows can share one engine. While still knocking, the engine names only the connection.
    if (World ? World->GetGameInstance()!=GetGameInstance() : !IsKnocking(Driver)) return;
    // Turned away at the door, so no map is loaded that would tell us.
    if (!World) GiveUpRoom();
    // A host hears about every guest who drops out.
    if (!Pending.IsEmpty() || IsOpen()) return;
    UE_LOG(LogTemp,Display,TEXT("Connection ended: %s %s"),ENetworkFailure::ToString(Type),*Error);
    if (Error.Contains(TEXT("Server full"))) Pending=LOCTEXT("Full","친구의 섬이 꽉 찼어요.");
    else if (Error.Contains(TEXT("Not welcome"))) Pending=LOCTEXT("NotNow","지금은 이 섬에 놀러 갈 수 없어요.");
    else if (Error.Contains(TEXT("Other version")) || Type==ENetworkFailure::OutdatedClient || Type==ENetworkFailure::OutdatedServer)
        Pending=LOCTEXT("Version","친구와 게임 버전이 달라요.");
    else if (World && World->GetNetMode()==NM_Client) Pending=LOCTEXT("Lost","친구의 섬과 연결이 끊겨 돌아왔어요.");
    else Pending=LOCTEXT("NoAnswer","친구의 섬에 연결하지 못했어요.");
}

void UTownSessionSubsystem::OnTravelFailure(UWorld* World,ETravelFailure::Type Type,const FString& Error)
{
    if (!World || World->GetGameInstance()!=GetGameInstance() || !Pending.IsEmpty()) return;
    UE_LOG(LogTemp,Display,TEXT("Travel failed: %s %s"),ETravelFailure::ToString(Type),*Error);
    Pending=LOCTEXT("NoAnswer","친구의 섬에 연결하지 못했어요.");
}

#if !UE_BUILD_SHIPPING
namespace
{
UTownSessionSubsystem* SessionOf(UWorld* World)
{
    return World && World->GetGameInstance() ? World->GetGameInstance()->GetSubsystem<UTownSessionSubsystem>() : nullptr;
}

FAutoConsoleCommandWithWorldAndArgs OpenCommand(TEXT("Town.Open"),TEXT("Lets others onto this island: Town.Open [port]"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* World)
    {
        auto* Session=SessionOf(World);
        if (!Session || !Session->Open(Args.IsEmpty() ? UTownSessionSubsystem::DefaultPort : FCString::Atoi(*Args[0])))
            UE_LOG(LogTemp,Warning,TEXT("The island could not be opened"));
    }));
FAutoConsoleCommandWithWorldAndArgs JoinCommand(TEXT("Town.Join"),TEXT("Visits another island: Town.Join <address[:port]>"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* World)
    {
        auto* Session=SessionOf(World);
        if (!Session || Args.IsEmpty() || !Session->Join(Args[0])) UE_LOG(LogTemp,Warning,TEXT("That address cannot be visited"));
    }));
FAutoConsoleCommandWithWorld LeaveCommand(TEXT("Town.Leave"),TEXT("Goes back to our own island"),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World){ if (auto* Session=SessionOf(World)) Session->Leave(); }));
FAutoConsoleCommandWithWorld CloseCommand(TEXT("Town.Close"),TEXT("Sends the guests home"),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World){ if (auto* Session=SessionOf(World)) Session->Close(); }));
}
#endif
#undef LOCTEXT_NAMESPACE
