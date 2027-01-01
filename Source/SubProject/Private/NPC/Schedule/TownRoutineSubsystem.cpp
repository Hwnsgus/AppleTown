#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Core/Character/TownLook.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/GAS/TownRestAbility.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Inventory/TownItems.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "NPC/Dialogue/TownDialogue.h"
#include "NPC/Personality/TownResidentData.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Object/Building/TownCafe.h"
#include "Object/Building/TownDoor.h"
#include "Object/Building/TownDoorLeaf.h"
#include "Object/Building/TownStall.h"
#include "Object/Collectible/TownPond.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Housing/TownRoomSubsystem.h"

#define LOCTEXT_NAMESPACE "TownRoutine"

namespace
{
// How a body fits each piece, in centimetres from its centre. +X is the front of every piece.
struct FFurnitureUse
{
    FName Item;
    bool bLie;
    float Height;
    float Forward;
    TArray<float,TInlineAllocator<2>> Seats;
};

const FFurnitureUse* UseOf(FName Item)
{
    static const FFurnitureUse Uses[]={
        {TownItems::Chair,false,55.f,8.f,{0.f}},
        {TownItems::Bench,false,50.f,9.f,{-38.f,38.f}},
        {TownItems::Stool,false,49.f,2.f,{0.f}},
        {TownItems::Sofa,false,55.f,13.f,{-34.f,34.f}},
        {TownItems::ShellSeat,false,48.f,10.f,{0.f}},
        {TownItems::Deckchair,false,39.f,14.f,{0.f}},
        {TownItems::MoonBed,true,72.f,0.f,{-39.f,39.f}},
        {TownItems::Bed,true,66.f,0.f,{0.f}}};
    for (const auto& Use : Uses) if (Use.Item==Item) return &Use;
    return nullptr;
}

FText Words(ETownErrand Errand,ETownPersonality Who)
{
    const bool bGrumpy=Who==ETownPersonality::Grumpy;
    switch (Errand)
    {
    case ETownErrand::Social: return LOCTEXT("Chat","있잖아, 있잖아!");
    case ETownErrand::Seat: return bGrumpy ? LOCTEXT("SitGrumpy","흥, 앉을 만하네") : LOCTEXT("Sit","휴, 좋다");
    case ETownErrand::Pond: return LOCTEXT("Pond","물결 예쁘다…");
    case ETownErrand::Market: return bGrumpy ? LOCTEXT("ShopGrumpy","살 건 없는데…") : LOCTEXT("Shop","오늘은 뭐가 있나?");
    case ETownErrand::Cafe: return bGrumpy ? LOCTEXT("CafeGrumpy","…냄새는 괜찮군") : LOCTEXT("Cafe","음, 좋은 냄새!");
    case ETownErrand::Admire: case ETownErrand::Lamp:
        return bGrumpy ? LOCTEXT("LookGrumpy","흐음…") : LOCTEXT("Look","오오…");
    default: return FText::GetEmpty();
    }
}

// What a host does next while a guest is around.
enum class EHomeLife : uint8 { Sit, Look, Chat, Wander };

TConstArrayView<EHomeLife> HomeLife(ETownPersonality Who)
{
    using E=EHomeLife;
    static const E Lazy[]={E::Sit,E::Sit,E::Sit,E::Look,E::Chat},Diligent[]={E::Look,E::Look,E::Wander,E::Wander,E::Chat},
        Chatty[]={E::Chat,E::Chat,E::Chat,E::Sit,E::Wander},Grumpy[]={E::Sit,E::Sit,E::Look,E::Wander},
        Shy[]={E::Look,E::Wander,E::Sit,E::Look,E::Chat};
    switch (Who)
    {
    case ETownPersonality::Lazy: return Lazy;
    case ETownPersonality::Diligent: return Diligent;
    case ETownPersonality::Chatty: return Chatty;
    case ETownPersonality::Grumpy: return Grumpy;
    default: return Shy;
    }
}

FText Greeting(ETownPersonality Who)
{
    switch (Who)
    {
    case ETownPersonality::Lazy: return LOCTEXT("HelloLazy","왔어? 편하게 있어~");
    case ETownPersonality::Diligent: return LOCTEXT("HelloDiligent","어서 와! 방금 치웠어.");
    case ETownPersonality::Chatty: return LOCTEXT("HelloChatty","우와, 놀러 왔구나!");
    case ETownPersonality::Grumpy: return LOCTEXT("HelloGrumpy","…신발은 털고 들어와.");
    default: return LOCTEXT("HelloShy","아, 안녕… 어서 와.");
    }
}

FText Company(ETownPersonality Who)
{
    switch (Who)
    {
    case ETownPersonality::Lazy: return LOCTEXT("NearLazy","같이 뒹굴래?");
    case ETownPersonality::Diligent: return LOCTEXT("NearDiligent","뭐 필요한 거 있어?");
    case ETownPersonality::Chatty: return LOCTEXT("NearChatty","있지, 뭐 보고 있어?");
    case ETownPersonality::Grumpy: return LOCTEXT("NearGrumpy","…뭐 찾아?");
    default: return LOCTEXT("NearShy","저기… 심심하지 않아?");
    }
}
}

TConstArrayView<ETownErrand> UTownRoutineSubsystem::Plan(ETownPersonality Personality,ETownPhase Phase)
{
    using E=ETownErrand;
    // Home comes first only for those who are in for the whole quarter. See IsAwake.
    static const E Home[]={E::Home};
    static const E LazyDay[]={E::Nap,E::Nap,E::Stroll},LazyEvening[]={E::Cafe,E::Seat,E::Market,E::Home};
    static const E DiligentMorning[]={E::Stroll,E::Cafe,E::Market},DiligentDay[]={E::Admire,E::Admire,E::Stroll},
        DiligentEvening[]={E::Seat,E::Seat,E::Stroll,E::Home};
    static const E ChattyMorning[]={E::Social,E::Social,E::Market},ChattyDay[]={E::Social,E::Social,E::Cafe},
        ChattyEvening[]={E::Seat,E::Social,E::Home};
    static const E GrumpyDay[]={E::Yard},GrumpyEvening[]={E::Cafe,E::Admire,E::Market},GrumpyNight[]={E::Lamp,E::Lamp,E::Stroll};
    static const E ShyMorning[]={E::Yard},ShyDay[]={E::Pond,E::Yard,E::Home},ShyEvening[]={E::Quiet,E::Home};
    using P=ETownPhase;
    switch (Personality)
    {
    case ETownPersonality::Lazy:
        return Phase==P::Afternoon ? MakeArrayView(LazyDay) : Phase==P::Evening ? MakeArrayView(LazyEvening) : MakeArrayView(Home);
    case ETownPersonality::Diligent:
        return Phase==P::Morning ? MakeArrayView(DiligentMorning) : Phase==P::Afternoon ? MakeArrayView(DiligentDay) :
            Phase==P::Evening ? MakeArrayView(DiligentEvening) : MakeArrayView(Home);
    case ETownPersonality::Chatty:
        return Phase==P::Morning ? MakeArrayView(ChattyMorning) : Phase==P::Afternoon ? MakeArrayView(ChattyDay) :
            Phase==P::Evening ? MakeArrayView(ChattyEvening) : MakeArrayView(Home);
    case ETownPersonality::Grumpy:
        return Phase==P::Afternoon ? MakeArrayView(GrumpyDay) : Phase==P::Evening ? MakeArrayView(GrumpyEvening) :
            Phase==P::Night ? MakeArrayView(GrumpyNight) : MakeArrayView(Home);
    case ETownPersonality::Shy:
        return Phase==P::Morning ? MakeArrayView(ShyMorning) : Phase==P::Afternoon ? MakeArrayView(ShyDay) :
            Phase==P::Evening ? MakeArrayView(ShyEvening) : MakeArrayView(Home);
    default: return Home;
    }
}

bool UTownRoutineSubsystem::IsBedtime(ETownPersonality Personality,ETownPhase Phase)
{
    return Phase==ETownPhase::Night ? !IsAwake(Personality,Phase) :
        Phase==ETownPhase::Morning && Personality==ETownPersonality::Lazy;
}

bool UTownRoutineSubsystem::IsHome(const ATownNPCCharacter& Resident) const
{
    return Resident.Routine->Stance()==ETownStance::Indoors;
}

bool UTownRoutineSubsystem::IsAsleepAtHome(const ATownNPCCharacter& Resident) const
{
    if (!IsHome(Resident)) return false;
    // With a guest in the room their own state is the truth. Otherwise nobody sees them, and the hour decides.
    return Resident.Routine->HasGuest() ? Resident.GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Asleep) :
        IsBedtime(Resident.Resident->Personality,GetWorld()->GetSubsystem<UTownClockSubsystem>()->Phase());
}

float UTownRoutineSubsystem::Pace(ETownPersonality Personality)
{
    switch (Personality)
    {
    case ETownPersonality::Lazy: return 95.f;
    case ETownPersonality::Diligent: return 190.f;
    case ETownPersonality::Chatty: return 175.f;
    case ETownPersonality::Shy: return 150.f;
    default: return 140.f;
    }
}

TArray<ATownNPCCharacter*> UTownRoutineSubsystem::Residents() const
{
    return GetWorld()->GetSubsystem<UTownNeighborSubsystem>()->Residents();
}

UTownDecorationSubsystem& UTownRoutineSubsystem::Decoration() const
{
    return *GetWorld()->GetSubsystem<UTownDecorationSubsystem>();
}

double UTownRoutineSubsystem::Now() const { return GetWorld()->GetTimeSeconds(); }
double UTownRoutineSubsystem::Soon(float Min,float Max) { return Now()+Random.FRandRange(Min,Max); }

TStatId UTownRoutineSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UTownRoutineSubsystem,STATGROUP_Tickables);
}

void UTownRoutineSubsystem::Start()
{
    auto* Grid=Decoration().IslandGrid();
    if (bRunning || !Grid) return;
    Random.GenerateNewSeed();
    Map.Build(*GetWorld(),*Grid,Decoration());
    Doors.Reset();
    for (TActorIterator<ATownDoor> It(GetWorld());It;++It)
        if (!It->bExit && !It->Address.IsNone()) Doors.Add(It->Address,*It);
    Known.Reset();
    for (const auto& Piece : Decoration().Pieces(NAME_None)) Known.Add(Piece.Cell,Piece);

    auto* Clock=GetWorld()->GetSubsystem<UTownClockSubsystem>();
    Clock->OnPhaseChanged.AddUObject(this,&ThisClass::OnPhase);
    Clock->OnSkipped.AddUObject(this,&ThisClass::OnSkipped);
    Decoration().OnChanged.AddUObject(this,&ThisClass::OnLayout);
    auto* Rooms=GetWorld()->GetSubsystem<UTownRoomSubsystem>();
    Rooms->OnOccupied.AddUObject(this,&ThisClass::OnOccupied);
    Rooms->OnEmptied.AddUObject(this,&ThisClass::OnEmptied);
    bRunning=true;
    for (auto* Resident : Residents())
    {
        Resident->GetCharacterMovement()->MaxWalkSpeed=Pace(Resident->Resident->Personality);
        if (Plan(Resident->Resident->Personality,Clock->Phase())[0]==ETownErrand::Home) Send(*Resident,ETownErrand::Home,true);
        else Resident->Routine->Arrive(ETownStance::Idle,Soon(7,16),NAME_None);
    }
}

void UTownRoutineSubsystem::Stop()
{
    if (!bRunning) return;
    bRunning=false;
    if (auto* Clock=GetWorld()->GetSubsystem<UTownClockSubsystem>())
    {
        Clock->OnPhaseChanged.RemoveAll(this);
        Clock->OnSkipped.RemoveAll(this);
    }
    if (auto* Layout=GetWorld()->GetSubsystem<UTownDecorationSubsystem>()) Layout->OnChanged.RemoveAll(this);
    if (auto* Rooms=GetWorld()->GetSubsystem<UTownRoomSubsystem>())
    {
        Rooms->OnOccupied.RemoveAll(this);
        Rooms->OnEmptied.RemoveAll(this);
    }
    Map.Reset();
    Homes.Reset();
    Doors.Reset();
    Known.Reset();
}

void UTownRoutineSubsystem::Deinitialize()
{
    Stop();
    Super::Deinitialize();
}

void UTownRoutineSubsystem::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    GetWorld()->GetSubsystem<UTownNeighborSubsystem>()->TickConversations(Now());
    for (auto* Resident : Residents())
    {
        Step(*Resident);
        if (Resident->Routine->HasGuest()) Watch(*Resident,DeltaTime);
    }
}

void UTownRoutineSubsystem::Step(ATownNPCCharacter& Resident)
{
    auto& Routine=*Resident.Routine;
    if (Resident.GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Talking))
    {
        // A conversation pauses the errand. Leave the player a moment before walking off.
        if (Routine.Stance()==ETownStance::Walking) Resident.GetCharacterMovement()->StopMovementImmediately();
        else Routine.SetDeadline(FMath::Max(Routine.Deadline(),Now()+4.));
        return;
    }
    if (Routine.Stance()==ETownStance::Away) return;
    if (Routine.HasGuest() && !Routine.Route().IsEmpty())
    {
        WalkAtHome(Resident);
        return;
    }
    if (Routine.Stance()!=ETownStance::Walking)
    {
        if (Now()<Routine.Deadline()) return;
        if (Routine.HasGuest()) TurnIn(Resident);
        else Decide(Resident,false);
        return;
    }
    FVector Waypoint;
    const FVector Feet=Resident.GetActorLocation();
    if (!Routine.Next(Feet,Waypoint))
    {
        if (Routine.Errand()==ETownErrand::Home && GoToDoor(Resident)) return;
        Reach(Resident);
        return;
    }
    const bool bClosed=!Map.IsOpen(Map.CellAt(Waypoint));
    if (bClosed || Routine.IsStuck(Feet,Now()))
    {
        TArray<FVector> Route;
        const FIntPoint Goal=Map.CellAt(Routine.Route().Last());
        if (Routine.Retries()<3 && Map.Find(Feet,Goal,Route)) Routine.Reroute(MoveTemp(Route));
        else
        {
            Routine.Release();
            Routine.Arrive(ETownStance::Idle,Soon(2,5),NAME_None);
        }
        return;
    }
    Resident.AddMovementInput((Waypoint-Feet).GetSafeNormal2D());
}

void UTownRoutineSubsystem::Decide(ATownNPCCharacter& Resident,bool bInstant)
{
    const auto Phase=GetWorld()->GetSubsystem<UTownClockSubsystem>()->Phase();
    const auto Options=Plan(Resident.Resident->Personality,Phase);
    const auto First=Options[Random.RandRange(0,Options.Num()-1)];
    if (Resident.Routine->Stance()==ETownStance::Indoors && First==ETownErrand::Home)
    {
        Resident.Routine->SetDeadline(Soon(30,60));
        return;
    }
    if (Send(Resident,First,bInstant)) return;
    if (First==ETownErrand::Nap || First==ETownErrand::Home)
    {
        // Nowhere to lie down, or fenced in on every side. Sleep right here on the grass.
        if (Resident.Routine->Stance()==ETownStance::Indoors)
        {
            const auto* Door=Doors.FindRef(Resident.Resident->Address).Get();
            if (!Door) return;
            GetUp(Resident,Door->Landing());
        }
        RestOnGround(Resident,true);
        return;
    }
    if (First!=ETownErrand::Stroll && Send(Resident,ETownErrand::Stroll,bInstant)) return;
    Resident.Routine->SetDeadline(Soon(5,10));
}

bool UTownRoutineSubsystem::Beside(const ATownNPCCharacter& Resident,const FTownFurnishing& Piece,FPlanStop& Stop) const
{
    const auto* Home=Resident.Routine->HasGuest() ? Homes.Find(Resident.Resident->Address) : nullptr;
    const auto& Ground=Home ? *Home : Map;
    const FTransform Pose=Decoration().PieceTransform(Home ? Resident.Resident->Address : FName(),Piece);
    const FVector Front=Pose.GetUnitAxis(EAxis::X);
    const FIntPoint Size=Piece.Size();
    double Best=-TNumericLimits<double>::Max();
    for (int32 Y=-1;Y<=Size.Y;++Y)
        for (int32 X=-1;X<=Size.X;++X)
        {
            const FIntPoint Cell=Piece.Cell+FIntPoint(X,Y);
            // Leave the footprint itself free even after the piece is gone, so it can be put straight back.
            const bool bInside=X>=0 && Y>=0 && X<Size.X && Y<Size.Y;
            if (bInside || !Ground.IsOpen(Cell)) continue;
            const FVector Offset=Ground.Center(Cell)-Pose.GetLocation();
            const double Score=(Offset.GetSafeNormal2D()|Front)*300.-Offset.Size2D()-
                .1*FVector::Dist2D(Ground.Center(Cell),Resident.GetActorLocation());
            if (Score<=Best) continue;
            Best=Score;
            Stop.Cell=Cell;
        }
    Stop.Piece=Piece;
    return Stop.Cell.X>=0;
}

bool UTownRoutineSubsystem::ChooseSeat(const ATownNPCCharacter& Resident,bool bNap,FPlanStop& Stop)
{
    struct FOption
    {
        FTownFurnishing Piece;
        int32 Seat;
        double Distance;
    };
    TArray<FOption> Options;
    const auto Others=Residents();
    for (const auto& Piece : Decoration().Pieces(NAME_None))
    {
        const auto* Use=UseOf(Piece.Item);
        if (!Use || (Use->bLie && !bNap)) continue;
        for (int32 Seat=0;Seat<Use->Seats.Num();++Seat)
        {
            const bool bTaken=Others.ContainsByPredicate([&](const ATownNPCCharacter* Other)
            {
                return Other!=&Resident && Other->Routine->Target()==Piece && Other->Routine->Seat()==Seat;
            });
            if (bTaken) continue;
            double Distance=FVector::Dist2D(Resident.GetActorLocation(),Map.Center(Piece.Cell));
            // A sleepy resident gladly walks further for a real bed.
            if (Use->bLie) Distance-=1500.;
            Options.Add({Piece,Seat,Distance});
        }
    }
    Options.Sort([](const FOption& A,const FOption& B){ return A.Distance<B.Distance; });
    if (Options.IsEmpty()) return false;
    const auto& Pick=Options[Random.RandRange(0,FMath::Min(3,Options.Num())-1)];
    Stop.Seat=Pick.Seat;
    return Beside(Resident,Pick.Piece,Stop);
}

bool UTownRoutineSubsystem::ChooseSight(const ATownNPCCharacter& Resident,FName Only,FPlanStop& Stop)
{
    auto Options=Decoration().Pieces(NAME_None).FilterByPredicate([Only](const FTownFurnishing& Piece)
    {
        return Only.IsNone() || Piece.Item==Only;
    });
    return !Options.IsEmpty() && Beside(Resident,Options[Random.RandRange(0,Options.Num()-1)],Stop);
}

bool UTownRoutineSubsystem::Choose(const ATownNPCCharacter& Resident,ETownErrand Errand,FPlanStop& Stop)
{
    const FIntPoint Here=Map.CellAt(Resident.GetActorLocation());
    const auto* Grid=Decoration().IslandGrid();
    const FIntPoint Middle=Grid->Dimensions/2;
    const auto* Door=Doors.FindRef(Resident.Resident->Address).Get();
    switch (Errand)
    {
    case ETownErrand::Home:
        if (!Door) return false;
        Stop.Cell=Map.CellAt(Door->Landing());
        return true;
    case ETownErrand::Yard:
        return Door && Map.FindOpenNear(Map.CellAt(Door->Landing())+FIntPoint(0,2),4,Random,Stop.Cell);
    case ETownErrand::Stroll:
        // Half the walks stay near the square, where the player usually is.
        return Map.FindOpenNear(Random.FRand()<.5f ? Middle : Here,Random.FRand()<.5f ? 7 : 13,Random,Stop.Cell);
    case ETownErrand::Quiet:
    {
        double Best=-1;
        for (int32 Attempt=0;Attempt<8;++Attempt)
        {
            FIntPoint Cell;
            if (!Map.FindOpenNear(Middle,22,Random,Cell)) continue;
            double Nearest=TNumericLimits<double>::Max();
            for (const auto* Other : Residents())
                if (Other!=&Resident) Nearest=FMath::Min(Nearest,FVector::Dist2D(Other->GetActorLocation(),Map.Center(Cell)));
            if (Nearest<=Best) continue;
            Best=Nearest;
            Stop.Cell=Cell;
        }
        return Best>=0;
    }
    case ETownErrand::Social:
    {
        TArray<ATownNPCCharacter*> Friends;
        for (auto* Other : Residents())
            if (Other!=&Resident && !Other->Routine->IsInside()) Friends.Add(Other);
        if (Friends.IsEmpty()) return false;
        const FIntPoint There=Map.CellAt(Friends[Random.RandRange(0,Friends.Num()-1)]->GetActorLocation());
        const FIntPoint Around[]={{1,0},{-1,0},{0,1},{0,-1},{1,1},{-1,1}};
        for (const FIntPoint Offset : Around)
            if (Map.IsOpen(There+Offset))
            {
                Stop.Cell=There+Offset;
                return true;
            }
        return false;
    }
    case ETownErrand::Pond:
    {
        TActorIterator<ATownPond> Pond(GetWorld());
        return Pond && Map.FindOpenNear(Map.CellAt(Pond->GetActorLocation()),4,Random,Stop.Cell);
    }
    case ETownErrand::Market:
    {
        TActorIterator<ATownStall> Stall(GetWorld());
        // Beside the spot kept free for the player.
        return Stall && Map.FindOpenNear(Map.CellAt(Stall->Landing())+FIntPoint(Random.FRand()<.5f ? -1 : 1,0),1,Random,Stop.Cell);
    }
    case ETownErrand::Cafe:
    {
        TActorIterator<ATownCafe> Cafe(GetWorld());
        // Behind the row where customers with a ticket stand.
        return Cafe && Map.FindOpenNear(Map.CellAt(Cafe->CustomerSpot(1)+Cafe->GetActorForwardVector()*200.),1,Random,Stop.Cell);
    }
    case ETownErrand::Seat: return ChooseSeat(Resident,false,Stop);
    case ETownErrand::Nap: return ChooseSeat(Resident,true,Stop);
    case ETownErrand::Admire: return ChooseSight(Resident,NAME_None,Stop);
    case ETownErrand::Lamp: return ChooseSight(Resident,TownItems::Lamp,Stop);
    default: return false;
    }
}

bool UTownRoutineSubsystem::Send(ATownNPCCharacter& Resident,ETownErrand Errand,bool bInstant)
{
    FPlanStop Stop;
    return bRunning && Resident.Routine->Stance()!=ETownStance::Away && Choose(Resident,Errand,Stop) && Visit(Resident,Errand,Stop,false,bInstant);
}

bool UTownRoutineSubsystem::SendTo(ATownNPCCharacter& Resident,ETownErrand Errand,const FVector& Spot,bool bInstant)
{
    FPlanStop Stop;
    Stop.Cell=Map.CellAt(Spot);
    return bRunning && Resident.Routine->Stance()!=ETownStance::Away && Map.IsOpen(Stop.Cell) && Visit(Resident,Errand,Stop,false,bInstant);
}

bool UTownRoutineSubsystem::Visit(ATownNPCCharacter& Resident,ETownErrand Errand,const FPlanStop& Stop,bool bCurious,bool bInstant)
{
    auto& Routine=*Resident.Routine;
    auto* Door=Doors.FindRef(Resident.Resident->Address).Get();
    const bool bInside=Routine.Stance()==ETownStance::Indoors;
    if (bInside && !Door) return false;
    const FVector From=bInside ? Door->Landing() : StandingSpot(Resident);
    TArray<FVector> Route;
    if (!Map.Find(From,Stop.Cell,Route)) return false;
    if (Routine.Stance()!=ETownStance::Walking && Routine.Stance()!=ETownStance::Idle) GetUp(Resident,From);
    if (bInstant)
    {
        const FVector End=Route.Last();
        GetUp(Resident,End);
        Route={End};
    }
    else if (bInside && ATownDoorLeaf::Hold(*Door,.7f))
    {
        // Out through the door first, then on along the way.
        const FVector Step=ATownDoorLeaf::Step(*Door);
        Resident.SetActorLocation(FVector(Step.X,Step.Y,Resident.GetActorLocation().Z),false,nullptr,ETeleportType::TeleportPhysics);
        Resident.SetActorRotation(Door->GetActorRotation());
        Route.Insert(From,0);
    }
    Routine.SetOut(Errand,MoveTemp(Route),Stop.Piece,Stop.Seat,bCurious);
    if (bInstant) Reach(Resident);
    return true;
}

void UTownRoutineSubsystem::Reach(ATownNPCCharacter& Resident)
{
    auto& Routine=*Resident.Routine;
    const auto Errand=Routine.Errand();
    const auto Piece=Routine.Target();
    const auto Who=Resident.Resident->Personality;
    Resident.GetCharacterMovement()->StopMovementImmediately();
    if (Errand==ETownErrand::Home)
    {
        GoIndoors(Resident);
        return;
    }
    if (Errand==ETownErrand::Seat || Errand==ETownErrand::Nap)
    {
        const bool bNap=Errand==ETownErrand::Nap;
        if (Decoration().IslandPiece(Piece.Cell)==Piece && Rest(Resident,NAME_None,Piece,Routine.Seat(),bNap))
        {
            Routine.Arrive(ETownStance::Resting,Soon(70,170),Piece.Item);
            if (!bNap) Routine.Say(Words(Errand,Who),Now()+4.);
            return;
        }
        Routine.Release();
        Routine.Arrive(ETownStance::Idle,Soon(2,4),NAME_None);
        return;
    }
    if (!Piece.Item.IsNone() && Decoration().IslandPiece(Piece.Cell)==Piece)
    {
        FaceTo(Resident,Decoration().PieceTransform(NAME_None,Piece).GetLocation());
        const bool bNew=Routine.IsCurious();
        Routine.Arrive(ETownStance::Idle,Soon(18,38),bNew ? TownTopics::New : Piece.Item);
        Routine.Say(bNew ? LOCTEXT("New","어, 새로 생겼네!") : Words(Errand,Who),Now()+4.);
        return;
    }
    if (Errand==ETownErrand::Social)
    {
        for (auto* Other : Residents())
        {
            if (Other==&Resident || Other->Routine->IsInside() ||
                FVector::Dist2D(Other->GetActorLocation(),Resident.GetActorLocation())>230.) continue;
            FaceTo(Resident,Other->GetActorLocation());
            auto* ASC=Other->GetAbilitySystemComponent();
            if (!ASC->HasMatchingGameplayTag(TownTags::Asleep) && !ASC->HasMatchingGameplayTag(TownTags::Talking))
                // Hands the whole exchange to the subsystem that owns a conversation's topic and turn order.
                GetWorld()->GetSubsystem<UTownNeighborSubsystem>()->StartConversation(Resident,*Other);
            else
                Routine.Say(Words(Errand,Who),Now()+4.);
            break;
        }
    }
    if (Errand==ETownErrand::Market)
    {
        if (TActorIterator<ATownStall> Stall(GetWorld()); Stall) FaceTo(Resident,Stall->GetActorLocation());
        Routine.Say(Words(Errand,Who),Now()+4.);
        Routine.Arrive(ETownStance::Idle,Soon(12,32),TownTopics::Market);
        return;
    }
    if (Errand==ETownErrand::Cafe)
    {
        if (TActorIterator<ATownCafe> Cafe(GetWorld()); Cafe)
            Resident.SetActorRotation((-Cafe->GetActorForwardVector()).Rotation());
        Routine.Say(Words(Errand,Who),Now()+4.);
        Routine.Arrive(ETownStance::Idle,Soon(12,32),TownTopics::Cafe);
        return;
    }
    if (Errand==ETownErrand::Trade)
    {
        // The business subsystem opens the door for them.
        Routine.Arrive(ETownStance::Idle,Now()+15.,NAME_None);
        return;
    }
    if (Errand==ETownErrand::Pond)
    {
        if (TActorIterator<ATownPond> Pond(GetWorld()); Pond) FaceTo(Resident,Pond->GetActorLocation());
        Routine.Say(Words(Errand,Who),Now()+4.);
    }
    Routine.Arrive(ETownStance::Idle,Soon(12,32),NAME_None);
}

FVector UTownRoutineSubsystem::StandingSpot(const ATownNPCCharacter& Resident) const
{
    // Somebody sitting on a two-cell bench gets up on its free side.
    const auto& Routine=*Resident.Routine;
    FPlanStop Stop;
    if (Routine.Stance()==ETownStance::Resting && !Routine.Target().Item.IsNone() &&
        Beside(Resident,Routine.Target(),Stop)) return Map.Center(Stop.Cell);
    return Resident.GetActorLocation();
}

void UTownRoutineSubsystem::FaceTo(ATownNPCCharacter& Resident,const FVector& Point) const
{
    const FVector Direction=(Point-Resident.GetActorLocation()).GetSafeNormal2D();
    if (!Direction.IsNearlyZero()) Resident.SetActorRotation(Direction.Rotation());
}

void UTownRoutineSubsystem::Hold(ATownNPCCharacter& Resident,const FVector& Location,const FRotator& Facing)
{
    Resident.GetCharacterMovement()->StopMovementImmediately();
    Resident.GetCharacterMovement()->DisableMovement();
    Resident.SetActorEnableCollision(false);
    Resident.SetActorLocationAndRotation(Location,Facing,false,nullptr,ETeleportType::TeleportPhysics);
}

void UTownRoutineSubsystem::GetUp(ATownNPCCharacter& Resident,const FVector& Ground)
{
    auto* ASC=Resident.GetAbilitySystemComponent();
    ASC->CancelAbility(GetMutableDefault<UTownSitAbility>());
    ASC->CancelAbility(GetMutableDefault<UTownLieAbility>());
    ASC->SetLooseGameplayTagCount(TownTags::Asleep,0);
    Resident.DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    const double Half=Resident.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    Resident.SetActorLocationAndRotation(FVector(Ground.X,Ground.Y,Half+3.),FRotator(0,Resident.GetActorRotation().Yaw,0),
        false,nullptr,ETeleportType::TeleportPhysics);
    Resident.SetActorHiddenInGame(false);
    Resident.SetActorEnableCollision(true);
    Resident.TalkPoint->bEnabled=true;
    Resident.GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    Resident.Routine->SetGuest(false);
    Resident.Routine->Release();
    Resident.Routine->Say(FText::GetEmpty(),0);
    Resident.Routine->Arrive(ETownStance::Idle,Now(),NAME_None);
}

bool UTownRoutineSubsystem::Rest(ATownNPCCharacter& Resident,FName Address,const FTownFurnishing& Piece,int32 Seat,bool bSleep)
{
    const auto* Use=UseOf(Piece.Item);
    auto* Furniture=Decoration().PieceActor(Address,Piece.Cell);
    if (!Use || !Furniture || !Use->Seats.IsValidIndex(Seat)) return false;
    auto* ASC=Resident.GetAbilitySystemComponent();
    const TSubclassOf<UGameplayAbility> Ability=Use->bLie ? TSubclassOf<UGameplayAbility>(UTownLieAbility::StaticClass()) :
        TSubclassOf<UGameplayAbility>(UTownSitAbility::StaticClass());
    if (!ASC->TryActivateAbilityByClass(Ability)) return false;
    const FTransform Pose=Decoration().PieceTransform(Address,Piece);
    const float Scale=Resident.Look.IsValid() ? Resident.Look->Scale : 1.f;
    const double Raise=Use->bLie ? Use->Height+17. : Use->Height-35.*Scale;
    FVector Location=Pose.TransformPosition(FVector(Use->Forward,Use->Seats[Seat],0));
    Location.Z+=Resident.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+Raise;
    Hold(Resident,Location,Pose.Rotator());
    Resident.AttachToActor(Furniture,FAttachmentTransformRules::KeepWorldTransform);
    ASC->SetLooseGameplayTagCount(TownTags::Asleep,bSleep ? 1 : 0);
    return true;
}

void UTownRoutineSubsystem::RestOnGround(ATownNPCCharacter& Resident,bool bSleep)
{
    auto* ASC=Resident.GetAbilitySystemComponent();
    if (!ASC->TryActivateAbilityByClass(UTownSitAbility::StaticClass()))
    {
        Resident.Routine->SetDeadline(Soon(30,60));
        return;
    }
    const double Half=Resident.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    FVector Location=Resident.GetActorLocation();
    Location.Z=Half-22.;
    Hold(Resident,Location,Resident.GetActorRotation());
    ASC->SetLooseGameplayTagCount(TownTags::Asleep,bSleep ? 1 : 0);
    Resident.Routine->Release();
    Resident.Routine->Arrive(ETownStance::Resting,Soon(60,140),NAME_None);
}

bool UTownRoutineSubsystem::GoToDoor(ATownNPCCharacter& Resident)
{
    auto* Door=Doors.FindRef(Resident.Resident->Address).Get();
    const auto* Leaf=Door ? ATownDoorLeaf::Hold(*Door,.3f) : nullptr;
    if (!Leaf) return false;
    const FVector Way=(ATownDoorLeaf::Step(*Door)-Resident.GetActorLocation())*FVector(1,1,0);
    // Somebody may stand in the way. Nobody waits at their own door for long.
    if ((Way.Size()<16. && Leaf->Opening()>=1.f) || Leaf->GetGameTimeSinceCreation()>1.1f) return false;
    if (Way.Size()>=16.) Resident.AddMovementInput(Way.GetSafeNormal());
    return true;
}

void UTownRoutineSubsystem::GoIndoors(ATownNPCCharacter& Resident)
{
    const auto* Door=Doors.FindRef(Resident.Resident->Address).Get();
    const FVector Place=Door ? Door->Landing() : Resident.GetActorLocation();
    Hold(Resident,FVector(Place.X,Place.Y,Resident.GetActorLocation().Z),Resident.GetActorRotation());
    Resident.SetActorHiddenInGame(true);
    Resident.TalkPoint->bEnabled=false;
    Resident.Routine->Release();
    // Somebody who comes home in the middle of the day stays for a while.
    const bool bBed=IsBedtime(Resident.Resident->Personality,GetWorld()->GetSubsystem<UTownClockSubsystem>()->Phase());
    Resident.Routine->Arrive(ETownStance::Indoors,bBed ? Soon(30,60) : Soon(90,180),NAME_None);
    if (GetWorld()->GetSubsystem<UTownRoomSubsystem>()->IsOccupied(Resident.Resident->Address)) Welcome(Resident);
}

void UTownRoutineSubsystem::Welcome(ATownNPCCharacter& Resident)
{
    const FName Address=Resident.Resident->Address;
    const auto* Grid=GetWorld()->GetSubsystem<UTownRoomSubsystem>()->GridOf(Address);
    if (Address.IsNone() || !Grid) return;
    const auto Phase=GetWorld()->GetSubsystem<UTownClockSubsystem>()->Phase();
    const bool bSleepy=IsBedtime(Resident.Resident->Personality,Phase);
    Resident.SetActorHiddenInGame(false);
    Resident.TalkPoint->bEnabled=true;
    Resident.Routine->SetGuest(true);
    Resident.Routine->Arrive(ETownStance::Indoors,Soon(6,11),TownTopics::AtHome);
    Homes.FindOrAdd(Address).Build(*GetWorld(),*Grid,Decoration(),Address);
    if (!bSleepy) Resident.Routine->Say(Greeting(Resident.Resident->Personality),Now()+4.);

    // Use what the player furnished: a bed when sleepy, otherwise any seat.
    const auto Pieces=Decoration().Pieces(Address);
    for (const bool bBed : {true,false})
    {
        if (bBed && !bSleepy) continue;
        for (const auto& Piece : Pieces)
        {
            const auto* Use=UseOf(Piece.Item);
            if (!Use || Use->bLie!=bBed || !Rest(Resident,Address,Piece,0,bSleepy)) continue;
            Resident.Routine->SetOut(ETownErrand::Home,{},Piece,0,false);
            Resident.Routine->Arrive(ETownStance::Indoors,Soon(9,16),TownTopics::AtHome);
            return;
        }
    }
    const FIntPoint Size=Grid->Dimensions;
    for (const FIntPoint Offset : {FIntPoint(0,-1),FIntPoint(-1,-1),FIntPoint(1,-1),FIntPoint(-2,0),FIntPoint(2,0),FIntPoint(0,-3),FIntPoint(-3,-2),FIntPoint(3,-2)})
    {
        const FIntPoint Cell=Size/2+Offset;
        if (Cell.GetMin()<0 || Cell.X>=Size.X || Cell.Y>=Size.Y || !Decoration().PieceAt(Address,Cell).Item.IsNone()) continue;
        const FVector Spot=Grid->CellCenter(Cell);
        const double Half=Resident.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        // Without a bed, a sleepy host dozes off sitting on the floor.
        const bool bFloor=bSleepy && Resident.GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownSitAbility::StaticClass());
        Hold(Resident,FVector(Spot.X,Spot.Y,Spot.Z+Half+(bFloor ? -22. : 1.)),FRotator(0,180,0));
        // Movement stays off, but nobody should walk through the host.
        Resident.SetActorEnableCollision(true);
        Resident.GetAbilitySystemComponent()->SetLooseGameplayTagCount(TownTags::Asleep,bSleepy ? 1 : 0);
        if (const auto* Guest=bSleepy ? nullptr : GuestOf(Resident)) FaceTo(Resident,Guest->GetActorLocation());
        return;
    }
    // Every spot is furnished. The host squeezes out of sight.
    Resident.SetActorHiddenInGame(true);
    Resident.TalkPoint->bEnabled=false;
}

void UTownRoutineSubsystem::StepIn(ATownNPCCharacter& Resident,const FVector* Spot,const FRotator& Facing,FName About)
{
    GetUp(Resident,Resident.GetActorLocation());
    const double Half=Resident.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    FVector Place=Resident.GetActorLocation();
    if (Spot) Place=FVector(Spot->X,Spot->Y,Spot->Z+Half+1.);
    Hold(Resident,Place,Facing);
    // Movement stays off, but nobody walks through them.
    Resident.SetActorEnableCollision(Spot!=nullptr);
    Resident.SetActorHiddenInGame(Spot==nullptr);
    Resident.TalkPoint->bEnabled=Spot!=nullptr;
    Resident.Routine->SetOut(ETownErrand::Trade,{},{},INDEX_NONE,false);
    Resident.Routine->Arrive(ETownStance::Away,TNumericLimits<double>::Max(),About);
}

void UTownRoutineSubsystem::StepOut(ATownNPCCharacter& Resident,FName Address)
{
    if (Resident.Routine->Stance()!=ETownStance::Away) return;
    const ATownDoor* Door=Doors.FindRef(Address).Get();
    if (!Door)
        for (TActorIterator<ATownDoor> It(GetWorld());It && !Door;++It) if (!It->bExit && It->Address==Address) Door=*It;
    GetUp(Resident,Door ? Door->Landing() : Resident.GetActorLocation());
    Resident.Routine->Arrive(ETownStance::Idle,Soon(1,3),NAME_None);
}

void UTownRoutineSubsystem::TurnIn(ATownNPCCharacter& Resident)
{
    // A host goes to bed, or gets up, with the guest still in the room. The way out never asks for permission.
    Resident.Routine->SetDeadline(Now()+30.);
    const auto Phase=GetWorld()->GetSubsystem<UTownClockSubsystem>()->Phase();
    if (Resident.IsHidden()) return;
    if (IsAsleepAtHome(Resident)==IsBedtime(Resident.Resident->Personality,Phase))
    {
        if (!IsAsleepAtHome(Resident)) Potter(Resident);
        return;
    }
    GetUp(Resident,Resident.GetActorLocation());
    Welcome(Resident);
}

const AActor* UTownRoutineSubsystem::GuestOf(const ATownNPCCharacter& Resident) const
{
    const auto* Home=Homes.Find(Resident.Resident->Address);
    const AActor* Nearest=nullptr;
    double Best=TNumericLimits<double>::Max();
    for (auto It=GetWorld()->GetPlayerControllerIterator();Home && It;++It)
    {
        const AActor* Guest=It->IsValid() ? (*It)->GetPawn() : nullptr;
        if (!Guest || Home->CellAt(Guest->GetActorLocation()).X<0) continue;
        const double Distance=FVector::DistSquared2D(Guest->GetActorLocation(),Resident.GetActorLocation());
        if (Distance>=Best) continue;
        Best=Distance;
        Nearest=Guest;
    }
    return Nearest;
}

void UTownRoutineSubsystem::Potter(ATownNPCCharacter& Resident)
{
    const FName Address=Resident.Resident->Address;
    const auto* Home=Homes.Find(Address);
    if (!Home || !Home->IsReady()) return;
    auto& Routine=*Resident.Routine;
    const auto Before=Routine.Target();
    FPlanStop Stop;
    FVector From=Resident.GetActorLocation();
    // Somebody who sits gets up on the free side. Boxed in by furniture they stay where they are.
    if (!Before.Item.IsNone())
    {
        if (!Beside(Resident,Before,Stop)) return;
        From=Home->Center(Stop.Cell);
    }
    const auto* Guest=GuestOf(Resident);
    const FIntPoint Taken=Guest ? Home->CellAt(Guest->GetActorLocation()) : FIntPoint(-1,-1);
    // Not in the doorway and not on the guest.
    const auto IsGood=[&](FIntPoint Cell)
    {
        return Cell!=Taken && Home->IsOpen(Cell) && !Decoration().IsReserved(Address,Cell);
    };
    const auto Near=[&](FIntPoint Middle,int32 Radius)
    {
        for (int32 Attempt=0;Attempt<12;++Attempt)
            if (Home->FindOpenNear(Middle,Radius,Random,Stop.Cell) && IsGood(Stop.Cell)) return true;
        return false;
    };
    TArray<EHomeLife,TInlineAllocator<8>> Options(HomeLife(Resident.Resident->Personality));
    while (!Options.IsEmpty())
    {
        const int32 Pick=Random.RandRange(0,Options.Num()-1);
        const auto Life=Options[Pick];
        Options.RemoveAtSwap(Pick);
        Stop=FPlanStop{};
        bool bFound=false;
        if (Life==EHomeLife::Sit || Life==EHomeLife::Look)
        {
            auto Pieces=Decoration().Pieces(Address).FilterByPredicate([&](const FTownFurnishing& Piece)
            {
                const auto* Use=UseOf(Piece.Item);
                return !(Piece==Before) && (Life==EHomeLife::Sit ? Use && !Use->bLie : !Use || Use->bLie);
            });
            if (!Pieces.IsEmpty() && Beside(Resident,Pieces[Random.RandRange(0,Pieces.Num()-1)],Stop) && IsGood(Stop.Cell))
            {
                bFound=true;
                if (Life==EHomeLife::Sit) Stop.Seat=Random.RandRange(0,UseOf(Stop.Piece.Item)->Seats.Num()-1);
            }
        }
        else if (Life==EHomeLife::Chat)
            bFound=Guest && FVector::Dist2D(Guest->GetActorLocation(),Resident.GetActorLocation())>190. && Near(Taken,1);
        else bFound=Near(Home->CellAt(From),3);
        TArray<FVector> Route;
        if (!bFound || !Home->Find(From,Stop.Cell,Route)) continue;
        GetUp(Resident,From);
        Routine.SetGuest(true);
        Routine.SetOut(ETownErrand::Home,{},Stop.Piece,Stop.Seat,Life==EHomeLife::Chat);
        Routine.Arrive(ETownStance::Indoors,Now()+30.,TownTopics::AtHome);
        Routine.Reroute(MoveTemp(Route));
        return;
    }
    Routine.SetDeadline(Soon(8,16));
}

void UTownRoutineSubsystem::WalkAtHome(ATownNPCCharacter& Resident)
{
    auto& Routine=*Resident.Routine;
    const auto* Home=Homes.Find(Resident.Resident->Address);
    const FVector Feet=Resident.GetActorLocation();
    FVector Waypoint;
    const bool bOn=Home && Routine.Next(Feet,Waypoint);
    if (bOn && Home->IsOpen(Home->CellAt(Waypoint)) && !Routine.IsStuck(Feet,Now()))
    {
        Resident.AddMovementInput((Waypoint-Feet).GetSafeNormal2D());
        return;
    }
    // The guest stands in the way, or has just put something down there.
    if (bOn) Routine.Release();
    SettleAtHome(Resident);
}

void UTownRoutineSubsystem::SettleAtHome(ATownNPCCharacter& Resident)
{
    auto& Routine=*Resident.Routine;
    const auto Who=Resident.Resident->Personality;
    const auto Piece=Routine.Target();
    const int32 Seat=Routine.Seat();
    const bool bChat=Routine.IsCurious();
    Resident.GetCharacterMovement()->StopMovementImmediately();
    Routine.Arrive(ETownStance::Indoors,Soon(9,18),TownTopics::AtHome);
    if (!Piece.Item.IsNone() && Decoration().PieceAt(Resident.Resident->Address,Piece.Cell)==Piece)
    {
        if (Seat!=INDEX_NONE && Rest(Resident,Resident.Resident->Address,Piece,Seat,false))
        {
            Routine.SetDeadline(Soon(16,32));
            Routine.Say(Words(ETownErrand::Seat,Who),Now()+3.5);
            return;
        }
        FaceTo(Resident,Decoration().PieceTransform(Resident.Resident->Address,Piece).GetLocation());
        Routine.Say(Words(ETownErrand::Admire,Who),Now()+3.5);
    }
    else if (const auto* Guest=bChat ? GuestOf(Resident) : nullptr)
    {
        FaceTo(Resident,Guest->GetActorLocation());
        Routine.Say(Company(Who),Now()+4.);
    }
    // Only somebody who sits keeps the piece for themselves.
    Routine.Release();
    Routine.Arrive(ETownStance::Indoors,Routine.Deadline(),TownTopics::AtHome);
}

void UTownRoutineSubsystem::Watch(ATownNPCCharacter& Resident,float Seconds) const
{
    const auto* ASC=Resident.GetAbilitySystemComponent();
    const auto& Routine=*Resident.Routine;
    if (!Routine.Route().IsEmpty() || Resident.IsHidden() || !Routine.Target().Item.IsNone() ||
        ASC->HasMatchingGameplayTag(TownTags::Asleep) || ASC->HasMatchingGameplayTag(TownTags::Resting)) return;
    const auto* Guest=GuestOf(Resident);
    const FVector Way=Guest ? (Guest->GetActorLocation()-Resident.GetActorLocation())*FVector(1,1,0) : FVector::ZeroVector;
    if (Way.Size()<20. || Way.Size()>260.) return;
    Resident.SetActorRotation(FMath::RInterpTo(Resident.GetActorRotation(),FRotator(0,Way.Rotation().Yaw,0),Seconds,5.f));
}

void UTownRoutineSubsystem::OnPhase(int32 Day,ETownPhase Phase)
{
    for (auto* Resident : Residents()) if (Resident->Routine->HasGuest()) Resident->Routine->SetDeadline(Now());
    // A skip has already moved everybody to the new quarter.
    if (bSettled)
    {
        bSettled=false;
        return;
    }
    // Stagger departures so the whole village does not move on the same second.
    for (auto* Resident : Residents())
        Resident->Routine->SetDeadline(FMath::Min(Resident->Routine->Deadline(),Soon(1,22)));
}

void UTownRoutineSubsystem::OnSkipped(double Seconds)
{
    bSettled=true;
    for (auto* Resident : Residents())
        if (!Resident->Routine->HasGuest() && Resident->Routine->Stance()!=ETownStance::Away && !Resident->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Talking))
            Decide(*Resident,true);
}

void UTownRoutineSubsystem::OnLayout()
{
    for (auto* Resident : Residents())
    {
        auto& Routine=*Resident->Routine;
        const auto Piece=Routine.Target();
        if (Piece.Item.IsNone() || Routine.Stance()==ETownStance::Walking) continue;
        const bool bHome=Routine.Stance()==ETownStance::Indoors;
        const auto Current=Decoration().PieceAt(bHome ? Resident->Resident->Address : FName(),Piece.Cell);
        if (Current==Piece) continue;
        if (bHome && !Routine.Route().IsEmpty())
        {
            // On the way there. Nothing to jump up from yet.
            Routine.Release();
            Routine.Arrive(ETownStance::Indoors,Soon(2,4),TownTopics::AtHome);
            continue;
        }
        // The player took or turned the piece in use.
        if (bHome)
        {
            const FVector Outside=Resident->GetActorLocation();
            GetUp(*Resident,Outside);
            Routine.Arrive(ETownStance::Indoors,Now()+30.,TownTopics::AtHome);
            Welcome(*Resident);
        }
        else
        {
            const bool bResting=Routine.Stance()==ETownStance::Resting;
            if (bResting) GetUp(*Resident,StandingSpot(*Resident));
            Routine.Release();
            Routine.Arrive(ETownStance::Idle,Soon(3,6),NAME_None);
            if (!bResting) continue;
        }
        Routine.Say(LOCTEXT("Surprised","앗, 깜짝이야!"),Now()+3.5);
    }

    TMap<FIntPoint,FTownFurnishing> Latest;
    FTownFurnishing Fresh;
    for (const auto& Piece : Decoration().Pieces(NAME_None))
    {
        Latest.Add(Piece.Cell,Piece);
        const auto* Old=Known.Find(Piece.Cell);
        if (!Old || Old->Item!=Piece.Item) Fresh=Piece;
    }
    Known=MoveTemp(Latest);
    if (Fresh.Item.IsNone() || Now()<NextCuriosity) return;
    ATownNPCCharacter* Nearest=nullptr;
    double Best=FMath::Square(1800.);
    for (auto* Resident : Residents())
    {
        const auto Stance=Resident->Routine->Stance();
        const double Distance=FVector::DistSquared2D(Resident->GetActorLocation(),Map.Center(Fresh.Cell));
        if ((Stance!=ETownStance::Idle && Stance!=ETownStance::Walking) || Resident->Routine->IsCurious() || Distance>=Best ||
            Resident->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Talking)) continue;
        Best=Distance;
        Nearest=Resident;
    }
    FPlanStop Stop;
    if (Nearest && Beside(*Nearest,Fresh,Stop) && Visit(*Nearest,ETownErrand::Admire,Stop,true,false))
    {
        Nearest->Routine->Say(LOCTEXT("Curious","응? 저건 뭐지?"),Now()+3.);
        NextCuriosity=Now()+8.;
    }
}

void UTownRoutineSubsystem::OnOccupied(FName Address)
{
    auto* Host=GetWorld()->GetSubsystem<UTownNeighborSubsystem>()->ResidentAt(Address);
    if (Host && Host->Routine->Stance()==ETownStance::Indoors) Welcome(*Host);
}

void UTownRoutineSubsystem::OnEmptied(FName Address)
{
    for (auto* Resident : Residents())
    {
        if (!Resident->Routine->HasGuest() || Resident->Resident->Address!=Address) continue;
        GetUp(*Resident,Resident->GetActorLocation());
        // Everybody has already stepped outside, so this only puts the host back behind the closed door.
        const auto* Door=Doors.FindRef(Address).Get();
        if (Door) Hold(*Resident,Door->Landing(),Resident->GetActorRotation());
        Resident->SetActorHiddenInGame(true);
        Resident->TalkPoint->bEnabled=false;
        Homes.Remove(Address);
        Resident->Routine->Arrive(ETownStance::Indoors,Soon(12,40),NAME_None);
    }
}
#undef LOCTEXT_NAMESPACE
