#include "Player/UI/TownHUD.h"
#include "Player/Phone/TownPhoneView.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "Player/Input/TownController.h"
#include "Business/Cafe/TownCafeMenu.h"
#include "Business/Startup/TownBusinessSubsystem.h"
#include "Business/Startup/TownTrades.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "AbilitySystemComponent.h"
#include "Core/GAS/TownRestAbility.h"
#include "Core/GAS/TownFieldAbility.h"
#include "Town/Harvest/TownGardenSubsystem.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "NPC/Personality/TownResidentData.h"
#include "NPC/Schedule/TownRoutineComponent.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Player/Friendship/TownFriendshipComponent.h"
#include "Town/Rest/TownRestSubsystem.h"
#include "Town/Session/TownSessionSubsystem.h"
#include "Town/Session/TownVisitSubsystem.h"
#include "Engine/World.h"
#include "ShaderPipelineCache.h"

#include "Player/UI/TownCanvas.h"
#include "Player/UI/TownNameField.h"
#include "Engine/LocalPlayer.h"
#include "Town/Decoration/TownDecorationSubsystem.h"

using namespace TownUI;

UTexture2D* ATownHUD::BagIcon(FName Item) const
{
    return Icons.FindRef(TownItems::IsFossil(Item) ? FName(TEXT("Fossil")) : Item);
}

void ATownHUD::BeginPlay()
{
    Super::BeginPlay();
    bLoading = GetWorld()->WorldType==EWorldType::Game && FApp::CanEverRender();
    auto AddIcon=[this](FName Id,FName Art)
    {
        const FString Asset = FString::Printf(TEXT("/Game/SubProject/Player/UI/Icons/T_%s.T_%s"),
            *Art.ToString(),*Art.ToString());
        Icons.Add(Id,LoadObject<UTexture2D>(nullptr,*Asset));
    };
    for (const auto& Spec : TownItems::Catalog()) AddIcon(Spec.Id,Spec.Art);
    AddIcon(TEXT("Fossil"),TEXT("Fossil"));
    for (const auto& Drink : TownCafe::Menu()) AddIcon(TownCafe::Art(Drink.Mix),TownCafe::Art(Drink.Mix));
    for (const auto& Trade : TownTrades::All())
        for (const auto& Good : Trade.Goods) if (!Icons.Contains(Good.Icon)) AddIcon(Good.Icon,Good.Icon);
    for (const FName Art : {TEXT("DrinkOdd"),TEXT("CafeMug"),TEXT("CafeGlass"),TEXT("CafeCoffee"),TEXT("CafeTea"),
        TEXT("CafeApple"),TEXT("CafeMilk"),TEXT("CafeHoney"),TEXT("CafePetal")}) AddIcon(Art,Art);
    for (int32 I=0;I<int32(ETownPhoneApp::Count);++I)
    {
        // Some apps are drawn by hand.
        if (const FName Art=UTownPhoneView::AppArt(ETownPhoneApp(I));!Art.IsNone()) AddIcon(Art,Art);
    }
    for (auto Type : {ETownPath::Earth,ETownPath::Stone,ETownPath::Deck})
        AddIcon(TownDecoration::PathArt(Type),TownDecoration::PathArt(Type));
}

void ATownHUD::DrawArrival(ATownController* PC, bool bWaiting)
{
    // On the first packaged launch, scene proxies can still be waiting for their graphics pipelines.
    const double Time=GetWorld()->GetRealTimeSeconds();
    if (FShaderPipelineCache::NumPrecompilesRemaining()>0) ReadySince=-1;
    else if (ReadySince<0) ReadySince=Time;
    if (!bWaiting && ((ReadySince>=0 && Time-ReadySince>.25) || Time>25))
    {
        bLoading=false;
        return;
    }
    FBagCanvas UI(*this,Canvas,PC);
    const float X=UI.Width*.5f,Y=UI.Height*.5f;
    DrawRect(Cream,0,0,Canvas->SizeX,Canvas->SizeY);
    UI.Box(X-76,Y-134,152,152,76,Mint);
    UI.Icon(Icons.FindRef(TownItems::Apple),X,Y-57+4*FMath::Sin(5*Time),108);
    UI.Text(bWaiting ? TEXT("친구 섬으로 가는 중") : TEXT("사과마을로 가는 중"),X,Y+62,29,Ink);
    for (int32 i=-1;i<=1;++i)
    {
        const float Lift=FMath::Max(0.f,float(FMath::Sin(6*Time-i*1.2)));
        UI.Box(X+22*i-5,Y+110-6*Lift,10,10,5,Lift>.6f?Honey:Teal);
    }
}

void ATownHUD::DrawBag(ATownController* PC, UTownInventoryComponent* Bag)
{
    FBagCanvas UI(*this,Canvas,PC);
    const float X=(UI.Width-840)*.5f, Y=(UI.Height-500)*.5f;
    DrawRect(FLinearColor(.018f,.039f,.047f,.42f),0,0,Canvas->SizeX,Canvas->SizeY);
    UI.Box(X-3,Y+7,846,503,42,Ink);
    UI.Box(X,Y,840,500,40,Cream);
    UI.Text(TEXT("소지품"),X+88,Y+49,36,Ink);
    UI.Box(X+165,Y+30,94,38,19,Mint);
    UI.Text(FString::Printf(TEXT("%d / %d"),Bag->OccupiedSlots(),Bag->Capacity),X+212,Y+49,22,Teal);
    const auto* Layout=GetWorld()->GetSubsystem<UTownDecorationSubsystem>();
    const bool bCanEdit=Layout->IsAvailable();
    const bool bBusy=GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->ActivePoint(PC->GetPawn<ATownCharacterBase>())!=nullptr;
    UI.Button(TEXT("Sort"),TEXT("정리하기"),X+569,Y+28,120,42,Pale);
    UI.Button(TEXT("Bag"),TEXT("I   닫기"),X+700,Y+28,108,42,Teal);
    for (int32 i=0; i<Bag->Capacity; ++i)
    {
        const float L=X+32+(i%5)*90, T=Y+94+(i/5)*90;
        const auto Slot=Bag->GetSlot(i);
        const bool bSelected=PC->SelectedSlot==i;
        const bool bHover=UI.Hover(L,T,82,82);
        UI.Box(L,T,82,82,24,bHover ? Honey : bSelected ? Teal : Pale);
        if (bHover || bSelected) UI.Box(L+4,T+4,74,74,21,bSelected ? Mint : Cream);
        UI.Hit(FName(TEXT("Slot"),i+1),L,T,82,82);
        if (Slot.IsEmpty()) continue;
        UI.Icon(BagIcon(Slot.Item),L+41,T+39,65);
        if (Slot.Item==TownItems::Rod)
        {
            if (PC->HasRod())
            {
                UI.Box(L+4,T+54,48,24,12,Teal);
                UI.Text(TEXT("장착"),L+28,T+66,16,Cream);
            }
        }
        else
        {
            UI.Box(L+46,T+54,32,24,12,Ink);
            UI.Text(FString::FromInt(Slot.Quantity),L+62,T+66,17,Cream);
        }
    }
    UI.Text(PC->bMovingStack ? TEXT("옮길 칸을 클릭하세요") : TEXT("아이템을 클릭하면 자세히 볼 수 있어요"),X+253,Y+466,18,Teal);
    UI.Box(X+498,Y+94,310,380,28,Pale);
    const auto Selected=Bag->GetSlot(PC->SelectedSlot);
    const auto* Spec=TownItems::Find(Selected.Item);
    if (!Spec)
    {
        UI.Text(TEXT("빈칸"),X+653,Y+275,26,Ink);
        return;
    }
    const bool bTool=Selected.Item==TownItems::Rod;
    UI.Box(X+589,Y+113,128,128,64,Cream);
    UI.Icon(BagIcon(Selected.Item),X+653,Y+177,112);
    UI.Text(Spec->Name.ToString(),X+653,Y+267,29,Ink);
    UI.Text(Spec->Description.ToString(),X+653,Y+305,18,Ink,278);
    UI.Text(FString::Printf(TEXT("보유 수량  %d"),Bag->Count(Selected.Item)),X+653,Y+338,19,Teal);
    if (Spec->IsFurniture() && (!bCanEdit || bBusy))
        UI.Text(!bCanEdit ? TEXT("지금은 배치할 수 없어요") : TEXT("대화나 낚시를 먼저 마쳐 주세요"),X+653,Y+386,18,Teal,268);
    else
    {
        const FString Caption=Spec->IsFurniture() ? FString::Printf(TEXT("배치하기   %d × %d"),Spec->Footprint.X,Spec->Footprint.Y)
            : bTool ? (PC->HasRod() ? TEXT("장착 해제") : TEXT("장착하기")) : TEXT("한 개 내려놓기");
        UI.Button(TEXT("Action"),Caption,X+527,Y+362,252,47,Teal);
    }
    UI.Button(TEXT("Move"),PC->bMovingStack ? TEXT("옮기기 취소") : TEXT("자리 옮기기"),X+527,Y+419,252,39,Cream);
}

void ATownHUD::DrawSpeech(ATownController* PC,ATownCharacterBase* User,const UTownInteractionPoint& Point,float PromptY)
{
    FBagCanvas UI(*this,Canvas,PC);
    const float X=UI.Width*.5f;
    UI.Box(X-310,PromptY-144,620,106,34,Cream);
    UI.Box(X-277,PromptY-165,114,37,18,Teal);
    UI.Text(Point.DisplayName.ToString(),X-220,PromptY-147,20,Cream,96);
    const auto* Resident=Cast<ATownNPCCharacter>(Point.GetOwner());
    const auto* Bond=User->FindComponentByClass<UTownFriendshipComponent>();
    if (Resident && Resident->Resident && Bond)
    {
        const FName Id=Resident->Resident->Id;
        UI.Box(X-154,PromptY-165,178,37,18,Mint);
        UI.Text(UTownFriendshipComponent::TierName(Bond->Tier(Id)).ToString(),X-109,PromptY-147,18,Teal,76);
        UI.Box(X-62,PromptY-151,74,10,5,Cream);
        const float Fill=74*Bond->Progress(Id);
        if (Fill>=10) UI.Box(X-62,PromptY-151,Fill,10,5,Honey);
    }
    // Two balanced lines keep long sentences at the same size as short ones.
    const FString Words=Point.Dialogue.ToString();
    int32 Cut=INDEX_NONE;
    if (Words.Len()>24)
        for (int32 I=0;I<Words.Len();++I)
        {
            // Prefer the end of a sentence or clause over the exact middle.
            const auto Cost=[&](int32 At)
            {
                const bool bPause=At>0 && FString(TEXT(".,!?…")).Contains(Words.Mid(At-1,1));
                return FMath::Abs(At-Words.Len()/2)-(bPause ? 7 : 0);
            };
            if (Words[I]==TEXT(' ') && (Cut==INDEX_NONE || Cost(I)<Cost(Cut))) Cut=I;
        }
    if (Cut==INDEX_NONE) UI.Text(Words,X,PromptY-88,25,Ink,560);
    else
    {
        UI.Text(Words.Left(Cut),X,PromptY-103,24,Ink,560);
        UI.Text(Words.Mid(Cut+1),X,PromptY-71,24,Ink,560);
    }
}

void ATownHUD::DrawSleep(ATownController* PC,ATownCharacterBase* User)
{
    FBagCanvas UI(*this,Canvas,PC);
    const auto* Clock=GetWorld()->GetSubsystem<UTownClockSubsystem>();
    const float X=UI.Width*.5f-330,Y=UI.Height*.5f-92;
    UI.Box(X-3,Y+6,666,184,38,Ink);
    UI.Box(X,Y,660,180,36,Cream);
    UI.Text(TEXT("언제 일어날까요?"),X+330,Y+45,29,Ink);
    for (int32 I=0;I<4;++I)
    {
        const auto Phase=ETownPhase(I);
        // A new day starts in the morning, so only choices beyond the next morning are tomorrow.
        const bool bTomorrow=Clock->SecondsUntil(Phase)>=Clock->SecondsUntil(ETownPhase::Morning);
        const float L=X+27+I*154;
        UI.Button(FName(TEXT("Wake"),I+1),UTownClockSubsystem::PhaseName(Phase).ToString(),L,Y+80,144,48,I==0 ? Teal : Mint);
        UI.Text(bTomorrow ? TEXT("다음 날") : TEXT("오늘"),L+72,Y+149,18,Teal);
    }
}

// In bed while others are still up.
void ATownHUD::DrawWaiting(ATownController* PC,float PromptY)
{
    FBagCanvas UI(*this,Canvas,PC);
    const auto* Rest=GetWorld()->GetSubsystem<UTownRestSubsystem>();
    const int32 All=Rest->People(),Down=Rest->InBed();
    const float X=UI.Width*.5f-210,Y=PromptY-150;
    UI.Box(X-3,Y+5,426,110,34,Ink);
    UI.Box(X,Y,420,106,32,Cream);
    for (int32 I=0;I<All;++I) UI.Box(X+210+(I-.5f*(All-1))*34-11,Y+14,22,22,11,I<Down ? Teal : Mist);
    UI.Text(FString::Printf(TEXT("%d명 중 %d명이 누웠어요"),All,Down),X+210,Y+54,23,Ink,380);
    UI.Text(Down>=All ? TEXT("모두 잘 자요!") : TEXT("모두 누우면 다음 날 아침이 와요"),X+210,Y+84,17,Teal,380);
}

void ATownHUD::DrawBubbles(ATownController* PC,ATownCharacterBase* User)
{
    FBagCanvas UI(*this,Canvas,PC);
    const auto* Active=GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->ActivePoint(User);
    // Words go above a name.
    TArray<FBox2D> Taken=DrawNames(PC,User);
    for (const auto* Resident : GetWorld()->GetSubsystem<UTownNeighborSubsystem>()->Residents())
    {
        if (Resident->IsHidden() || (Active && Active->GetOwner()==Resident) ||
            FVector::Dist2D(Resident->GetActorLocation(),User->GetActorLocation())>1400.) continue;
        FString Words=Resident->Routine->Bubble(GetWorld()->GetTimeSeconds()).ToString();
        if (Words.IsEmpty() && Resident->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Asleep))
            Words=FMath::Fmod(GetWorld()->GetTimeSeconds(),2.4)<1.2 ? TEXT("쿨…") : TEXT("쿨쿨…");
        FVector2D Screen;
        if (Words.IsEmpty() || !PC->ProjectWorldLocationToScreen(Resident->GetActorLocation()+FVector(0,0,
            Resident->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Lying) ? 40 : 95),Screen,true)) continue;
        const float Width=FMath::Max(64.f,Words.Len()*17.f+26.f);
        const float X=Screen.X/UI.S;
        float Y=Screen.Y/UI.S-20;
        // Neighbours side by side speak one above the other.
        const auto Room=[&]{ return FBox2D(FVector2D(X-Width*.5f-4,Y-20),FVector2D(X+Width*.5f+4,Y+20)); };
        for (int32 I=0;I<Taken.Num();++I)
            if (Taken[I].Intersect(Room())) { Y=Taken[I].Min.Y-22; I=-1; }
        Taken.Add(Room());
        UI.Box(X-Width*.5f,Y-18,Width,36,17,Cream);
        UI.Text(Words,X,Y,18,Ink,Width-20);
    }
}

void ATownHUD::DrawMessage(ATownController* PC)
{
    FBagCanvas UI(*this,Canvas,PC);
    const float W=UI.Width;
    auto* Feedback=GetWorld()->GetSubsystem<UTownFeedback>();
    const FText Message=Feedback->Message();
    if (!Message.IsEmpty())
    {
        const float Width=Message.ToString().Len()>13 ? 456 : 240;
        UI.Box(W*.5f-Width*.5f,34,Width,63,31,Cream);
        auto* Icon=BagIcon(Feedback->Icon());
        if (Icon) UI.Icon(Icon,W*.5f-Width*.5f+42,65,52);
        UI.Text(Message.ToString(),W*.5f+(Icon?24:0),65,24,Ink,Width-(Icon?90:34));
    }
}

void ATownHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* PC = Cast<ATownController>(PlayerOwner);
    auto* User = PC ? PC->GetPawn<ATownCharacterBase>() : nullptr;
    if (!PC || !Canvas || !Canvas->SizeX || !Canvas->SizeY) return;
    if (GetWorld()->GetSubsystem<UTownVisitSubsystem>()->IsArriving())
    {
        DrawArrival(PC,true);
        return;
    }
    if (!User) return;
    if (auto* Player=PC->GetLocalPlayer()) Player->GetSubsystem<UTownNameField>()->Sweep();
    if (bLoading)
    {
        DrawArrival(PC);
        if (bLoading) return;
    }
    if (const FText Notice=GetGameInstance()->GetSubsystem<UTownSessionSubsystem>()->TakeNotice(); !Notice.IsEmpty())
        GetWorld()->GetSubsystem<UTownFeedback>()->Notify(Notice,TEXT("Full"));
    if (PC->IsNaming())
    {
        DrawNaming(PC);
        DrawMessage(PC);
        return;
    }
    if (PC->IsStyling())
    {
        DrawStyling(PC);
        return;
    }
    if (PC->IsReadingCatalog())
    {
        DrawCatalog(PC,User);
        return;
    }
    if (PC->IsOnPhone())
    {
        DrawPhone(PC,User);
        return;
    }
    if (PC->IsDecorating())
    {
        DrawDecoration(PC,User->Inventory);
        return;
    }
    if (PC->bBagOpen)
    {
        DrawBag(PC,User->Inventory);
        return;
    }
    if (DrawVisit(PC,User))
    {
        DrawMessage(PC);
        return;
    }
    FBagCanvas UI(*this,Canvas,PC);
    const float W=UI.Width,H=UI.Height;
    const auto* Rooms=GetWorld()->GetSubsystem<UTownRoomSubsystem>();
    auto* Rest=GetWorld()->GetSubsystem<UTownRestSubsystem>();
    if (Rooms->IsChangingRooms() || Rest->IsAsleep()) return;
    if (Rooms->CurrentAddress()!=TEXT("Preview"))
    {
        UI.Box(W-256,28,226,46,23,Cream);
        UI.Text(GetWorld()->GetSubsystem<UTownClockSubsystem>()->Label().ToString(),W-143,51,21,Ink,200);
        if (const auto* Wallet=User->FindComponentByClass<UTownWalletComponent>())
            UI.Coins(UTownWalletComponent::Format(Wallet->Balance()).ToString(),W-188,82,158);
    }
    if (!PC->bBagOpen && !Rest->IsChoosing(User)) DrawBubbles(PC,User);
    const bool bIndoors = !Rooms->CurrentAddress().IsNone();
    if (bIndoors)
    {
        UI.Box(30,28,216,46,23,Cream);
        UI.Text(Rooms->RoomTitle().ToString(),138,51,21,Ink,188);
    }
    DrawOwner(PC,User);
    DrawPhoneKey(PC,30,H-94);
    if (PC->HasRod())
    {
        UI.Box(92,H-78,46,46,23,Mint);
        UI.Icon(Icons.FindRef(TownItems::Rod),115,H-55,40);
    }
    auto* Manager = GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    const FText Prompt = Rest->IsWaiting(User) ? NSLOCTEXT("Town","UpAgain","일어나기") : Manager->GetPrompt(User);
    const auto* Active = Manager->ActivePoint(User);
    if (!Active && !bIndoors && !PC->bBagOpen)
    {
        const auto* ASC=User->GetAbilitySystemComponent();
        const int32 Tool=TownFieldTools::Equipped(*ASC);
        if (ASC->HasMatchingGameplayTag(TownTags::UsingTool))
            UI.Prompt(TEXT("Esc"),TEXT("취소"),196,H-55,184);
        else if (Tool==3)
            UI.Prompt(TEXT("E"),TEXT("잠자리채 휘두르기"),246,H-55,292);
        else if (Tool==2)
            UI.Prompt(TEXT("E"),TEXT("별 모양 흙자국 조사"),246,H-55,292);
        else if (Tool==1)
            UI.Prompt(TEXT("E"),GetWorld()->GetSubsystem<UTownGardenSubsystem>()->Prompt(),246,H-55,292);
    }
    const bool bSpeaking = Active && (Active->Action==ETownAction::Talk || Active->Action==ETownAction::Look) && !Active->Dialogue.IsEmpty();
    const float PromptY = bSpeaking || bIndoors ? H-66.f : H*.77f;
    if (!Prompt.IsEmpty()) UI.Prompt(TEXT("F"),Prompt.ToString(),W*.5f,PromptY,Prompt.ToString().Len()>7 ? 248 : 205);
    else if (Manager->NeedsRodHint(User))
        UI.Prompt(TEXT("I"),TEXT("가방에서 낚싯대 장착하기"),W*.5f,PromptY,313);
    if (Rest->IsChoosing(User)) DrawSleep(PC,User);
    if (Rest->IsWaiting(User)) DrawWaiting(PC,PromptY);
    if (Active)
    {
        if (bSpeaking)
        {
            DrawSpeech(PC,User,*Active,PromptY);
        }
        if (Prompt.IsEmpty() && Active->Action==ETownAction::Fish)
            UI.Pill(TEXT("입질을 기다리는 중…"),W*.5f,H*.77f,234,21);
    }
    DrawMessage(PC);
    FHitResult Hit;
    if (UI.MX>=0 && !UI.Hover(30,H-94,50,64) && PC->GetHitResultUnderCursor(ECC_Camera,false,Hit) && Hit.GetActor())
    {
        AActor* Target = Hit.GetActor();
        while (Target->GetAttachParentActor() && !Target->FindComponentByClass<UTownInteractionPoint>())
            Target = Target->GetAttachParentActor();
        FText Label;
        if (auto* Point=Target->FindComponentByClass<UTownInteractionPoint>()) Label=Point->DisplayName;
        else if (const auto* Furniture=TownItems::Find(GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->FromActor(Target).Item))
            Label=Furniture->Name;
        if (!Label.IsEmpty())
        {
            const float PX=FMath::Clamp(UI.MX+98,90.f,W-88.f),PY=FMath::Clamp(UI.MY+42,28.f,H-30.f);
            UI.Pill(Label.ToString(),PX,PY,150,20);
        }
    }
}

void ATownHUD::NotifyHitBoxClick(FName BoxName)
{
    Super::NotifyHitBoxClick(BoxName);
    if (auto* PC=Cast<ATownController>(PlayerOwner)) PC->ClickBag(BoxName);
}
