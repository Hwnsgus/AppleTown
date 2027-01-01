#include "Town/Session/TownNameSubsystem.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownGuestSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Player/Customization/TownStyleSubsystem.h"
#include "TimerManager.h"
#include "Town/Save/TownOrchardSave.h"

#define LOCTEXT_NAMESPACE "TownNames"

namespace
{
// A name or a look changes this often at most, whatever a guest's game sends. The last one counts.
constexpr double CardPause=1.;

struct FGlyphRange { uint32 First,Last; };

// Nothing that cannot be seen, turns the text around or sits on top of another letter. The font has no emoji either.
bool IsHiddenGlyph(uint32 Code)
{
    static constexpr FGlyphRange Hidden[]={{0x0000,0x001F},{0x007F,0x009F},{0x00AD,0x00AD},{0x0300,0x036F},{0x0483,0x0489},{0x0591,0x05BD},
        {0x0610,0x061A},{0x061C,0x061C},{0x064B,0x065F},{0x0E31,0x0E31},{0x0E34,0x0E3A},{0x0E47,0x0E4E},
        {0x1100,0x11FF},{0x17B4,0x17B5},{0x180B,0x180F},{0x1AB0,0x1AFF},{0x1DC0,0x1DFF},{0x200B,0x200F},{0x2028,0x202E},{0x2060,0x206F},
        {0x20D0,0x20FF},{0x302A,0x302F},{0x3099,0x309A},{0x3164,0x3164},{0xA960,0xA97F},{0xD7B0,0xF8FF},{0xFE00,0xFE0F},{0xFE20,0xFE2F},{0xFEFF,0xFEFF},
        {0xFFA0,0xFFA0},{0xFFF0,0x10FFFF}};
    for (const auto& Range : Hidden) if (Code>=Range.First && Code<=Range.Last) return true;
    return false;
}

bool IsBlankGlyph(uint32 Code)
{
    return Code==' ' || Code=='\t' || Code=='\n' || Code=='\r' || Code==0x00A0 || Code==0x1680 || (Code>=0x2000 && Code<=0x200A) ||
        Code==0x2028 || Code==0x2029 || Code==0x202F || Code==0x205F || Code==0x2800 || Code==0x3000;
}

// Names that look the same to a friend count as the same.
FString NameKey(const FString& Name) { return Name.Replace(TEXT(" "),TEXT("")).ToLower(); }
}

FString UTownNameSubsystem::Clean(const FString& Typed)
{
    FString Result;
    for (const TCHAR Letter : Typed)
    {
        uint32 Code=uint32(Letter);
        // Full-width Latin letters.
        if (Code>=0xFF01 && Code<=0xFF5E) Code-=0xFEE0;
        if (IsBlankGlyph(Code))
        {
            if (!Result.IsEmpty() && !Result.EndsWith(TEXT(" "))) Result+=TEXT(' ');
        }
        else if (!IsHiddenGlyph(Code)) Result+=TCHAR(Code);
        if (Result.Len()>Limit) break;
    }
    return Result.Left(Limit).TrimStartAndEnd();
}

FString UTownNameSubsystem::Chosen(const ATownCharacterBase* Player)
{
    const auto* Card=Player ? Player->FindComponentByClass<UTownCardComponent>() : nullptr;
    return Card ? Card->Get().Name : FString();
}

FString UTownNameSubsystem::NameOf(const ATownCharacterBase* User)
{
    const auto* State=User ? User->GetPlayerState() : nullptr;
    return State ? State->GetPlayerName() : FString();
}

void UTownNameSubsystem::Restore(ATownCharacterBase& Player,const FString& Saved)
{
    auto* Card=Player.FindComponentByClass<UTownCardComponent>();
    if (!Card) return;
    auto Next=Card->Get();
    Next.Name=Clean(Saved);
    Card->Write(Next);
    if (Player.HasAuthority() && Player.GetPlayerState()) Accept(*Player.GetPlayerState(),Card->Get().Name,true);
}

bool UTownNameSubsystem::Choose(ATownCharacterBase& Player,const FString& Typed)
{
    const FString Name=Clean(Typed);
    if (Name.IsEmpty() || !Player.IsLocallyControlled() || !Player.FindComponentByClass<UTownCardComponent>()) return false;
    Restore(Player,Name);
    Introduce(Player);
    GetWorld()->GetSubsystem<UTownOrchardSaveSubsystem>()->Schedule();
    return true;
}

void UTownNameSubsystem::Introduce(ATownCharacterBase& Player) const
{
    auto* Card=Player.FindComponentByClass<UTownCardComponent>();
    if (Card && Player.GetLocalRole()==ROLE_AutonomousProxy) Card->ServerShow(Card->Get());
}

void UTownNameSubsystem::Welcome(APlayerController& Player)
{
    if (!Player.PlayerState) return;
    const bool bHost=Player.IsLocalController();
    Accept(*Player.PlayerState,{},bHost);
    if (bHost) return;
    // A game that never shows a card is announced all the same.
    FTimerHandle Late;
    GetWorld()->GetTimerManager().SetTimer(Late,FTimerDelegate::CreateWeakLambda(this,
        [this,State=TWeakObjectPtr<const APlayerState>(Player.PlayerState)]{ Announce(State.Get()); }),8.f,false);
}

void UTownNameSubsystem::Accept(APlayerState& State,const FString& Wish,bool bHost) const
{
    TSet<FString> Used;
    for (const APlayerState* Other : GetWorld()->GetGameState()->PlayerArray)
        if (Other && Other!=&State) Used.Add(NameKey(Other->GetPlayerName()));
    FString Name=!Wish.IsEmpty() ? Wish : bHost ? FString(TEXT("방장")) : FString(TEXT("손님 1"));
    for (int32 Number=2;Used.Contains(NameKey(Name));++Number)
        Name=FString::Printf(TEXT("%s %d"),!Wish.IsEmpty() ? *Wish : bHost ? TEXT("방장") : TEXT("손님"),Number);
    if (State.GetPlayerName()==Name) return;
    State.SetPlayerName(Name);
    State.ForceNetUpdate();
}

void UTownNameSubsystem::OnShown(ATownCharacterBase& User,const FTownCard& Card)
{
    if (!User.IsRemoteGuest() || !User.GetPlayerState()) return;
    for (auto It=Shown.CreateIterator();It;++It) if (!It->Key.IsValid()) It.RemoveCurrent();
    auto& Last=Shown.FindOrAdd(&User);
    Last.Wish={Clean(Card.Name),Card.Style};
    if (Last.bDue) return;
    const double Wait=Last.Next-GetWorld()->GetTimeSeconds();
    if (Wait<=0) { Take(User); return; }
    Last.bDue=true;
    FTimerHandle Due;
    GetWorld()->GetTimerManager().SetTimer(Due,FTimerDelegate::CreateWeakLambda(&User,[this,&User]{ Take(User); }),float(Wait),false);
}

void UTownNameSubsystem::Take(ATownCharacterBase& User)
{
    auto* Last=Shown.Find(&User);
    if (!Last || !User.GetPlayerState()) return;
    Last->bDue=false;
    Last->Next=GetWorld()->GetTimeSeconds()+CardPause;
    Accept(*User.GetPlayerState(),Last->Wish.Name,false);
    GetWorld()->GetSubsystem<UTownStyleSubsystem>()->Accept(User,Last->Wish.Style);
    Announce(User.GetPlayerState());
}

void UTownNameSubsystem::Announce(const APlayerState* State)
{
    if (!State || Known.Contains(State)) return;
    Known.Add(State);
    TellOthers(Cast<ATownCharacterBase>(State->GetPawn()),FText::Format(LOCTEXT("Came","{0} 님이 놀러 왔어요!"),FText::FromString(State->GetPlayerName())));
}

void UTownNameSubsystem::Farewell(const AController& Player)
{
    const APlayerState* State=Player.PlayerState;
    if (!State || !Known.Remove(State) || GetWorld()->bIsTearingDown || GetWorld()->GetSubsystem<UTownGuestSubsystem>()->IsClosing()) return;
    TellOthers(Player.GetPawn<ATownCharacterBase>(),FText::Format(LOCTEXT("Went","{0} 님이 돌아갔어요."),FText::FromString(State->GetPlayerName())));
}

void UTownNameSubsystem::TellOthers(const ATownCharacterBase* About,const FText& Message) const
{
    for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
        if (const auto* User=It->IsValid() ? (*It)->GetPawn<ATownCharacterBase>() : nullptr; User && User!=About) User->Tell(Message,TEXT("Chat"));
}
#undef LOCTEXT_NAMESPACE
