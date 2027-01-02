#include "Player/Customization/TownStyleDesk.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Engine/LocalPlayer.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Player/Customization/TownStyleCatalog.h"
#include "Player/Customization/TownStyleStage.h"
#include "Player/Customization/TownStyleSubsystem.h"
#include "Player/Input/TownController.h"
#include "Town/Housing/TownRoomCamera.h"
#include "Town/Save/TownOrchardSave.h"
#include "Town/Session/TownNameSubsystem.h"

#define LOCTEXT_NAMESPACE "TownStyleDesk"

TConstArrayView<FTownStyleTab> UTownStyleDesk::Tabs()
{
    using EKind=ETownStyleKind;
    static const FTownStyleTab All[]={
        {LOCTEXT("Face","얼굴"),EKind::Face,{EKind::Skin},1.f},
        {LOCTEXT("Hair","머리"),EKind::Hair,{EKind::HairColor},.9f},
        {LOCTEXT("Eyes","눈"),EKind::Eyes,{EKind::EyeColor},1.f},
        // Brows follow the hair and the mouth follows the skin.
        {LOCTEXT("Brows","눈썹"),EKind::Brows,{},1.f},
        {LOCTEXT("Nose","코"),EKind::Nose,{},1.f},
        {LOCTEXT("Mouth","입"),EKind::Mouth,{},1.f},
        {LOCTEXT("Blush","볼"),EKind::Blush,{EKind::BlushColor},1.f}};
    return All;
}

bool UTownStyleDesk::Offers(ETownStyleKind Kind)
{
    return Tabs().ContainsByPredicate([Kind](const FTownStyleTab& Each){ return Each.Shape==Kind || Each.Colors.Contains(Kind); });
}

void UTownStyleDesk::Deinitialize()
{
    Close();
    Super::Deinitialize();
}

bool UTownStyleDesk::Open(ATownController* PC,bool bWelcome)
{
    auto* User=PC ? PC->GetPawn<ATownCharacterBase>() : nullptr;
    if (IsOpen() || !User || PC->GetLocalPlayer()!=GetLocalPlayer()) return false;
    auto* World=PC->GetWorld();
    PC->LeaveVisit();
    if (World->GetSubsystem<UTownInteractionSubsystem>()->ActivePoint(User))
    {
        World->GetSubsystem<UTownFeedback>()->Notify(LOCTEXT("Busy","하던 일을 마치고 열어 주세요."),TEXT("Full"));
        return false;
    }
    PC->PutAway();
    auto* Built=ATownStyleStage::Build(*User);
    if (!Built) return false;
    Holder=PC;
    Player=User;
    Platform=Built;
    ReturnView=PC->GetViewTarget();
    bFirst=bWelcome;
    bHatOn=false;
    Turn=0;
    Held.Reset();
    Wish=UTownStyleSubsystem::Chosen(User);
    for (int32 I=0;I<int32(ETownStyleKind::Count);++I) Reveal(ETownStyleKind(I));
    User->ConsumeMovementInputVector();
    User->GetCharacterMovement()->StopMovementImmediately();
    bJump=true;
    Select(0);
    Update(0);
    PC->SetViewTarget(Built->Camera());
    World->GetSubsystem<UTownFeedback>()->Play(TEXT("Bag"),1.15f);
    return true;
}

bool UTownStyleDesk::IsDue(const ATownController& PC) const
{
    auto* User=PC.GetPawn<ATownCharacterBase>();
    const auto* World=PC.GetWorld();
    const auto* Saves=World->GetSubsystem<UTownOrchardSaveSubsystem>();
    // The clothes of a new island are no choice.
    const auto Look=UTownStyleSubsystem::Chosen(User);
    for (int32 I=0;I<int32(ETownStyleKind::Count);++I) if (Offers(ETownStyleKind(I)) && !Look.At(ETownStyleKind(I)).IsNone()) return false;
    return User && !IsOpen() && Greeted!=World && Saves->IsKeeping() && Saves->IsNewIsland() &&
        !UTownNameSubsystem::Chosen(User).IsEmpty() && HasChoice(*User) &&
        !World->GetSubsystem<UTownInteractionSubsystem>()->ActivePoint(User);
}

bool UTownStyleDesk::Welcome(ATownController* PC)
{
    if (!IsDue(*PC)) return false;
    Greeted=PC->GetWorld();
    return Open(PC,true);
}

void UTownStyleDesk::Close()
{
    if (auto* PC=Holder.Get(); PC && Platform.IsValid() && PC->GetViewTarget()==Platform->Camera())
        PC->SetViewTarget(ReturnView.IsValid() ? ReturnView.Get() : PC->GetPawn());
    if (Platform.IsValid()) Platform->Destroy();
    Holder.Reset();
    Player.Reset();
    Platform.Reset();
    ReturnView.Reset();
    Held.Reset();
    Film.Reset();
    Taken.Reset();
    Waiting.Reset();
    Wish={};
}

bool UTownStyleDesk::IsChanged() const
{
    return Player.IsValid() && !(TownStyles::Clean(Wish)==TownStyles::Clean(UTownStyleSubsystem::Chosen(Player.Get())));
}

TArray<int32> UTownStyleDesk::Lines(ETownStyleKind Kind) const
{
    TArray<int32> Result;
    const auto List=TownStyles::Options();
    for (int32 I=0;I<List.Num();++I) if (List[I].Kind==Kind) Result.Add(I);
    return Result;
}

int32 UTownStyleDesk::Sheets(ETownStyleKind Kind) const
{
    return FMath::Max(1,FMath::DivideAndRoundUp(Lines(Kind).Num(),Kind<ETownStyleKind::Skin ? Shapes : Colors));
}

int32 UTownStyleDesk::Sheet(ETownStyleKind Kind) const
{
    return FMath::Clamp(Leaf[int32(Kind)],0,Sheets(Kind)-1);
}

TArray<int32> UTownStyleDesk::Shown(ETownStyleKind Kind) const
{
    const auto All=Lines(Kind);
    const int32 Each=Kind<ETownStyleKind::Skin ? Shapes : Colors,First=Sheet(Kind)*Each;
    return TArray<int32>(All.GetData()+First,FMath::Min(Each,All.Num()-First));
}

bool UTownStyleDesk::IsWorn(const FTownStyleOption& Option) const
{
    return &TownStyles::Worn(Wish,Option.Kind)==&Option;
}

bool UTownStyleDesk::IsLocked(const FTownStyleOption& Option) const
{
    return Player.IsValid() && !Player->GetWorld()->GetSubsystem<UTownStyleSubsystem>()->MayWear(*Player,Option);
}

bool UTownStyleDesk::HasChoice(const ATownCharacterBase& User) const
{
    const auto* Styles=User.GetWorld()->GetSubsystem<UTownStyleSubsystem>();
    int32 Free[int32(ETownStyleKind::Count)]={};
    for (const auto& Option : TownStyles::Options())
        if (Offers(Option.Kind) && Styles->MayWear(User,Option) && ++Free[int32(Option.Kind)]>1) return true;
    return false;
}

bool UTownStyleDesk::IsHatOff() const { return Tab().Shape==ETownStyleKind::Hair && !bHatOn && bBareHair; }

FTownDress UTownStyleDesk::Dressed(const FTownStyle& Style) const
{
    return TownStyles::Dress(Style,IsHatOff());
}

UTextureRenderTarget2D* UTownStyleDesk::Picture(int32 Line) const
{
    const int32 Frame=Taken.Find(Line);
    return Film.IsValidIndex(Frame) ? Film[Frame].Get() : nullptr;
}

void UTownStyleDesk::Refresh()
{
    if (!Platform.IsValid()) return;
    // Without parts the original model is shown, and that is one piece with its hat.
    bBareHair=Tab().Shape==ETownStyleKind::Hair && !TownStyles::Worn(Wish,ETownStyleKind::Hat).Art.IsEmpty() &&
        !TownStyles::Dress(Wish,true).Pieces.IsEmpty();
    Platform->Star()->Wear(Dressed(Wish));
    // Pictures of the same lines stay until there is a newer one.
    Waiting=Shown(Tab().Shape);
    bAgain=true;
    Patience=1.f;
    for (int32& Line : Taken) if (!Waiting.Contains(Line)) Line=INDEX_NONE;
}

// One picture in each frame, so that opening a tab never stops the game.
void UTownStyleDesk::Develop(float Seconds)
{
    if (!FApp::CanEverRender()) return;
    if (Waiting.IsEmpty())
    {
        if (!bAgain || (Patience-=Seconds)>0) return;
        bAgain=false;
        Waiting=Shown(Tab().Shape);
    }
    const int32 Line=Waiting[0];
    Waiting.RemoveAt(0);
    const auto List=TownStyles::Options();
    if (!List.IsValidIndex(Line)) return;
    int32 Frame=Taken.Find(Line);
    if (Frame==INDEX_NONE) Frame=Taken.Find(INDEX_NONE);
    if (Frame==INDEX_NONE)
    {
        auto* Fresh=NewObject<UTextureRenderTarget2D>(this);
        Fresh->RenderTargetFormat=RTF_RGBA8;
        Fresh->InitAutoFormat(288,184);
        Frame=Film.Add(Fresh);
        Taken.Add(INDEX_NONE);
    }
    auto Look=Wish;
    Look.At(List[Line].Kind)=List[Line].Id;
    Platform->Photograph(Dressed(Look),Tab().Close>.5f,Film[Frame]);
    Taken[Frame]=Line;
}

void UTownStyleDesk::Reveal(ETownStyleKind Kind)
{
    const int32 Place=Lines(Kind).IndexOfByPredicate([&](int32 Line){ return IsWorn(TownStyles::Options()[Line]); });
    Leaf[int32(Kind)]=FMath::Max(0,Place)/(Kind<ETownStyleKind::Skin ? Shapes : Colors);
}

void UTownStyleDesk::Select(int32 Index)
{
    Chapter=Index;
    // What is being chosen is seen from the front, and hair without a hat.
    Turn=0;
    bHatOn=false;
    Refresh();
}

void UTownStyleDesk::Pick(int32 Line)
{
    const auto List=TownStyles::Options();
    auto* Feedback=Player->GetWorld()->GetSubsystem<UTownFeedback>();
    if (!List.IsValidIndex(Line) || (List[Line].Kind!=Tab().Shape && !Tab().Colors.Contains(List[Line].Kind))) return;
    if (IsLocked(List[Line]))
    {
        Feedback->Notify(LOCTEXT("Sold","옷가게에서 살 수 있어요."),TEXT("Full"));
        return;
    }
    Wish.At(List[Line].Kind)=List[Line].Id;
    Feedback->Play(TEXT("Sort"));
    Refresh();
}

void UTownStyleDesk::Flip(ETownStyleKind Kind,int32 Direction)
{
    Leaf[int32(Kind)]=(Sheet(Kind)+Sheets(Kind)+Direction)%Sheets(Kind);
    if (Kind==Tab().Shape) Refresh();
}

void UTownStyleDesk::Shuffle()
{
    const auto List=TownStyles::Options();
    for (int32 I=0;I<int32(ETownStyleKind::Count);++I)
    {
        const auto Kind=ETownStyleKind(I);
        if (!Offers(Kind)) continue;
        auto Free=Lines(Kind);
        Free.RemoveAll([&](int32 Line){ return IsLocked(List[Line]); });
        if (!Free.IsEmpty()) Wish.At(Kind)=List[Free[FMath::RandHelper(Free.Num())]].Id;
        Reveal(Kind);
    }
    Refresh();
}

void UTownStyleDesk::Save()
{
    auto* World=Player->GetWorld();
    auto* Feedback=World->GetSubsystem<UTownFeedback>();
    if (!IsChanged()) { Close(); return; }
    if (!World->GetSubsystem<UTownStyleSubsystem>()->Choose(*Player,TownStyles::Clean(Wish)))
    {
        Feedback->Notify(LOCTEXT("NotYours","아직 가지고 있지 않은 것이 있어요."),TEXT("Full"));
        return;
    }
    Close();
    Feedback->Notify(LOCTEXT("Saved","이 모습으로 지낼게요!"),TEXT("Catch"));
}

void UTownStyleDesk::Click(FName Button)
{
    if (!Player.IsValid() || !Platform.IsValid()) return;
    const int32 Index=Button.GetNumber()-1;
    const auto Is=[&](const TCHAR* Name){ return Button.GetComparisonIndex()==FName(Name).GetComparisonIndex(); };
    auto* Feedback=Player->GetWorld()->GetSubsystem<UTownFeedback>();
    if (Button==TEXT("StyleSave")) Save();
    else if (Button==TEXT("StyleCancel")) Close();
    else if (Button==TEXT("StylePlain") || Button==TEXT("StyleRandom"))
    {
        if (Button==TEXT("StyleRandom")) Shuffle();
        else
        {
            for (int32 I=0;I<int32(ETownStyleKind::Count);++I)
            {
                const auto Kind=ETownStyleKind(I);
                if (Offers(Kind)) Wish.At(Kind)=NAME_None;
                Reveal(Kind);
            }
            Refresh();
        }
        Feedback->Play(TEXT("Sort"));
    }
    else if (Button==TEXT("StyleHat")) { bHatOn=!bHatOn; Refresh(); Feedback->Play(TEXT("Sort")); }
    else if (Button==TEXT("StyleLeft")) Turn-=45;
    else if (Button==TEXT("StyleRight")) Turn+=45;
    else if (Is(TEXT("StyleTab")) && Tabs().IsValidIndex(Index)) { Select(Index); Feedback->Play(TEXT("Bag")); }
    else if (Is(TEXT("StylePick"))) Pick(Index);
    else if ((Is(TEXT("StylePrev")) || Is(TEXT("StyleNext"))) && Index>=0 && Index<int32(ETownStyleKind::Count))
        Flip(ETownStyleKind(Index),Is(TEXT("StyleNext")) ? 1 : -1);
}

void UTownStyleDesk::Scroll(int32 Direction)
{
    if (!IsOpen()) return;
    FVector2D Pixel;
    int32 Width,Height;
    Holder->GetViewportSize(Width,Height);
    const float Unit=FMath::Min(Width/1280.f,Height/720.f);
    if (Holder->PointerPosition(Pixel) && Pixel.X>Width-Panel*Unit) Flip(Tab().Shape,Direction);
    else Turn+=20*Direction;
}

void UTownStyleDesk::Grab(const FVector2D& Pixel) { if (IsOpen()) Held=Pixel; }

void UTownStyleDesk::Update(float Seconds)
{
    if (!Holder.IsValid()) return;
    auto* User=Player.Get();
    if (!User || Holder->GetPawn()!=User || !Platform.IsValid() || !IsValid(Platform->Star()) || !IsValid(Platform->Camera()))
    {
        Close();
        return;
    }
    int32 Width=0,Height=0;
    Holder->GetViewportSize(Width,Height);
    if (Width<=0 || Height<=0) { Width=1280; Height=720; }
    const float Unit=FMath::Min(Width/1280.f,Height/720.f);
    FVector2D Pixel;
    if (Held.IsSet() && Holder->PointerPosition(Pixel))
    {
        Turn-=(Pixel.X-Held->X)/Unit*.6f;
        Held=Pixel;
    }
    // In the middle of the room beside the panel.
    Platform->Frame(Tab().Close,-Panel*Unit/Width,float(Width)/Height,Turn,Seconds,bJump);
    bJump=false;
    Develop(Seconds);
}
#undef LOCTEXT_NAMESPACE
