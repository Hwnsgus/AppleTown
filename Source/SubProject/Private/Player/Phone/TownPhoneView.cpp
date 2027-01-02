#include "Player/Phone/TownPhoneView.h"
#include "Business/Startup/TownBusinessSubsystem.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Inventory/TownStorageComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Player/Catalog/TownCatalogView.h"
#include "Player/Customization/TownStyleDesk.h"
#include "Player/Customization/TownWardrobeDesk.h"
#include "Player/Decoration/TownDecorator.h"
#include "Player/Input/TownController.h"
#include "Player/Profile/TownNameDesk.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "Town/Housing/TownStorageSubsystem.h"
#include "Town/Save/TownOrchardSave.h"
#include "Town/Session/TownSessionSubsystem.h"
#include "Town/Session/TownVisitorSubsystem.h"

ATownCharacterBase* UTownPhoneView::User() const
{
    return Holder.IsValid() ? Holder->GetPawn<ATownCharacterBase>() : nullptr;
}

bool UTownPhoneView::Open(ATownController* PC)
{
    if (IsOpen() || !IsValid(PC) || PC->GetLocalPlayer()!=GetLocalPlayer()) return false;
    auto* Player=PC->GetPawn<ATownCharacterBase>();
    if (!Player) return false;
    auto* Feedback=GetWorld()->GetSubsystem<UTownFeedback>();
    PC->LeaveVisit();
    if (GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->ActivePoint(Player))
    {
        Feedback->Notify(NSLOCTEXT("TownPhone","Busy","하던 일을 마치고 열어 주세요."),TEXT("Full"));
        return false;
    }
    if (PC->IsDecorating()) PC->Decorator()->Finish();
    PC->bBagOpen=false;
    PC->bMovingStack=false;
    Holder=PC;
    Current=ETownPhonePage::Home;
    Until=0;
    Feedback->Play(TEXT("Bag"),1.25f);
    return true;
}

void UTownPhoneView::Close()
{
    Holder.Reset();
    Slot=INDEX_NONE;
    Kind=NAME_None;
    Until=0;
}

void UTownPhoneView::Deinitialize()
{
    Close();
    Super::Deinitialize();
}

void UTownPhoneView::Back()
{
    if (!IsOpen()) return;
    if (Current==ETownPhonePage::Home) Close();
    else Current=ETownPhonePage::Home;
    Until=0;
    GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Bag"),.9f);
}

TArray<ETownPhoneApp> UTownPhoneView::Apps() const
{
    TArray<ETownPhoneApp> All={ETownPhoneApp::Book,ETownPhoneApp::Bag,ETownPhoneApp::Storage,ETownPhoneApp::Decorate,ETownPhoneApp::Style,ETownPhoneApp::Wardrobe};
    // The parcel disappears once it is empty.
    if (GetWorld()->GetSubsystem<UTownOrchardSaveSubsystem>()->PendingGifts()>0) All.Add(ETownPhoneApp::Gifts);
    // Only the host looks after guests, and only while the island is open.
    if (const auto* Player=User(); Player && !Player->IsVisitor() &&
        GetWorld()->GetGameInstance()->GetSubsystem<UTownSessionSubsystem>()->IsOpen()) All.Add(ETownPhoneApp::Visitors);
    if (GetWorld()->GetGameInstance()->GetSubsystem<UTownSessionSubsystem>()->CanInvite()) All.Add(ETownPhoneApp::Invite);
    return All;
}

bool UTownPhoneView::CanLaunch(ETownPhoneApp App) const
{
    return App!=ETownPhoneApp::Decorate && App!=ETownPhoneApp::Gifts || GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->IsAvailable();
}

FString UTownPhoneView::AppName(ETownPhoneApp App) const
{
    switch (App)
    {
    case ETownPhoneApp::Book: return TEXT("도감");
    case ETownPhoneApp::Bag: return TEXT("가방");
    case ETownPhoneApp::Storage: return TEXT("창고");
    case ETownPhoneApp::Gifts: return TEXT("이사 선물 받기");
    case ETownPhoneApp::Visitors: return TEXT("놀러 온 친구");
    case ETownPhoneApp::Invite: return TEXT("친구 초대");
    // "꾸미기" is already the furniture.
    case ETownPhoneApp::Style: return TEXT("내 모습");
    case ETownPhoneApp::Wardrobe: return TEXT("옷장");
    default: break;
    }
    // Homes, the shop, public rooms and the island each have their own word.
    const auto* Rooms=GetWorld()->GetSubsystem<UTownRoomSubsystem>();
    const FName Place=Rooms->CurrentAddress();
    if (Place.IsNone()) return TEXT("섬 꾸미기");
    if (Place==UTownBusinessSubsystem::Hall) return TEXT("가게 꾸미기");
    return Rooms->IsWing(Place) || Place==FName(TEXT("Museum")) || Place==FName(TEXT("Boutique")) || Place==FName(TEXT("Office")) ?
        TEXT("실내 꾸미기") : TEXT("집 꾸미기");
}

FName UTownPhoneView::AppArt(ETownPhoneApp App)
{
    static const FName Art[]={TEXT("PhoneBook"),TEXT("PhoneBag"),TEXT("PhoneStorage"),TEXT("PhoneDecorate"),TEXT("PhoneGifts"),NAME_None,NAME_None,NAME_None,NAME_None};
    static_assert(UE_ARRAY_COUNT(Art)==int32(ETownPhoneApp::Count));
    return Art[int32(App)];
}

void UTownPhoneView::Launch(ETownPhoneApp App)
{
    auto* PC=Holder.Get();
    if (!PC || !Apps().Contains(App)) return;
    if (!CanLaunch(App))
    {
        Say(TEXT("여기에서는 쓸 수 없어요."));
        return;
    }
    switch (App)
    {
    // The book lies over the phone, so closing it returns here.
    case ETownPhoneApp::Book: PC->CatalogView()->Open(PC); break;
    case ETownPhoneApp::Bag: Close(); PC->ToggleBag(); break;
    case ETownPhoneApp::Storage:
        Current=ETownPhonePage::Storage;
        Slot=INDEX_NONE;
        Kind=NAME_None;
        GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Bag"));
        break;
    case ETownPhoneApp::Decorate: Close(); PC->Decorator()->Begin(PC); break;
    case ETownPhoneApp::Gifts:
        PC->CatalogView()->Claim(PC);
        Say(PC->CatalogView()->Notice());
        break;
    case ETownPhoneApp::Visitors:
        Current=ETownPhonePage::Visitors;
        Asked=INDEX_NONE;
        GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Bag"));
        break;
    // Steam's own window comes over the game.
    case ETownPhoneApp::Invite: Close(); GetWorld()->GetGameInstance()->GetSubsystem<UTownSessionSubsystem>()->Invite(); break;
    case ETownPhoneApp::Style: Close(); PC->StyleDesk()->Open(PC); break;
    case ETownPhoneApp::Wardrobe: Close(); PC->WardrobeDesk()->Open(PC); break;
    default: break;
    }
}

void UTownPhoneView::Manage(FName Button)
{
    const auto* Visitors=GetWorld()->GetSubsystem<UTownVisitorSubsystem>();
    const int32 Id=Button.GetNumber()-1;
    const auto Is=[&](const TCHAR* Name){ return Button.GetComparisonIndex()==FName(Name).GetComparisonIndex(); };
    const auto List=Visitors->List();
    const auto* Guest=List.FindByPredicate([Id](const FTownVisitor& Entry){ return Entry.Id==Id; });
    if (!Guest || Guest->bLeaving) return;
    auto* Feedback=GetWorld()->GetSubsystem<UTownFeedback>();
    if (Is(TEXT("PhoneAllow")))
    {
        Visitors->AllowEditing(Id,!Guest->bMayEdit);
        Feedback->Play(TEXT("Sort"));
        Say(Guest->Name+(Guest->bMayEdit ? TEXT("의 편집 권한을 껐어요.") : TEXT("에게 편집 권한을 줬어요.")));
    }
    else if (Is(TEXT("PhoneKick")) || Is(TEXT("PhoneKickNo")))
    {
        Asked=Is(TEXT("PhoneKick")) ? Id : INDEX_NONE;
        Feedback->Play(TEXT("Bag"));
    }
    else if (Is(TEXT("PhoneKickYes")) && Asked==Id)
    {
        Asked=INDEX_NONE;
        if (Visitors->SendHome(Id)) Say(FString::Printf(TEXT("%s: 자기 섬으로 돌려보내요."),*Guest->Name));
    }
}

TArray<FName> UTownPhoneView::Kinds() const
{
    TArray<FName> Items;
    const auto* Player=User();
    const auto* Storage=Player ? Player->FindComponentByClass<UTownStorageComponent>() : nullptr;
    if (!Storage) return Items;
    for (const auto& Stack : Storage->Snapshot())
        if (Shelf==ETownShelfFilter::All || TownItems::Find(Stack.Item)->IsFurniture()==(Shelf==ETownShelfFilter::Furniture)) Items.Add(Stack.Item);
    return Items;
}

int32 UTownPhoneView::ShelfPages() const
{
    return FMath::Max(1,FMath::DivideAndRoundUp(Kinds().Num(),PerPage));
}

void UTownPhoneView::Next(int32 Direction)
{
    if (Page()==ETownPhonePage::Storage) Sheet=(ShelfPage()+ShelfPages()+FMath::Sign(Direction))%ShelfPages();
}

void UTownPhoneView::Say(const FString& Text)
{
    Message=Text;
    Until=GetWorld()->GetTimeSeconds()+2.6;
}

FString UTownPhoneView::Notice() const
{
    return GetWorld()->GetTimeSeconds()<Until ? Message : FString();
}

void UTownPhoneView::Move(bool bAll)
{
    auto* Player=User();
    auto* Rooms=GetWorld()->GetSubsystem<UTownStorageSubsystem>();
    if (!Player) return;
    auto Result=ETownStoreResult::Missing;
    if (!Kind.IsNone())
    {
        const int32 Left=Player->FindComponentByClass<UTownStorageComponent>()->Count(Kind);
        // One full stack at a time comes back out.
        Result=Rooms->Fetch(Player,Kind,bAll ? FMath::Min(Left,TownItems::Find(Kind)->StackLimit) : 1);
        if (!Player->FindComponentByClass<UTownStorageComponent>()->Count(Kind)) Kind=NAME_None;
    }
    else
    {
        Result=Rooms->Store(Player,Slot,bAll ? Player->Inventory->GetSlot(Slot).Quantity : 1);
        if (Player->Inventory->GetSlot(Slot).IsEmpty()) Slot=INDEX_NONE;
    }
    GetWorld()->GetSubsystem<UTownFeedback>()->Play(Result==ETownStoreResult::Ok ? TEXT("Sort") : TEXT("Full"));
    if (Result!=ETownStoreResult::Ok) Say(UTownStorageSubsystem::Explain(Result).ToString());
}

void UTownPhoneView::Click(FName Button)
{
    if (!IsOpen()) return;
    const int32 Index=Button.GetNumber()-1;
    const auto Is=[&](const TCHAR* Name){ return Button.GetComparisonIndex()==FName(Name).GetComparisonIndex(); };
    if (Button==TEXT("PhoneClose")) { Close(); return; }
    if (Button==TEXT("PhoneBack")) { Back(); return; }
    // The page lies over the phone, like the book.
    if (Button==TEXT("PhoneName") && Current==ETownPhonePage::Home) { Holder->NameDesk()->Open(Holder.Get()); return; }
    if (Is(TEXT("PhoneTool")) && Current==ETownPhonePage::Home)
    {
        if (GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->ToggleTool(User(),Index)) Close();
        else Say(TEXT("지금은 이 도구를 들 수 없어요."));
        return;
    }
    if (Is(TEXT("PhoneApp")) && Current==ETownPhonePage::Home)
    {
        if (Index>=0 && Index<int32(ETownPhoneApp::Count)) Launch(ETownPhoneApp(Index));
        return;
    }
    if (Current==ETownPhonePage::Visitors) { Manage(Button); return; }
    if (Current!=ETownPhonePage::Storage) return;
    if (Button==TEXT("PhoneNext")) { Next(1); return; }
    if (Button==TEXT("PhonePrev")) { Next(-1); return; }
    if (Button==TEXT("PhoneMoveOne")) { Move(false); return; }
    if (Button==TEXT("PhoneMoveAll")) { Move(true); return; }
    if (Is(TEXT("PhoneFilter")) && Index>=0 && Index<int32(ETownShelfFilter::Count))
    {
        Shelf=ETownShelfFilter(Index);
        Sheet=0;
        return;
    }
    if (Button==TEXT("PhoneTidy"))
    {
        auto* Rooms=GetWorld()->GetSubsystem<UTownStorageSubsystem>();
        const int32 Moved=Rooms->IsHome() ? Rooms->StoreFurniture(User()) : 0;
        Slot=INDEX_NONE;
        GetWorld()->GetSubsystem<UTownFeedback>()->Play(Moved ? TEXT("Sort") : TEXT("Full"));
        Say(!Rooms->IsHome() ? UTownStorageSubsystem::Explain(ETownStoreResult::NotHome).ToString() :
            Moved ? FString::Printf(TEXT("가구 %d개를 창고에 넣었어요."),Moved) : FString(TEXT("넣을 가구가 없거나 창고가 꽉 찼어요.")));
        return;
    }
    // Clicking the chosen one again moves the whole stack.
    if (Is(TEXT("PhoneSlot")) && Index>=0 && Index<UTownInventoryComponent::Capacity)
    {
        const bool bAgain=Slot==Index;
        Slot=Index;
        Kind=NAME_None;
        if (bAgain) Move(true);
        return;
    }
    // Shelf boxes carry the catalog number, so a click never lands on another kind after the shelf shifts.
    if (Is(TEXT("PhoneKind")) && TownItems::Catalog().IsValidIndex(Index))
    {
        const FName Item=TownItems::Catalog()[Index].Id;
        if (!Kinds().Contains(Item)) return;
        const bool bAgain=Kind==Item;
        Kind=Item;
        Slot=INDEX_NONE;
        if (bAgain) Move(true);
    }
}
