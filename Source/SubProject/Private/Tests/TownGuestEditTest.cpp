#include "TownGuestTrip.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Core/Interaction/TownGuestSubsystem.h"
#include "Core/Inventory/TownStorageComponent.h"
#include "Engine/NetConnection.h"
#include "Player/Phone/TownPhoneView.h"
#include "Town/Decoration/TownEditPassComponent.h"
#include "Town/Decoration/TownGuestEditSubsystem.h"
#include "Town/Harvest/TownField.h"
#include "Town/Harvest/TownGardenSubsystem.h"
#include "Town/Session/TownVisitorSubsystem.h"

namespace TownGuestEditTest
{
using namespace TownVisitTest;

const FName Kind=TownItems::Chair;
const FName Miso(TEXT("Miso"));

UTownDecorationSubsystem* Layout(const FWindow& In) { return In.Get<UTownDecorationSubsystem>(); }
UTownGuestEditSubsystem* Edits(const FWindow& In) { return In.Get<UTownGuestEditSubsystem>(); }
bool MayEdit(const FWindow& In) { return UTownEditPassComponent::Allows(In.Player()); }
int32 Id(const FWindow& In) { return In.Player()->GetPlayerState()->GetPlayerId(); }
int32 Stored(const FWindow& In,FName Item) { return In.Player()->Storage->Count(Item); }

// In every bag, in the host's storage, and standing anywhere on the host's island.
int32 Chairs(FParty& P)
{
    int32 Count=Stored(P[0],Kind);
    for (const auto& Window : P.Windows) Count+=Held(Window,Kind);
    const auto Saved=Layout(P[0])->Snapshot();
    for (const auto& Piece : Saved.Furniture) Count+=Piece.Item==Kind;
    for (const auto& Room : Saved.Rooms) for (const auto& Piece : Room.Value.Furniture) Count+=Piece.Item==Kind;
    return Count;
}

// Nothing is on its way in either direction.
bool Quiet(FParty& P)
{
    for (int32 I=1;I<P.Windows.Num();++I) if (P[I].World()->GetNetMode()==NM_Client && Waiting(P[I])) return false;
    return !P[0].Get<UTownDealSubsystem>()->Underway() && !P[0].Get<UTownGuestSubsystem>()->Underway();
}

// The host's copy of the bag is up to date.
bool Known(FParty& P,int32 Who) { return See(P[0],P[Who])->Inventory->Count(Kind)==Held(P[Who],Kind); }

// A lawn for one chair, well away from everybody.
FIntPoint Lawn(FParty& P,int32 Skip)
{
    const auto* Grid=Layout(P[0])->IslandGrid();
    for (int32 I=0;I<Grid->Editable.X*Grid->Editable.Y;++I)
    {
        const FIntPoint Cell=Grid->EditableStart()+FIntPoint(I%Grid->Editable.X,I/Grid->Editable.X);
        bool bFree=Layout(P[0])->CanPlace({Kind,Cell,0})==ETownEditResult::Ok && Layout(P[0])->CanPaint(Cell,ETownPath::Stone)==ETownEditResult::Ok;
        for (const auto& Window : P.Windows) bFree=bFree && FVector::Dist2D(Window.Player()->GetActorLocation(),Grid->CellCenter(Cell))>250.;
        if (bFree && !Skip--) return Cell;
    }
    return FIntPoint(INDEX_NONE,INDEX_NONE);
}

struct FEditScene
{
    FIntPoint A,B,C,D;
    int32 Total=0;
    int32 Before[3]={};
    int32 Shelf=0;
    int32 Winner=0;
    FName Item;
    // What each guest heard last.
    ETownEditResult Placed[3];
    ETownEditResult Edited[3];
    bool bOwn[3];
    void Forget() { for (int32 I=0;I<3;++I) { Placed[I]=Edited[I]=ETownEditResult::Asked; bOwn[I]=false; } }
    void Note(FParty& P)
    {
        for (int32 I=0;I<P.Windows.Num();++I) Before[I]=Held(P[I],Kind);
        Shelf=Stored(P[0],Kind);
        Forget();
    }
};

void Listen(FParty& P,TSharedRef<FEditScene> Scene)
{
    for (int32 I=1;I<P.Windows.Num();++I)
    {
        Edits(P[I])->OnPlaced.AddLambda([Scene,I](ETownEditResult Result,FName){ Scene->Placed[I]=Result; });
        Edits(P[I])->OnEdited.AddLambda([Scene,I](ETownEdit,ETownEditResult Result,FName,bool bOwn){ Scene->Edited[I]=Result; Scene->bOwn[I]=bOwn; });
    }
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownGuestEditTest,"SubProject.Multiplayer.EditPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// What a guest may change with permission, and that every chair is somewhere exactly once.
bool FTownGuestEditTest::RunTest(const FString& Parameters)
{
    using namespace TownGuestEditTest;
    using E=ETownEditResult;
    const auto Party=OpenWindows(this,3);
    if (!Party) return false;
    auto& P=*Party;
    const auto Scene=MakeShared<FEditScene>();
    auto& S=*Scene;
    const auto Trip=Begin(*this,Party);
    const auto& Step=Trip.Step;
    const auto& Settle=Trip.Settle;
    Step(TEXT("Chairs for the guests"),[Party,Scene,&P,&S]
    {
        Listen(P,Scene);
        S.Forget();
        P[1].Player()->Inventory->TryAdd(Kind,4);
        P[2].Player()->Inventory->TryAdd(Kind,2);
        S.Total=Chairs(P);
        S.A=Lawn(P,0);
        S.B=Lawn(P,9);
        S.C=Lawn(P,18);
        S.D=Lawn(P,27);
        return true;
    });
    Step(TEXT("Not without permission"),[this,Party,Scene,&P,&S]
    {
        if (!Known(P,1) || !Known(P,2)) return false;
        P[1].PC()->ClickBag(TEXT("Decorate"));
        TestTrue(TEXT("Told how"),!P[1].PC()->IsDecorating() && Said(P[1]).Contains(TEXT("편집 권한")));
        TestTrue(TEXT("Not asked"),Edits(P[1])->Place(*P[1].Player(),{Kind,S.A,0})==E::NotAllowed && Edits(P[1])->Take(*P[1].Player(),P.Chair.Cell)==E::NotAllowed);
        // A game that asks all the same.
        P[1].Player()->EditPass->ServerEdit(uint8(ETownEdit::Take),P.Chair.Cell,0);
        FTownDeal Deal;
        Deal.Desk=TEXT("Furnish");
        Deal.Item=Kind;
        Deal.Spot={S.A.X,S.A.Y,0};
        return TestTrue(TEXT("Asked"),P[1].Get<UTownDealSubsystem>()->Ask(*P[1].Player(),Deal));
    });
    Step(TEXT("Refused by the host"),[this,Party,Scene,&P,&S]
    {
        if (S.Placed[1]==E::Asked || S.Edited[1]==E::Asked) return false;
        TestTrue(TEXT("Both"),S.Placed[1]==E::NotAllowed && S.Edited[1]==E::NotAllowed);
        TestEqual(TEXT("All chairs as they were"),Chairs(P),S.Total);
        // The host's phone.
        P[0].PC()->TogglePhone();
        auto* Phone=P[0].PC()->Phone();
        TestTrue(TEXT("The app"),Phone->Apps().Contains(ETownPhoneApp::Visitors));
        Click(P[0],TEXT("PhoneApp"),int32(ETownPhoneApp::Visitors));
        const auto List=P[0].Get<UTownVisitorSubsystem>()->List();
        TestTrue(TEXT("Both guests"),Phone->Page()==ETownPhonePage::Visitors && List.Num()==2 && List[0].Name.StartsWith(TEXT("손님")) && !List[0].bMayEdit && !List[1].bMayEdit);
        Click(P[0],TEXT("PhoneAllow"),Id(P[1]));
        TestTrue(TEXT("Only one may"),UTownEditPassComponent::Allows(See(P[0],P[1])) && !UTownEditPassComponent::Allows(See(P[0],P[2])));
        P[0].PC()->TogglePhone();
        P[1].PC()->TogglePhone();
        TestFalse(TEXT("Guests manage nobody"),P[1].PC()->Phone()->Apps().Contains(ETownPhoneApp::Visitors) || P[1].Get<UTownVisitorSubsystem>()->List().Num());
        P[1].PC()->TogglePhone();
        return true;
    });
    Step(TEXT("Hears of it"),[this,Party,Scene,&P,&S]
    {
        if (!MayEdit(P[1])) return false;
        TestTrue(TEXT("Told"),Said(P[1]).Contains(TEXT("함께 꾸며도")) && !MayEdit(P[2]));
        P[1].PC()->ClickBag(TEXT("Decorate"));
        TestTrue(TEXT("Decorates"),P[1].PC()->IsDecorating() && P[1].PC()->Decorator()->Tray().Contains(Kind) && !P[1].PC()->Decorator()->HasShelf());
        S.Note(P);
        return TestTrue(TEXT("Asked"),Edits(P[1])->Place(*P[1].Player(),{Kind,S.A,1})==E::Asked);
    });
    Step(TEXT("Put up, not paid yet"),[this,Party,Scene,&P,&S]
    {
        if (Layout(P[0])->IslandPiece(S.A).Item!=Kind) return false;
        TestTrue(TEXT("Nobody can have it yet"),Held(P[1],Kind)==S.Before[1] && Layout(P[0])->Take(P[0].Player(),S.A)!=E::Ok && Layout(P[0])->Rotate(S.A)!=E::Ok);
        return true;
    });
    Step(TEXT("Out of the bag"),[this,Party,Scene,&P,&S]
    {
        if (!Quiet(P) || Layout(P[1])->IslandPiece(S.A).Item!=Kind) return false;
        TestTrue(TEXT("One less"),Held(P[1],Kind)==S.Before[1]-1 && S.Placed[1]==E::Ok);
        TestEqual(TEXT("All chairs"),Chairs(P),S.Total);
        TestTrue(TEXT("Said so"),P[1].PC()->Decorator()->Notification().ToString().Contains(TEXT("배치 완료")));
        P[0].Get<UTownVisitorSubsystem>()->AllowEditing(Id(P[2]),true);
        return true;
    });
    Step(TEXT("Both on one spot"),[this,Party,Scene,&P,&S]
    {
        if (!MayEdit(P[2]) || !Known(P,1)) return false;
        S.Note(P);
        for (int32 I=1;I<3;++I) TestTrue(TEXT("Asked"),Edits(P[I])->Place(*P[I].Player(),{Kind,S.B,0})==E::Asked);
        return true;
    });
    Step(TEXT("Only one of them"),[this,Party,Scene,&P,&S]
    {
        if (!Quiet(P) || S.Placed[1]==E::Asked || S.Placed[2]==E::Asked) return false;
        S.Winner=S.Placed[1]==E::Ok ? 1 : 2;
        const int32 Other=3-S.Winner;
        TestTrue(TEXT("One chair"),S.Placed[S.Winner]==E::Ok && S.Placed[Other]==E::Occupied && Held(P[S.Winner],Kind)==S.Before[S.Winner]-1 && Held(P[Other],Kind)==S.Before[Other]);
        TestEqual(TEXT("All chairs"),Chairs(P),S.Total);
        S.Note(P);
        return TestTrue(TEXT("Takes back their own"),Edits(P[1])->Take(*P[1].Player(),S.A)==E::Asked);
    });
    Step(TEXT("Into their own bag"),[this,Party,Scene,&P,&S]
    {
        if (!Quiet(P) || S.Edited[1]==E::Asked || Held(P[1],Kind)==S.Before[1]) return false;
        TestTrue(TEXT("Their own"),S.Edited[1]==E::Ok && S.bOwn[1] && Held(P[1],Kind)==S.Before[1]+1 && Stored(P[0],Kind)==S.Shelf);
        TestEqual(TEXT("All chairs"),Chairs(P),S.Total);
        S.Note(P);
        return TestTrue(TEXT("Takes the host's"),Edits(P[1])->Take(*P[1].Player(),P.Chair.Cell)==E::Asked);
    });
    Step(TEXT("Into the host's storage"),[this,Party,Scene,&P,&S]
    {
        if (!Quiet(P) || S.Edited[1]==E::Asked) return false;
        TestTrue(TEXT("Not theirs"),S.Edited[1]==E::Ok && !S.bOwn[1] && Held(P[1],Kind)==S.Before[1] && Stored(P[0],Kind)==S.Shelf+1);
        TestTrue(TEXT("Said so"),P[1].PC()->Decorator()->Notification().ToString().Contains(TEXT("친구 창고로")));
        S.Note(P);
        const int32 Other=3-S.Winner;
        return TestTrue(TEXT("Takes another guest's"),Edits(P[Other])->Take(*P[Other].Player(),S.B)==E::Asked);
    });
    Step(TEXT("Also into the storage"),[this,Party,Scene,&P,&S]
    {
        const int32 Other=3-S.Winner;
        if (!Quiet(P) || S.Edited[Other]==E::Asked) return false;
        TestTrue(TEXT("Nobody's bag"),S.Edited[Other]==E::Ok && !S.bOwn[Other] && Held(P[1],Kind)==S.Before[1] && Held(P[2],Kind)==S.Before[2] && Stored(P[0],Kind)==S.Shelf+1);
        TestEqual(TEXT("All chairs"),Chairs(P),S.Total);
        // One more of the host's own, and no room to put it.
        P[0].Player()->Inventory->TryAdd(Kind);
        ++S.Total;
        TestTrue(TEXT("The host's"),Layout(P[0])->Place(P[0].Player(),P[0].Player()->Inventory->FindSlot(Kind),{Kind,S.C,0})==E::Ok);
        auto* Storage=P[0].Player()->Storage.Get();
        TestTrue(TEXT("Full"),Storage->TryAdd(TownItems::Cloth,UTownStorageComponent::Capacity-Storage->Total()));
        S.Note(P);
        Edits(P[1])->Take(*P[1].Player(),S.C);
        return true;
    });
    Step(TEXT("No room for it"),[this,Party,Scene,&P,&S]
    {
        if (S.Edited[1]==E::Asked) return false;
        TestTrue(TEXT("Stays"),S.Edited[1]==E::HostFull && Layout(P[0])->IslandPiece(S.C).Item==Kind && P[1].PC()->Decorator()->Notification().ToString().Contains(TEXT("창고가 꽉")));
        TestEqual(TEXT("All chairs"),Chairs(P),S.Total);
        auto* Storage=P[0].Player()->Storage.Get();
        Storage->TryRemove(TownItems::Cloth,Storage->Count(TownItems::Cloth));
        S.Forget();
        Edits(P[1])->Rotate(*P[1].Player(),S.C);
        Edits(P[1])->Paint(*P[1].Player(),S.D,ETownPath::Stone);
        return true;
    });
    Step(TEXT("Turned and paved for everybody"),[this,Party,Scene,&P,&S]
    {
        for (const auto& Window : P.Windows)
            if (Layout(Window)->IslandPiece(S.C).Turns!=1 || Layout(Window)->IslandPath(S.D)!=ETownPath::Stone) return false;
        TestTrue(TEXT("Turned"),S.Edited[1]==E::Ok);
        // A chair of their own, and then a full bag.
        S.Note(P);
        return TestTrue(TEXT("Asked"),Edits(P[1])->Place(*P[1].Player(),{Kind,S.A,0})==E::Asked);
    });
    Step(TEXT("A full bag"),[this,Party,Scene,&P,&S]
    {
        if (!Quiet(P) || S.Placed[1]==E::Asked) return false;
        TestTrue(TEXT("Placed"),S.Placed[1]==E::Ok);
        auto* Bag=P[1].Player()->Inventory.Get();
        // Every chair stays, and every other slot is taken.
        while (Bag->TryAdd(TownItems::Workbench)) {}
        while (Bag->CanAdd(Kind) && Bag->TryAdd(Kind)) ++S.Total;
        S.Before[1]=Held(P[1],Kind);
        return true;
    });
    Step(TEXT("Cannot carry it"),[this,Party,Scene,&P,&S]
    {
        if (!Known(P,1) || See(P[0],P[1])->Inventory->CanAdd(Kind)) return false;
        S.Forget();
        Edits(P[1])->Take(*P[1].Player(),S.A);
        return true;
    });
    Step(TEXT("Stays where it is"),[this,Party,Scene,&P,&S]
    {
        if (S.Edited[1]==E::Asked) return false;
        TestTrue(TEXT("No space"),S.Edited[1]==E::NoSpace && Layout(P[0])->IslandPiece(S.A).Item==Kind && Held(P[1],Kind)==S.Before[1]);
        TestEqual(TEXT("All chairs"),Chairs(P),S.Total);
        auto* Bag=P[1].Player()->Inventory.Get();
        for (int32 Slot=Bag->FindSlot(TownItems::Workbench);Slot!=INDEX_NONE;Slot=Bag->FindSlot(TownItems::Workbench)) Bag->RemoveAt(Slot,Bag->GetSlot(Slot).Quantity);
        P[1].PC()->ClickBag(TEXT("Decorate"));
        TestFalse(TEXT("Done decorating"),P[1].PC()->IsDecorating());
        return true;
    });
    Settle();

    // Something small onto the ground.
    Step(TEXT("Puts down an apple"),[this,Party,Scene,&P,&S]
    {
        S.Winner=Everywhere(P,TownItems::Apple);
        S.Before[1]=Held(P[1],TownItems::Apple);
        return TestTrue(TEXT("Asked"),Edits(P[1])->PutDown(*P[1].Player(),P[1].Player()->Inventory->FindSlot(TownItems::Apple)));
    });
    Step(TEXT("On the ground"),[this,Party,Scene,&P,&S]
    {
        if (!Quiet(P) || Held(P[1],TownItems::Apple)==S.Before[1] || Everywhere(P,TownItems::Apple)<S.Winner) return false;
        TestTrue(TEXT("One apple"),Held(P[1],TownItems::Apple)==S.Before[1]-1 && Everywhere(P,TownItems::Apple)==S.Winner);
        // In front of a lawn with the spade.
        const auto* Grid=Layout(P[0])->IslandGrid();
        auto* User=P[1].Player();
        for (int32 I=0;I<Grid->Editable.X*Grid->Editable.Y;++I)
        {
            const FIntPoint Cell=Grid->EditableStart()+FIntPoint(I%Grid->Editable.X,I/Grid->Editable.X);
            FVector Place=Grid->CellCenter(Cell);
            FIntPoint Ahead;
            Place.Z=User->GetActorLocation().Z;
            if (!Layout(P[0])->FreeSoil(Cell) || !Grid->WorldToCell(Place+FVector(Grid->TileCm,0,0),Ahead) || !Layout(P[0])->FreeSoil(Ahead) ||
                !User->TeleportTo(Place,FRotator::ZeroRotator,false,false)) continue;
            Follow(P,1);
            See(P[0],P[1])->SetActorRotation(FRotator::ZeroRotator);
            S.D=Ahead;
            TestTrue(TEXT("A spade"),P[1].Get<UTownInteractionSubsystem>()->ToggleTool(User,1));
            Tap(P[1],EKeys::R);
            return true;
        }
        return TestTrue(TEXT("A lawn"),false);
    });
    Settle();
    Step(TEXT("Plants a rose"),[Party,&P]{ Tap(P[1],EKeys::E); return true; });
    Step(TEXT("The rose they chose"),[this,Party,Scene,&P,&S]
    {
        const auto Mine=P[0].Get<UTownGardenSubsystem>()->Snapshot(),Theirs=P[1].Get<UTownGardenSubsystem>()->Snapshot();
        if (Mine.IsEmpty() || Theirs.IsEmpty()) return false;
        TestTrue(TEXT("A rose in front"),Mine.Num()==1 && Mine[0].Kind==TEXT("Rose") && Mine[0].Cell==S.D && Theirs[0].Cell==S.D);
        Tap(P[1],EKeys::R);
        return true;
    });
    Settle();
    Step(TEXT("Pulls it up"),[Party,&P]{ Tap(P[1],EKeys::E); return true; });
    Step(TEXT("Gone again"),[Party,&P]
    {
        if (!P[0].Get<UTownGardenSubsystem>()->Snapshot().IsEmpty() || !P[1].Get<UTownGardenSubsystem>()->Snapshot().IsEmpty()) return false;
        P[1].Get<UTownInteractionSubsystem>()->ToggleTool(P[1].Player(),1);
        return true;
    });

    // In somebody's home.
    Settle();
    Step(TEXT("At Miso's door"),[this,Party,&P]
    {
        return TestNotNull(TEXT("A door"),Stand(P,1,ETownAction::Door,[](const AActor& Owner)
            { const auto* Door=Cast<ATownDoor>(&Owner); return Door && !Door->bExit && Door->Address==Miso; },1));
    });
    Settle();
    Step(TEXT("In"),[Party,&P]{ if (!Free(P[1])) return false; Tap(P[1],EKeys::F); return true; });
    Step(TEXT("Inside"),[Party,&P]
    {
        const auto* Rooms=P[1].Get<UTownRoomSubsystem>();
        return Rooms->CurrentAddress()==Miso && !Rooms->IsChangingRooms() && !Layout(P[1])->Pieces(Miso).IsEmpty();
    });
    Settle();
    Step(TEXT("Miso's own things"),[this,Party,Scene,&P,&S]
    {
        const auto Pieces=Layout(P[1])->Pieces(Miso);
        TestTrue(TEXT("All of them are Miso's"),Pieces.Num()>2 && !Pieces.ContainsByPredicate([&](const FTownFurnishing& Piece)
            { return Layout(P[1])->CanTake(P[1].Player(),Piece)!=E::ResidentOwned; }));
        S.Winner=Pieces.Num();
        S.Forget();
        P[1].Player()->EditPass->ServerEdit(uint8(ETownEdit::Take),Pieces[0].Cell,0);
        return true;
    });
    Step(TEXT("Nobody takes them"),[this,Party,Scene,&P,&S]
    {
        if (S.Edited[1]==E::Asked) return false;
        TestTrue(TEXT("Refused"),S.Edited[1]==E::ResidentOwned && Layout(P[0])->Pieces(Miso).Num()==S.Winner);
        const auto* Grid=P[1].Get<UTownRoomSubsystem>()->CurrentGrid();
        for (int32 I=0;I<Grid->Editable.X*Grid->Editable.Y;++I)
        {
            S.A=Grid->EditableStart()+FIntPoint(I%Grid->Editable.X,I/Grid->Editable.X);
            if (Layout(P[1])->CanPlace({Kind,S.A,0})!=E::Ok) continue;
            S.Note(P);
            return TestTrue(TEXT("A present"),Edits(P[1])->Place(*P[1].Player(),{Kind,S.A,0})==E::Asked);
        }
        return TestTrue(TEXT("Room for a chair"),false);
    });
    Step(TEXT("Beside Miso's things"),[this,Party,Scene,&P,&S]
    {
        if (!Quiet(P) || S.Placed[1]==E::Asked || Layout(P[1])->PieceAt(Miso,S.A).Item!=Kind) return false;
        TestTrue(TEXT("In the room"),Layout(P[0])->PieceAt(Miso,S.A).Item==Kind && Held(P[1],Kind)==S.Before[1]-1);
        S.Forget();
        return TestTrue(TEXT("Takes it back"),Edits(P[1])->Take(*P[1].Player(),S.A)==E::Asked);
    });
    Step(TEXT("Theirs"),[this,Party,Scene,&P,&S]
    {
        if (!Quiet(P) || S.Edited[1]==E::Asked || Held(P[1],Kind)!=S.Before[1]) return false;
        TestTrue(TEXT("Own"),S.bOwn[1] && Layout(P[0])->PieceAt(Miso,S.A).Item!=Kind);
        // Once more, and straight home.
        S.Forget();
        return TestTrue(TEXT("Leaves it there"),Edits(P[1])->Place(*P[1].Player(),{Kind,S.A,0})==E::Asked);
    });
    Step(TEXT("Put up"),[Party,Scene,&P,&S]
    {
        if (Layout(P[0])->PieceAt(Miso,S.A).Item!=Kind) return false;
        P[1].Session()->Leave();
        return true;
    });
    Step(TEXT("At home"),[Party,&P]{ return P[1].AtHome() && People(P[0])==2 && Quiet(P); });
    Settle();
    Step(TEXT("All of them counted"),[this,Party,Scene,&P,&S]
    {
        const auto* Room=Layout(P[0])->Snapshot().Rooms.Find(Miso);
        AddInfo(FString::Printf(TEXT("Took %d home, had %d"),Held(P[1],Kind),S.Before[1]));
        TestTrue(TEXT("Kept, without Miso's own"),Held(P[1],Kind)==S.Before[1] || Room);
        // Default furniture is never written down, so the chairs in the save are all somebody's.
        TestEqual(TEXT("All chairs"),Chairs(P),S.Total);
        return true;
    });
    CloseWindows(this,Party);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownGuestKickTest,"SubProject.Multiplayer.KickPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// The permission ends, a guest is sent home, and the island closes, each while something is on its way.
bool FTownGuestKickTest::RunTest(const FString& Parameters)
{
    using namespace TownGuestEditTest;
    using E=ETownEditResult;
    AddExpectedError(TEXT("BroadcastNetworkFailure"),EAutomationExpectedErrorFlags::Contains,0);
    const auto Party=OpenWindows(this,3);
    if (!Party) return false;
    auto& P=*Party;
    const auto Scene=MakeShared<FEditScene>();
    auto& S=*Scene;
    const auto Trip=Begin(*this,Party);
    const auto& Step=Trip.Step;
    const auto& Settle=Trip.Settle;
    const auto Allow=[&P](int32 Who,bool bNow){ return P[0].Get<UTownVisitorSubsystem>()->AllowEditing(Id(P[Who]),bNow); };
    Step(TEXT("Both may"),[this,Party,Scene,Allow,&P,&S]
    {
        Listen(P,Scene);
        for (int32 I=1;I<3;++I)
        {
            P[I].Player()->Inventory->TryAdd(Kind,3);
            TestTrue(TEXT("Allowed"),Allow(I,true));
        }
        S.Total=Chairs(P);
        S.A=Lawn(P,0);
        S.B=Lawn(P,9);
        S.C=Lawn(P,18);
        S.D=Lawn(P,27);
        return true;
    });
    Step(TEXT("Too late"),[this,Party,Scene,Allow,&P,&S]
    {
        if (!MayEdit(P[1]) || !MayEdit(P[2]) || !Known(P,1) || !Known(P,2)) return false;
        S.Note(P);
        TestTrue(TEXT("Asked"),Edits(P[1])->Place(*P[1].Player(),{Kind,S.A,0})==E::Asked);
        return TestTrue(TEXT("Taken back in the same moment"),Allow(1,false));
    });
    Step(TEXT("Nothing happened"),[this,Party,Scene,Allow,&P,&S]
    {
        if (!Quiet(P) || S.Placed[1]==E::Asked || MayEdit(P[1])) return false;
        TestTrue(TEXT("Refused"),S.Placed[1]==E::NotAllowed && Held(P[1],Kind)==S.Before[1] && Layout(P[0])->IslandPiece(S.A).Item.IsNone());
        TestEqual(TEXT("All chairs"),Chairs(P),S.Total);
        return TestTrue(TEXT("Once more"),Allow(1,true));
    });
    Step(TEXT("While decorating"),[this,Party,Scene,&P,&S]
    {
        if (!MayEdit(P[1])) return false;
        P[1].PC()->ClickBag(TEXT("Decorate"));
        TestTrue(TEXT("Decorates"),P[1].PC()->IsDecorating());
        S.Note(P);
        return TestTrue(TEXT("Asked"),Edits(P[1])->Place(*P[1].Player(),{Kind,S.A,0})==E::Asked);
    });
    Step(TEXT("Before it is paid"),[this,Party,Scene,Allow,&P,&S]{ return Layout(P[0])->IslandPiece(S.A).Item==Kind && Allow(1,false); });
    Step(TEXT("Finished all the same"),[this,Party,Scene,Allow,&P,&S]
    {
        if (!Quiet(P) || MayEdit(P[1]) || P[1].PC()->IsDecorating()) return false;
        TestTrue(TEXT("One chair"),Held(P[1],Kind)==S.Before[1]-1 && Layout(P[0])->IslandPiece(S.A).Item==Kind);
        TestTrue(TEXT("Told"),Said(P[1]).Contains(TEXT("꺼졌어요")));
        TestEqual(TEXT("All chairs"),Chairs(P),S.Total);
        return TestTrue(TEXT("Once more"),Allow(1,true));
    });
    Step(TEXT("Takes it back"),[this,Party,Scene,&P,&S]
    {
        if (!MayEdit(P[1])) return false;
        S.Note(P);
        return TestTrue(TEXT("Asked"),Edits(P[1])->Take(*P[1].Player(),S.A)==E::Asked);
    });
    Step(TEXT("On its way"),[Party,Scene,Allow,&P,&S]{ return Layout(P[0])->IslandPiece(S.A).Item.IsNone() && Allow(1,false); });
    Step(TEXT("Arrives all the same"),[this,Party,Scene,&P,&S]
    {
        if (!Quiet(P) || Held(P[1],Kind)==S.Before[1]) return false;
        TestTrue(TEXT("One more"),Held(P[1],Kind)==S.Before[1]+1);
        TestEqual(TEXT("All chairs"),Chairs(P),S.Total);
        // The other guest is sent home in the middle of it.
        S.Note(P);
        return TestTrue(TEXT("Asked"),Edits(P[2])->Place(*P[2].Player(),{Kind,S.B,0})==E::Asked);
    });
    Step(TEXT("Sent home from the phone"),[this,Party,Scene,&P,&S]
    {
        if (Layout(P[0])->IslandPiece(S.B).Item!=Kind) return false;
        P[0].PC()->TogglePhone();
        auto* Phone=P[0].PC()->Phone();
        const int32 Who=Id(P[2]);
        Click(P[0],TEXT("PhoneApp"),int32(ETownPhoneApp::Visitors));
        Click(P[0],TEXT("PhoneKickYes"),Who);
        TestTrue(TEXT("Not without the question"),!P[0].Get<UTownVisitorSubsystem>()->List()[1].bLeaving);
        Click(P[0],TEXT("PhoneKick"),Who);
        TestEqual(TEXT("Are you sure"),Phone->Doubt(),Who);
        Click(P[0],TEXT("PhoneKickNo"),Who);
        TestEqual(TEXT("No"),Phone->Doubt(),int32(INDEX_NONE));
        Click(P[0],TEXT("PhoneKick"),Who);
        Click(P[0],TEXT("PhoneKickYes"),Who);
        const auto List=P[0].Get<UTownVisitorSubsystem>()->List();
        const auto* Entry=List.FindByPredicate([Who](const FTownVisitor& V){ return V.Id==Who; });
        TestTrue(TEXT("Leaving"),Entry && Entry->bLeaving && !Entry->bMayEdit);
        P[0].PC()->TogglePhone();
        return true;
    });
    Step(TEXT("At home"),[Party,&P]{ return P[2].AtHome() && People(P[0])==2 && Quiet(P); });
    Step(TEXT("With everything in order"),[this,Party,Scene,&P,&S]
    {
        TestTrue(TEXT("Hears why"),P[2].Session()->TakeNotice().ToString().Contains(TEXT("그만 놀자")));
        TestTrue(TEXT("One chair left behind"),Held(P[2],Kind)==S.Before[2]-1 && Layout(P[0])->IslandPiece(S.B).Item==Kind);
        int32 Kept=0;
        for (const auto& Stack : P[2].Disk()->Personal.Bag) Kept+=Stack.Item==Kind ? Stack.Quantity : 0;
        TestEqual(TEXT("The same on disk"),Kept,Held(P[2],Kind));
        TestEqual(TEXT("All chairs"),Chairs(P),S.Total);
        TestTrue(TEXT("The other one stays"),P[1].Away());
        return TestTrue(TEXT("Knocks again"),Visit(P,2));
    });
    Step(TEXT("Not today"),[Party,&P]{ return !P[2].Session()->Notice().IsEmpty() && P[2].AtHome(); });
    Step(TEXT("Only that one"),[this,Party,Scene,Allow,&P,&S]
    {
        TestTrue(TEXT("The reason"),P[2].Session()->TakeNotice().ToString().Contains(TEXT("놀러 갈 수 없어요")));
        P[1].Session()->Leave();
        return true;
    });
    Step(TEXT("The other one goes too"),[Party,&P]{ return P[1].AtHome() && People(P[0])==1; });
    Step(TEXT("And returns"),[this,Party,&P]{ return TestTrue(TEXT("Knocks"),Visit(P,1)); });
    Step(TEXT("Welcome as before"),[this,Party,Scene,Allow,&P,&S]
    {
        if (!P[1].Away() || !See(P[0],P[1]) || !See(P[1],P[0])) return false;
        TestFalse(TEXT("The permission was for that visit"),MayEdit(P[1]) || UTownEditPassComponent::Allows(See(P[0],P[1])));
        return TestTrue(TEXT("Allowed again"),Allow(1,true));
    });
    Settle();
    Step(TEXT("A chair on a bad line"),[this,Party,Scene,&P,&S]
    {
        if (!MayEdit(P[1]) || !Known(P,1)) return false;
        S.Note(P);
        return TestTrue(TEXT("Asked"),Edits(P[1])->Place(*P[1].Player(),{Kind,S.D,0})==E::Asked);
    });
    // The bill is on its way, and the answer to it never arrives.
    Step(TEXT("The line is cut"),[Party,Scene,&P,&S]
    {
        if (Layout(P[0])->IslandPiece(S.D).Item!=Kind) return false;
        // What the engine does when it gives up on somebody.
        See(P[0],P[1])->GetNetConnection()->CleanUp();
        return true;
    });
    Step(TEXT("Thrown out"),[Party,&P]{ return P[1].AtHome() && People(P[0])==1; });
    Settle();
    Step(TEXT("Not lost"),[this,Party,Scene,&P,&S]
    {
        AddInfo(FString::Printf(TEXT("%d chairs of %d, the guest has %d of %d"),Chairs(P),S.Total,Held(P[1],Kind),S.Before[1]));
        TestTrue(TEXT("The chair stays"),Layout(P[0])->IslandPiece(S.D).Item==Kind && Chairs(P)>=S.Total);
        S.Total=Chairs(P);
        P[1].Session()->TakeNotice();
        return TestTrue(TEXT("Returns"),Visit(P,1));
    });
    Step(TEXT("There again"),[this,Party,Allow,&P]
    {
        if (!P[1].Away() || !See(P[0],P[1]) || !See(P[1],P[0])) return false;
        Slow(P[1],200);
        return TestTrue(TEXT("Allowed again"),Allow(1,true));
    });
    Settle();
    Step(TEXT("One more"),[this,Party,Scene,&P,&S]
    {
        if (!MayEdit(P[1]) || !Known(P,1)) return false;
        S.Note(P);
        return TestTrue(TEXT("Asked"),Edits(P[1])->Place(*P[1].Player(),{Kind,S.C,0})==E::Asked);
    });
    Step(TEXT("The island closes"),[Party,Scene,&P,&S]
    {
        if (Layout(P[0])->IslandPiece(S.C).Item!=Kind) return false;
        P[0].Session()->Close();
        return true;
    });
    Step(TEXT("Home"),[Party,&P]{ return !P[0].Session()->IsOpen() && P[1].AtHome(); });
    Step(TEXT("Counted"),[this,Party,Scene,&P,&S]
    {
        TestTrue(TEXT("One chair left behind"),Held(P[1],Kind)==S.Before[1]-1 && Layout(P[0])->IslandPiece(S.C).Item==Kind);
        TestEqual(TEXT("All chairs"),Chairs(P),S.Total);
        return true;
    });
    CloseWindows(this,Party);
    return true;
}
#endif
