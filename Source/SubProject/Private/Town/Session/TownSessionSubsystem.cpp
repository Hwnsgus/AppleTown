#include "Town/Session/TownSessionSubsystem.h"
#include "Core/Interaction/TownGuestSubsystem.h"
#include "Core/Trade/TownDealSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/NetDriver.h"
#include "Engine/PendingNetGame.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "IPAddress.h"
#include "TimerManager.h"
#include "Town/Decoration/TownDecorationSubsystem.h"

#define LOCTEXT_NAMESPACE "TownSession"

void UTownSessionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    GEngine->OnNetworkFailure().AddUObject(this,&ThisClass::OnNetworkFailure);
    GEngine->OnTravelFailure().AddUObject(this,&ThisClass::OnTravelFailure);
}

void UTownSessionSubsystem::Deinitialize()
{
    if (GEngine)
    {
        GEngine->OnNetworkFailure().RemoveAll(this);
        GEngine->OnTravelFailure().RemoveAll(this);
    }
    Super::Deinitialize();
}

bool UTownSessionSubsystem::Open(int32 Number)
{
    auto* World=GetWorld();
    if (!World || World->GetNetMode()!=NM_Standalone || Number<0 || Number>MAX_uint16 ||
        !World->GetSubsystem<UTownDecorationSubsystem>()->IslandGrid()) return false;
    FURL Url;
    Url.Port=Number;
    if (!World->Listen(Url)) return false;
    UE_LOG(LogTemp,Display,TEXT("The island is open on port %d"),Port());
    return true;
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
    Guests->SetClosing(false);
}

bool UTownSessionSubsystem::IsOpen() const
{
    return GetWorld() && GetWorld()->GetNetMode()==NM_ListenServer;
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
    const FURL Url(nullptr,*Clean,TRAVEL_Absolute);
    if (!Url.Valid || Url.Host.IsEmpty()) return false;
    Pending=FText::GetEmpty();
    PC->ClientTravel(Clean,TRAVEL_Absolute);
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
    // A host hears about every guest who drops out.
    if (!Pending.IsEmpty() || IsOpen()) return;
    UE_LOG(LogTemp,Display,TEXT("Connection ended: %s %s"),ENetworkFailure::ToString(Type),*Error);
    if (Error.Contains(TEXT("Server full"))) Pending=LOCTEXT("Full","친구의 섬이 꽉 찼어요.");
    else if (Type==ENetworkFailure::OutdatedClient || Type==ENetworkFailure::OutdatedServer)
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
