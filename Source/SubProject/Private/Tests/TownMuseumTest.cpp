#include "Town/Museum/TownMuseumSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "AbilitySystemComponent.h"
#include "Camera/CameraComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Editor.h"
#include "Engine/LevelStreaming.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Object/Building/TownDoor.h"
#include "Object/Collectible/TownPickup.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Decoration/TownDecorator.h"
#include "Player/Input/TownController.h"
#include "Tests/AutomationEditorCommon.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Harvest/TownForageSubsystem.h"
#include "Town/Housing/TownRoomCamera.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "Town/Museum/TownExhibit.h"
#include "Town/Save/TownOrchardSave.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownMuseumRulesTest,"SubProject.Museum.Rules",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownMuseumRulesTest::RunTest(const FString& Parameters)
{
    using M=UTownMuseumSubsystem;
    int32 Sum=0;
    for (const FName Section : M::Sections())
    {
        Sum+=M::Wanted(Section).Num();
        TestFalse(TEXT("Every section has a name"),M::SectionName(Section).IsEmpty());
    }
    TestEqual(TEXT("Each find belongs to one section"),Sum,M::Wanted().Num());
    TestTrue(TEXT("Section sizes"),M::Wanted(TEXT("Fruit")).Num()==6 && M::Wanted(TEXT("Fish")).Num()==20 &&
        M::Wanted(TEXT("Fossil")).Num()==16 && M::Wanted(TEXT("Material")).Num()==4 &&
        M::Wanted(TEXT("Season")).Num()==5 && M::Wanted(TEXT("Insect")).Num()==5);
    TestTrue(TEXT("Furniture is not a find"),M::SectionOf(TownItems::PlushKoi)==TEXT("Furniture") && !M::Wanted().Contains(TownItems::PlushKoi));
    // Every fish can be caught, each in its own water only.
    TSet<FName> Pond,Sea;
    for (uint32 Roll=0;Roll<400;++Roll) { Pond.Add(TownItems::Bite(false,Roll)); Sea.Add(TownItems::Bite(true,Roll)); }
    TestTrue(TEXT("Fourteen in the pond, six in the sea"),Pond.Num()==14 && Sea.Num()==6 && Pond.Intersect(Sea).IsEmpty() && !Pond.Contains(NAME_None));
    for (const FName Item : M::Wanted(TEXT("Fish"))) TestTrue(Item.ToString()+TEXT(" bites"),Pond.Contains(Item)!=Sea.Contains(Item));
    TArray<FName> Finds=M::Wanted(TEXT("Fossil"));
    Finds.Append(M::Wanted(TEXT("Fish")));
    for (const FName Item : Finds)
    {
        const FString Art=TownItems::Find(Item)->Art.ToString();
        TestTrue(Art+TEXT(" can lie on the ground"),TownItems::IsPickup(Item));
        TestNotNull(Art+TEXT(" model"),LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/SubProject/Object/Collectible/SM_%s.SM_%s"),*Art,*Art)));
        TestNotNull(Art+TEXT(" icon"),LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/SubProject/Player/UI/Icons/T_%s.T_%s"),*Art,*Art)));
    }
    return true;
}

namespace TownMuseumTest
{
struct FVisit
{
    double Deadline=FPlatformTime::Seconds()+120;
    double Next=.4;
    int32 Phase=0;
    int32 Wing=0;
    TWeakObjectPtr<ATownGrid> Old;
    FVector View=FVector::ZeroVector;
};
struct FWing { FName Address,Section,Toy; };
const FWing Wings[]={{TEXT("MuseumFruit"),TEXT("Fruit"),TownItems::PlushApple},{TEXT("MuseumFish"),TEXT("Fish"),TownItems::PlushWhale},
    {TEXT("MuseumFossil"),TEXT("Fossil"),TownItems::HornSkull}};
FTownFurnishing Spot(FName Toy) { return {Toy,{5,15},1}; }
}

namespace TownMuseumTest
{
// Where the picture of a wing ends: on its walls and its floor, never beyond them.
bool FillsPicture(const ATownRoomCamera& Lens,const FVector& Center,double Aspect)
{
    constexpr double Half=1200,Top=640,Foyer=-2040;
    const auto* View=Lens.GetCameraComponent();
    // The height of the picture is fixed, a wider window shows more at the sides.
    const double Tall=FMath::Tan(FMath::DegreesToRadians(View->FieldOfView*.5))/View->AspectRatio;
    const FVector Eye=View->GetComponentLocation()-Center;
    for (const double Side : {-1.,0.,1.})
        for (const double Up : {-1.,1.})
        {
            const FVector Ray=View->GetComponentRotation().RotateVector(FVector(1,Side*Tall*Aspect,Up*Tall));
            double Reach=(Half-Eye.X)/Ray.X;
            if (Ray.Y) Reach=FMath::Min(Reach,(FMath::Sign(Ray.Y)*Half-Eye.Y)/Ray.Y);
            if (Ray.Z<0) Reach=FMath::Min(Reach,-Eye.Z/Ray.Z);
            const FVector Hit=Eye+Ray*Reach;
            if (Ray.X<=0 || Hit.Z>Top || Hit.X<Foyer) return false;
        }
    return true;
}
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTownMuseumRoute,FAutomationTestBase*,Test,TSharedPtr<TownMuseumTest::FVisit>,Visit);

bool FTownMuseumRoute::Update()
{
    using E=ETownEditResult;
    using namespace TownMuseumTest;
    if (FPlatformTime::Seconds()>Visit->Deadline)
    {
        Test->AddError(FString::Printf(TEXT("Museum timed out in phase %d"),Visit->Phase));
        return true;
    }
    UWorld* World=GEditor->PlayWorld;
    if (!World || !World->HasBegunPlay() || World->GetTimeSeconds()<Visit->Next) return false;
    auto* PC=Cast<ATownController>(World->GetFirstPlayerController());
    auto* Player=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    if (!Test->TestNotNull(TEXT("Player"),Player)) return true;
    auto* Rooms=World->GetSubsystem<UTownRoomSubsystem>();
    auto* Actions=World->GetSubsystem<UTownInteractionSubsystem>();
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    auto* Museum=World->GetSubsystem<UTownMuseumSubsystem>();
    auto* Saves=World->GetSubsystem<UTownOrchardSaveSubsystem>();
    auto* Bag=Player->Inventory.Get();
    const FName Hall=UTownMuseumSubsystem::Hall;
    const auto Press=[&]{ return Player->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()); };
    const auto Stand=[&](FVector Place)
    {
        Place.Z=92;
        Player->SetActorLocation(Place,false,nullptr,ETeleportType::TeleportPhysics);
    };
    const auto Find=[&](FName Address,bool bPassage)->ATownDoor*
    {
        for (TActorIterator<ATownDoor> It(World);It;++It)
            if (!It->bExit && It->bPassage==bPassage && It->Address==Address) return *It;
        return nullptr;
    };
    const auto UseDoor=[&](ATownDoor* Door)
    {
        if (!Door) return false;
        const float Back=Door->bExit ? 60.f : 0.f;
        Stand(Door->Landing()-Door->GetActorForwardVector()*Back);
        return Actions->FindNearest(Player)==Door->Point && Press() && Rooms->IsChangingRooms();
    };
    const auto Arrived=[&](FName Address){ return !Rooms->IsChangingRooms() && Rooms->CurrentAddress()==Address; };
    const auto Wait=[&](float Seconds)
    {
        ++Visit->Phase;
        Visit->Next=World->GetTimeSeconds()+Seconds;
        return false;
    };
    const auto& Wing=Wings[FMath::Min(Visit->Wing,2)];
    switch (Visit->Phase)
    {
    case 0:
    {
        for (const auto& Each : Wings)
        {
            Test->TestTrue(TEXT("Wing registered"),Rooms->HasAddress(Each.Address) && Rooms->IsWing(Each.Address));
            Bag->TryAdd(Each.Toy,1);
        }
        Test->TestFalse(TEXT("The hall has a front step"),Rooms->IsWing(Hall));
        return !Test->TestTrue(TEXT("Into the museum"),UseDoor(Find(Hall,false))) || Wait(.3f);
    }
    case 1:
    {
        if (!Arrived(Hall)) return false;
        Test->TestTrue(TEXT("The hall keeps its size"),Rooms->CurrentGrid()->Dimensions==FIntPoint(10,6));
        auto* Door=Find(Wing.Address,true);
        if (!Test->TestNotNull(TEXT("A passage to each wing"),Door)) return true;
        FIntPoint Cell;
        Test->TestTrue(TEXT("Nothing is put in front of a passage"),Rooms->CurrentGrid()->WorldToCell(Door->Landing(),Cell) &&
            Layout->CanPlace({TownItems::Lamp,Cell,0})==E::Reserved);
        Visit->Old=Rooms->CurrentGrid();
        if (!Test->TestTrue(Wing.Address.ToString()+TEXT(" opens"),UseDoor(Door))) return true;
        return Wait(.3f);
    }
    case 2:
    {
        if (!Arrived(Wing.Address)) return false;
        auto* Grid=Rooms->CurrentGrid();
        Test->TestTrue(TEXT("24 by 24"),Grid->Dimensions==FIntPoint(24,24) && Layout->ActiveGrid()==Grid && Layout->IsIndoors());
        FIntPoint Cell;
        Test->TestTrue(TEXT("On the floor, by the way back"),Grid->WorldToCell(Player->GetActorLocation(),Cell) && Find(Hall,true) &&
            FVector::Dist2D(Find(Hall,true)->Landing(),Player->GetActorLocation())<20.);
        Test->TestTrue(TEXT("The view goes along"),PC->GetViewTarget()->IsA<ATownRoomCamera>() && CastChecked<ATownRoomCamera>(PC->GetViewTarget())->bFollow);

        // Stands of this section, free stands and reach.
        TSet<FName> Shown;
        int32 Stands=0;
        for (TActorIterator<ATownExhibit> It(World);It;++It)
        {
            if (!It->Section.IsNone()) continue;
            FIntPoint At;
            if (!Grid->WorldToCell(It->GetActorLocation(),At)) continue;
            ++Stands;
            if (!It->Item.IsNone())
            {
                const auto Part=UTownMuseumSubsystem::SectionOf(It->Item);
                const bool bExtra=(Part==TEXT("Season") || It->Item==TownItems::FlowerBeetle) ? Wing.Section==TEXT("Fruit") :
                    Part==TEXT("Insect") && Wing.Section==TEXT("Fossil");
                Test->TestTrue(It->Item.ToString()+TEXT(" hangs in its own room, once"),(Part==Wing.Section || bExtra) && !Shown.Contains(It->Item));
                if (bExtra)
                {
                    Bag->TryAdd(It->Item);
                    Test->TestTrue(TEXT("Net finds use their own model"),Museum->Donate(Player,It->Item)==ETownDonation::Ok &&
                        It->Model->IsVisible() && It->Model->GetStaticMesh());
                }
                Shown.Add(It->Item);
            }
            bool bReach=false;
            for (int32 I=0;I<16 && !bReach;++I)
            {
                Stand(It->GetActorLocation()+FRotator(0,I*22.5f,0).Vector()*115.);
                bReach=Grid->WorldToCell(Player->GetActorLocation(),At) && Actions->FindNearest(Player)==It->Point;
            }
            Test->TestTrue(It->GetName()+TEXT(" can be looked at"),bReach);
        }
        Test->TestEqual(TEXT("Enough stands"),Stands,Wing.Section==TEXT("Fruit") ? 12 : 20);
        Test->TestEqual(TEXT("Everything of the section has a place"),Shown.Num(),Stands);
        Test->TestTrue(TEXT("Room to decorate"),[&]
        {
            int32 Free=0;
            for (int32 Y=0;Y<24;++Y) for (int32 X=0;X<24;++X) Free+=Layout->CanPlace({TownItems::Lamp,{X,Y},0})==E::Ok;
            Test->AddInfo(FString::Printf(TEXT("%s has %d free cells"),*Wing.Address.ToString(),Free));
            return Free>=380;
        }());

        // Toys are furniture like any other.
        Stand(Find(Hall,true)->Landing());
        const auto Piece=Spot(Wing.Toy);
        Test->TestTrue(Wing.Toy.ToString()+TEXT(" stands here"),Layout->Place(Player,Bag->FindSlot(Wing.Toy),Piece)==E::Ok && Layout->At(Piece.Cell)==Piece && !Bag->Count(Wing.Toy));
        Visit->View=PC->GetViewTarget()->GetActorLocation();
        Test->TestTrue(TEXT("Decorate"),PC->Decorator()->Begin(PC) && PC->IsDecorating());
        PC->Decorator()->Finish();
        Test->TestTrue(TEXT("Back to the room's view"),PC->GetViewTarget()->IsA<ATownRoomCamera>());
        Stand(Grid->GetActorLocation()+FVector(-500,500,0));
        return Wait(.8f);
    }
    case 3:
    {
        Test->TestTrue(TEXT("The view moved"),FVector::Dist2D(Visit->View,PC->GetViewTarget()->GetActorLocation())>150.);
        auto* Lens=Cast<ATownRoomCamera>(PC->GetViewTarget());
        if (!Test->TestNotNull(TEXT("The view of the wing"),Lens)) return true;
        int32 Walls=0;
        for (TActorIterator<AActor> It(World);It;++It) Walls+=It->ActorHasTag(TEXT("Gallery"));
        Test->TestEqual(TEXT("One set of tall walls"),Walls,1);
        Test->TestTrue(TEXT("Seen from the height of a visitor"),Lens->GetActorRotation().Pitch>-30. && Lens->GetActorLocation().Z<700.);
        const FVector Middle=Rooms->CurrentGrid()->GetActorLocation();
        for (const double X : {-1150.,0.,1150.})
            for (const double Y : {-1150.,0.,1150.})
            {
                Stand(Middle+FVector(X,Y,0));
                Lens->Follow(Player,Middle);
                for (const double Aspect : {1.6,16./9.,21./9.})
                    Test->TestTrue(FString::Printf(TEXT("No empty margin from %.0f %.0f at %.2f"),X,Y,Aspect),TownMuseumTest::FillsPicture(*Lens,Middle,Aspect));
            }
        if (Wing.Section==TEXT("Fossil"))
        {
            ATownExhibit* Bones=nullptr;
            for (TActorIterator<ATownExhibit> It(World);It;++It) if (It->Section==TEXT("Fossil")) Bones=*It;
            if (!Test->TestNotNull(TEXT("The great skeleton"),Bones)) return true;
            const auto All=UTownMuseumSubsystem::Wanted(TEXT("Fossil"));
            for (int32 I=0;I<All.Num();++I)
            {
                Test->TestFalse(TEXT("Not before the last fossil"),Bones->Model->IsVisible() || Museum->IsComplete(TEXT("Fossil")));
                Bag->TryAdd(All[I]);
                Test->TestTrue(All[I].ToString()+TEXT(" donated"),Museum->Donate(Player,All[I])==ETownDonation::Ok && !Bag->Count(All[I]));
            }
            Test->TestTrue(TEXT("Stands up with the last one"),Bones->Model->IsVisible() && Bones->Model->GetStaticMesh() && Museum->IsComplete(TEXT("Fossil")));
            bool bReach=false;
            for (int32 I=0;I<16 && !bReach;++I)
                for (float Away=150.f;Away<520.f && !bReach;Away+=40.f)
                {
                    Stand(Bones->GetActorLocation()+FRotator(0,I*22.5f,0).Vector()*Away);
                    bReach=Actions->FindNearest(Player)==Bones->Point;
                }
            Test->TestTrue(TEXT("Its story can be read"),bReach);
        }
        if (!Test->TestTrue(TEXT("Way back"),UseDoor(Find(Hall,true)))) return true;
        return Wait(.3f);
    }
    case 4:
    {
        if (!Arrived(Hall)) return false;
        auto* Door=Find(Wing.Address,true);
        Test->TestTrue(TEXT("Out of the same passage"),Door && FVector::Dist2D(Door->Landing(),Player->GetActorLocation())<20.);
        Test->TestTrue(TEXT("The toy stays in its room"),Layout->Snapshot().Rooms.Contains(Wing.Address) && !Layout->Snapshot().Rooms.Contains(Hall));
        if (++Visit->Wing<3)
        {
            Visit->Phase=0;
            return Wait(.05f);
        }
        // Saved from the hall, read back, and refused without harm when it is broken.
        auto* State=Saves->Capture(Player);
        TArray<uint8> Bytes;
        UGameplayStatics::SaveGameToMemory(State,Bytes);
        auto* Read=Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
        if (!Test->TestTrue(TEXT("Saved"),Read && Read->Island.Layout.Rooms.Num()==3 && Read->Island.Museum.Num()==26)) return true;
        Museum->Restore({});
        Test->TestTrue(TEXT("Round trip"),Saves->Restore(Player,Read) && Museum->IsComplete(TEXT("Fossil")) && Layout->Snapshot().Rooms.Num()==3);
        // Reuse the verified floor positions with the new placeable models.
        const FName Models[]={TownItems::DollNari,TownItems::RiverTrout,TownItems::BonesMammoth};
        for (int32 I=0;I<UE_ARRAY_COUNT(Models);++I)
            Read->Island.Layout.Rooms.FindChecked(Wings[I].Address).Furniture[0]=Spot(Models[I]);
        if (!Test->TestTrue(TEXT("Exhibit models restore"),Saves->Restore(Player,Read))) return true;
        const auto Restored=Layout->Snapshot();
        for (int32 I=0;I<UE_ARRAY_COUNT(Models);++I)
            Test->TestTrue(Models[I].ToString(),Restored.Rooms.FindChecked(Wings[I].Address).Furniture.Contains(Spot(Models[I])));
        Read->Island.Layout.Rooms.FindChecked(Wings[0].Address).Furniture[0].Cell={23,23};
        Read->Island.Layout.Rooms.FindChecked(Wings[0].Address).Furniture[0].Item=TownItems::MoonBed;
        Test->TestFalse(TEXT("Furniture through a wall refused"),Saves->Restore(Player,Read));
        // An old collection from before the wings.
        auto* Old=Saves->Capture(Player);
        Old->Island.Layout.Rooms.Reset();
        Old->Island.Layout.Rooms.Add(Hall,{FIntPoint(10,6),{{TownItems::Lamp,{3,5},0}}});
        // A lamp where a stand was added later.
        Old->Island.Layout.Rooms.Add(Wings[1].Address,{FIntPoint(24,24),{{TownItems::Lamp,{4,21},0}}});
        Old->Island.Museum={TownItems::Apple,TownItems::Koi,TownItems::Shell};
        Test->TestTrue(TEXT("Old donations and hall furniture stay"),Saves->Restore(Player,Old) && Museum->Count()==3 && Museum->Has(TownItems::Koi) &&
            Layout->At({3,5}).Item==TownItems::Lamp);
        if (!Test->TestTrue(TEXT("Back into a wing"),UseDoor(Find(Wings[1].Address,true)))) return true;
        return Wait(.3f);
    }
    case 5:
    {
        if (!Arrived(Wings[1].Address)) return false;
        const auto Moved=Layout->Pieces(Wings[1].Address);
        Test->TestTrue(TEXT("Furniture under a new stand steps aside"),Moved.Num()==1 && Moved[0].Item==TownItems::Lamp && Moved[0].Cell!=FIntPoint(4,21));
        for (TActorIterator<ATownExhibit> It(World);It;++It)
            if (It->Item==TownItems::Koi) Test->TestTrue(TEXT("The old donation swims here"),It->Model->IsVisible());
        if (!Test->TestTrue(TEXT("Hall"),UseDoor(Find(Hall,true)))) return true;
        return Wait(.3f);
    }
    case 6:
    {
        if (!Arrived(Hall)) return false;
        // A passage without a level leaves everybody where they are.
        auto* Door=Find(Wings[2].Address,true);
        const auto Level=Door->Interior;
        Door->Interior=TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/SubProject/Missing/L_None.L_None")));
        Test->AddExpectedError(TEXT("L_None"),EAutomationExpectedErrorFlags::Contains,-1);
        UseDoor(Door);
        Door->Interior=Level;
        return Wait(1.f);
    }
    case 7:
    {
        if (Rooms->IsChangingRooms()) return false;
        Test->TestTrue(TEXT("Still in the hall"),Rooms->CurrentAddress()==Hall && Layout->IsAvailable() && Layout->At({3,5}).Item==TownItems::Lamp);
        ATownDoor* Out=nullptr;
        for (TActorIterator<ATownDoor> It(World);It;++It) if (It->bExit) Out=*It;
        if (!Test->TestTrue(TEXT("Outside"),UseDoor(Out))) return true;
        return Wait(.3f);
    }
    case 8:
    {
        if (!Arrived(NAME_None)) return false;
        Test->TestTrue(TEXT("In front of the museum"),FVector::Dist2D(Player->GetActorLocation(),Find(Hall,false)->Landing())<20. && PC->GetViewTarget()==Player);
        int32 Loaded=0;
        for (const auto* Level : World->GetStreamingLevels()) Loaded+=Level && Level->IsLevelVisible();
        Test->TestTrue(TEXT("No room is left open"),Loaded<=1);

        // Two fossils at most, and first the ones still missing.
        auto* Forage=World->GetSubsystem<UTownForageSubsystem>();
        auto* Clock=World->GetSubsystem<UTownClockSubsystem>();
        auto Collection=UTownMuseumSubsystem::Wanted(TEXT("Fossil"));
        Collection.RemoveAt(2,2);
        Museum->Restore(Collection);
        const auto Lying=[&]
        {
            TArray<FName> Found;
            for (TActorIterator<ATownPickup> It(World);It;++It) if (UTownMuseumSubsystem::SectionOf(It->ItemId())==TEXT("Fossil")) Found.Add(It->ItemId());
            return Found;
        };
        Forage->Start();
        const auto First=Lying();
        Test->TestTrue(TEXT("Both missing fossils"),First.Num()==2 && First[0]!=First[1] && !Museum->Has(First[0]) && !Museum->Has(First[1]));
        for (int32 I=0;I<5;++I) Clock->SkipTo(ETownPhase((int32(Clock->Phase())+1)%4));
        Test->TestTrue(TEXT("Never piles up"),Lying().Num()==2);
        ATownPickup* Rock=nullptr;
        for (TActorIterator<ATownPickup> It(World);It;++It) if (First.Contains(It->ItemId())) Rock=*It;
        const FName Kind=Rock->ItemId();
        Stand(Rock->GetActorLocation()+FVector(-60,0,0));
        Test->TestTrue(TEXT("Pick one up and give it"),Press() && Bag->Count(Kind)==1 && Museum->Donate(Player,Kind)==ETownDonation::Ok);
        Forage->Stop();
        return true;
    }
    default: return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownMuseumTest,"SubProject.Museum.WingsPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownMuseumTest::RunTest(const FString& Parameters)
{
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/TEXT("SubProject/Town/Orchard/L_Orchard.umap"));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownMuseumRoute(this,MakeShared<TownMuseumTest::FVisit>()));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
