// Every number in here is made up.
#include "Town/Session/TownLogGuard.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownLogGuardTest,"SubProject.Multiplayer.LogGuard",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTownLogGuardTest::RunTest(const FString& Parameters)
{
    struct FPaper final : FOutputDevice
    {
        TArray<FString> Lines;
        virtual void Serialize(const TCHAR* Line,ELogVerbosity::Type,const FName&) override { Lines.Add(Line); }
    } Paper;
    FTownLogGuard Guard(Paper);
    const auto Writes=[&](const TCHAR* Category,ELogVerbosity::Type Verbosity,const TCHAR* Line)
    {
        Paper.Lines.Reset();
        Guard.Serialize(Line,Verbosity,FName(Category),1.);
        return FString::Join(Paper.Lines,TEXT("|"));
    };
    TestEqual(TEXT("The dump of a room"),Writes(TEXT("LogOnlineSession"),ELogVerbosity::Verbose,TEXT("OwningPlayerName: Somebody")),FString());
    TestEqual(TEXT("The voice of Steam"),Writes(TEXT("LogSteamSocketsAPI"),ELogVerbosity::Error,TEXT("Problem with Somebody")),FString());
    TestEqual(TEXT("A warning"),Writes(TEXT("LogSockets"),ELogVerbosity::Warning,TEXT("Somebody left")),FString());
    TestEqual(TEXT("A real error"),Writes(TEXT("LogOnline"),ELogVerbosity::Error,TEXT("Steam is missing")),FString(TEXT("Steam is missing")));
    TestEqual(TEXT("Our own lines"),Writes(TEXT("LogTemp"),ELogVerbosity::Display,TEXT("Steam room made: 1")),FString(TEXT("Steam room made: 1")));
    TestEqual(TEXT("Addresses"),Writes(TEXT("LogNet"),ELogVerbosity::Log,TEXT("From 76561190000000001:7777 to 76561190000000002:0")),FString(TEXT("From friend:7777 to friend:0")));
    TestEqual(TEXT("Other spellings"),Writes(TEXT("LogNet"),ELogVerbosity::Log,TEXT("[0x110000112ABCDEF] [U:1:12345]")),FString(TEXT("[friend] [friend]")));
    TestEqual(TEXT("Ordinary numbers"),Writes(TEXT("LogNet"),ELogVerbosity::Log,TEXT("127.0.0.1:7777 after 15.02")),FString(TEXT("127.0.0.1:7777 after 15.02")));
    return true;
}
#endif
