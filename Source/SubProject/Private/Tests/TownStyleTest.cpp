// What players look like: the list, the joints, the save, and friends who see it. Uses meshes that are in the game anyway.
#include "TownGuestTrip.h"
#include "TownStyleSample.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Components/StaticMeshComponent.h"
#include "Core/GAS/TownRestAbility.h"
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "Player/Customization/TownStyleComponent.h"
#include "Player/Customization/TownStyleSubsystem.h"
#include "Town/Session/TownCardComponent.h"
#include "Town/Session/TownNameSubsystem.h"

namespace TownStyleTest
{
using namespace TownVisitTest;
UStaticMeshComponent* Joint(const AActor* User,const TCHAR* Name) { return User ? FindObject<UStaticMeshComponent>(const_cast<AActor*>(User),Name) : nullptr; }

// What is on a joint. Empty for nothing.
FString On(const AActor* User,const TCHAR* Name)
{
    const auto* Piece=Joint(User,Name);
    return Piece && Piece->GetStaticMesh() ? Piece->GetStaticMesh()->GetName() : FString();
}

// The editor gives cameras a mesh of their own, which is no joint.
TArray<UStaticMeshComponent*> Joints(const AActor* User)
{
    TArray<UStaticMeshComponent*> All;
    User->GetComponents(All);
    const auto* Body=Joint(User,TEXT("Body"));
    All.RemoveAll([Body](const UStaticMeshComponent* Piece){ return Piece!=Body && !Piece->IsAttachedTo(Body); });
    return All;
}

int32 Pieces(const AActor* User) { return Joints(User).Num(); }

// Every mesh of this look, in place of the profile's.
bool IsDressed(const AActor* User,const FTownStyle& Style)
{
    const auto Dress=TownStyles::Dress(Style);
    for (const auto& Piece : Dress.Pieces) if (!Joint(User,*Piece.Joint.ToString()) || Joint(User,*Piece.Joint.ToString())->GetStaticMesh()!=Piece.Mesh) return false;
    return !Dress.Pieces.IsEmpty();
}

// 1 with open eyes, 0 with lids over them, and how far they are pressed for somebody without lids. -1 when both are seen, or none.
double Lid(const AActor* User)
{
    const auto* Eyes=Joint(User,TEXT("Eyes"));
    const auto* Lids=Joint(User,TEXT("Lids"));
    if (!Lids || !Lids->GetStaticMesh()) return Eyes->IsVisible() && !(Lids && Lids->IsVisible()) ? Eyes->GetRelativeScale3D().Z : -1;
    return Eyes->IsVisible()==Lids->IsVisible() || Eyes->GetRelativeScale3D()!=FVector::OneVector ? -1 : Eyes->IsVisible();
}

// Exactly the model of the profile with its own materials.
bool IsOriginal(const ATownCharacterBase* User)
{
    if (!User || !User->Look.Get()) return false;
    for (const auto* Piece : Joints(User))
    {
        if (Piece->GetFName()==TEXT("Rod")) continue;
        const auto* Art=User->Look->Parts.FindByPredicate([&](const FTownPart& P){ return P.Joint==Piece->GetFName(); });
        if (Piece->GetStaticMesh()!=(Art ? Art->Mesh.Get() : nullptr) || Piece->GetNumOverrideMaterials()) return false;
    }
    return true;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownStyleListTest,"SubProject.Save.StyleList",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTownStyleListTest::RunTest(const FString& Parameters)
{
    using namespace TownStyleTest;
    TownStyles::TestOptions().Empty();
    // The list of the game.
    TSet<FName> Ids;
    int32 There=0,Missing=0;
    const auto Look=[&](const FString& Art)
    {
        if (Art.IsEmpty()) return;
        const FString Path=Art.StartsWith(TEXT("/")) ? Art : TEXT("/Game/SubProject/Player/Customization/")+Art;
        if (FPackageName::DoesPackageExist(Path)) { ++There; return; }
        ++Missing;
        AddError(Path+TEXT(" is missing"));
    };
    for (const auto& Option : TownStyles::Options())
    {
        const FString Id=Option.Id.ToString();
        bool bKnown=false;
        Ids.Add(Option.Id,&bKnown);
        TestFalse(Id+TEXT(" is used twice"),bKnown);
        TestTrue(Id+TEXT(" can be sent"),Id.Len()<=FTownStyle::Limit && FCString::IsPureAnsi(*Id) && !Option.Id.IsNone());
        TestFalse(Id+TEXT(" has a name"),Option.Name.IsEmpty());
        if (Option.Kind==EKind::Outfit)
        {
            for (const TCHAR* Part : {TEXT("_Body"),TEXT("_ArmL"),TEXT("_ArmR"),TEXT("_LegL"),TEXT("_LegR"),TEXT("_ShinL"),TEXT("_ShinR"),TEXT("_FootL"),TEXT("_FootR")}) Look(Option.Art+Part);
            for (const TCHAR* Side : {TEXT("L"),TEXT("R")}) Look(Option.Extra+Side);
        }
        else { Look(Option.Art); Look(Option.Extra); }
    }
    Look(TEXT("Eyes/SM_Eyes_Closed"));
    TestTrue(TEXT("Every mesh of the list"),There>0 && !Missing);
    for (int32 I=0;I<int32(EKind::Count);++I) TestTrue(TEXT("Everybody starts with the first line"),TownStyles::Default(EKind(I)).From==ETownStyleFrom::Start);

    ON_SCOPE_EXIT { TownStyles::TestOptions().Empty(); };
    // Clothes by chance: everything that is free, nothing from the shop, and nothing else about the person.
    for (const bool bLong : {false,true})
    {
        if (bLong) TownStyles::TestOptions()=Crowd();
        const FName Face=bLong ? FName(TEXT("Face.2")) : NAME_None;
        TMap<FName,int32> Drawn;
        int32 Free=0;
        bool bPerson=true,bCloth=true,bShop=false;
        for (const auto& Option : TownStyles::Options()) Free+=TownStyles::IsClothes(Option.Kind) && Option.From==ETownStyleFrom::Start;
        for (int32 Seed=0;Seed<600;++Seed)
        {
            FRandomStream Chance(Seed*7919+1);
            FTownStyle Before;
            Before.Face=Face;
            const auto After=TownStyles::FirstClothes(Before,Chance);
            for (int32 I=0;I<int32(EKind::Count);++I)
            {
                const auto& Worn=TownStyles::Worn(After,EKind(I));
                if (!TownStyles::IsClothes(EKind(I))) { bPerson&=After.At(EKind(I))==Before.At(EKind(I)); continue; }
                ++Drawn.FindOrAdd(Worn.Id);
                bShop|=Worn.From!=ETownStyleFrom::Start;
            }
            bCloth&=TownStyles::Worn(After,EKind::TopColor).Color!=TownStyles::Worn(After,EKind::BottomColor).Color;
        }
        TestTrue(TEXT("The person stays the same"),bPerson);
        TestTrue(TEXT("Top and bottom are two colors"),bCloth);
        TestFalse(TEXT("Nothing that has to be bought"),bShop);
        TestEqual(TEXT("Everything else can come"),Drawn.Num(),Free);
    }
    TownStyles::TestOptions()=Sample();
    // Unknown, of another kind, and the default itself.
    const auto Kept=TownStyles::Clean(Style({{EKind::Hair,TEXT("Hair.B")},{EKind::Face,TEXT("Hair.B")},{EKind::Nose,TEXT("Nose.Gone")},{EKind::Skin,TEXT("Skin.A")}}));
    TestTrue(TEXT("Only what is in the list"),Kept==Style({{EKind::Hair,TEXT("Hair.B")}}));
    const auto Same=[](const FTownDress& A,const FTownDress& B)
    {
        if (A.Pieces.Num()!=B.Pieces.Num()) return false;
        for (int32 I=0;I<A.Pieces.Num();++I) if (A.Pieces[I].Joint!=B.Pieces[I].Joint || A.Pieces[I].Mesh!=B.Pieces[I].Mesh || A.Pieces[I].Tints!=B.Pieces[I].Tints) return false;
        return A.Pieces.Num()>0;
    };
    TestTrue(TEXT("The first lines for somebody who has chosen nothing"),Same(TownStyles::Dress({}),TownStyles::Dress(Style({{EKind::Nose,TEXT("Nose.Gone")},{EKind::Hair,TEXT("Hair.A")}}))));
    // A game without parts shows the original and has nothing to say about it.
    for (auto& Option : TownStyles::TestOptions()) if (!Option.Art.IsEmpty()) Option.Art=TEXT("Nowhere/SM_Nothing");
    TestEqual(TEXT("Without parts"),TownStyles::Dress({}).Pieces.Num(),0);
    TownStyles::TestOptions()=Sample();

    // On its way to a friend.
    const auto Send=[this](FTownStyle Sent)
    {
        FBitWriter Out(0,true);
        bool bFine=false;
        Sent.NetSerialize(Out,nullptr,bFine);
        TestTrue(TEXT("Sent"),bFine && !Out.IsError());
        FBitReader In(Out.GetData(),Out.GetNumBits());
        FTownStyle Read=Style({{EKind::Outfit,TEXT("Outfit.A")}});
        Read.NetSerialize(In,nullptr,bFine);
        TestTrue(TEXT("Read to the end"),bFine && !In.IsError() && In.GetBitsLeft()==0);
        return Read;
    };
    FTownStyle All;
    for (const auto& Option : TownStyles::Options()) All.At(Option.Kind)=Option.Id;
    TestTrue(TEXT("Everything arrives"),Send(All)==All);
    TestTrue(TEXT("Nothing arrives"),Send({}).IsPlain());
    // A text this game has never heard of must not stay in its memory.
    const auto Raw=[](uint32 Chosen,const FString& Text,int32 Letters)
    {
        FBitWriter Out(0,true);
        uint8 Count=uint8(Letters);
        Out << Chosen;
        Out << Count;
        for (const TCHAR Each : Text) { uint8 Letter=uint8(Each); Out << Letter; }
        return Out;
    };
    const auto Receive=[](FBitWriter Out,bool& bFine)
    {
        FBitReader In(Out.GetData(),Out.GetNumBits());
        FTownStyle Read=Style({{EKind::Hat,TEXT("Hat.None")}});
        Read.NetSerialize(In,nullptr,bFine);
        bFine=bFine && !In.IsError();
        return Read;
    };
    const FString Strange=TEXT("X")+FGuid::NewGuid().ToString().Left(20);
    bool bFine=false;
    TestTrue(TEXT("Unknown text"),Receive(Raw(1,Strange,Strange.Len()),bFine).IsPlain() && bFine);
    TestTrue(TEXT("Not remembered"),FName(*Strange,FNAME_Find).IsNone());
    TestTrue(TEXT("Too long"),Receive(Raw(1,FString::ChrN(200,'a'),200),bFine).IsPlain() && !bFine);
    TestTrue(TEXT("An empty one"),Receive(Raw(1,{},0),bFine).IsPlain() && !bFine);
    TestTrue(TEXT("Too many kinds"),Receive(Raw(1u<<int32(EKind::Count),TEXT("Hair.B"),6),bFine).IsPlain() && !bFine);

    // Brows and mouth on light and dark skin.
    const auto Hex=[](const TCHAR* Code){ return FLinearColor(FColor::FromHex(Code)); };
    TestTrue(TEXT("Mouth"),TownStyles::MouthColor(Hex(TEXT("a65f37")))==Hex(TEXT("422537")) && TownStyles::MouthColor(Hex(TEXT("75432c")))==Hex(TEXT("d48f7b")) &&
        TownStyles::MouthColor(Hex(TEXT("5e3320")))==Hex(TEXT("e0a08b")));
    TestTrue(TEXT("Brows"),TownStyles::BrowColor(Hex(TEXT("693a35")),Hex(TEXT("ffc393")))==Hex(TEXT("693a35")) &&
        TownStyles::BrowColor(Hex(TEXT("693a35")),Hex(TEXT("75432c")))==Hex(TEXT("1a0e16")) && TownStyles::BrowColor(Hex(TEXT("2c2633")),Hex(TEXT("5e3320")))==Hex(TEXT("6e4938")));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownStyleBodyTest,"SubProject.GAS.StyleBody",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTownStyleBodyTest::RunTest(const FString& Parameters)
{
    using namespace TownStyleTest;
    TownStyles::TestOptions()=Sample();
    ON_SCOPE_EXIT { TownStyles::TestOptions().Empty(); };
    UWorld* World=FAutomationEditorCommonUtils::CreateNewMap();
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Player=World->SpawnActor<ATownPlayerCharacter>(Params);
    auto* Twin=World->SpawnActor<ATownPlayerCharacter>(Params);
    auto* Resident=World->SpawnActor<ATownNPCCharacter>(Params);
    if (!TestTrue(TEXT("People"),Player && Twin && Resident)) return false;
    auto* Body=Player->Style.Get();
    // A friend's look arrives before their character is ready.
    Body->Show(Style({{EKind::Hair,TEXT("Hair.B")}}));
    for (ATownCharacterBase* User : TArray<ATownCharacterBase*>{Player,Twin,Resident}) User->DispatchBeginPlay();
    TestEqual(TEXT("Dressed on arrival"),On(Player,TEXT("Hair")),FString(TEXT("SM_Bass")));
    TestTrue(TEXT("Somebody who has chosen nothing"),IsDressed(Twin,{}) && On(Twin,TEXT("Lids"))==TEXT("SM_Shell") && On(Twin,TEXT("Hat"))==TEXT("SM_Bream"));
    TestTrue(TEXT("Residents are as they were"),IsOriginal(Resident));
    TestEqual(TEXT("Without new joints"),Pieces(Resident),17);

    Body->Show(Style({{EKind::Hair,TEXT("Hair.B")},{EKind::Hat,TEXT("Hat.None")},{EKind::Face,TEXT("Face.B")},{EKind::Blush,TEXT("Blush.None")}}));
    TestTrue(TEXT("Without a hat the hair is whole"),On(Player,TEXT("Hair"))==TEXT("SM_Cherry") && On(Player,TEXT("Hat")).IsEmpty() && On(Player,TEXT("Blush")).IsEmpty());
    TestTrue(TEXT("Face and clothes"),On(Player,TEXT("Head"))==TEXT("SM_Miso_Head") && On(Player,TEXT("ShinL"))==TEXT("SM_Pip_ShinL") && On(Player,TEXT("ForearmR"))==TEXT("SM_Pip_ForearmR"));
    for (const TCHAR* Name : {TEXT("Hair"),TEXT("Brows"),TEXT("Nose"),TEXT("Mouth"),TEXT("Blush"),TEXT("Hat")})
    {
        const auto* Piece=Joint(Player,Name);
        TestTrue(Name,Piece && Piece->IsRegistered() && Piece->GetAttachParent()==Joint(Player,TEXT("Head")) && Piece->GetRelativeLocation().IsZero() &&
            Piece->GetCollisionEnabled()==ECollisionEnabled::NoCollision);
    }

    // The same movement in both bodies, whatever they wear.
    const auto SameJoints=[&]
    {
        for (const TCHAR* Name : {TEXT("Body"),TEXT("Head"),TEXT("Eyes"),TEXT("ArmL"),TEXT("ForearmR"),TEXT("LegL"),TEXT("ShinR"),TEXT("FootL")})
            if (Joint(Player,Name)->GetAttachParent()->GetName()!=Joint(Twin,Name)->GetAttachParent()->GetName() ||
                !Joint(Player,Name)->GetRelativeLocation().Equals(Joint(Twin,Name)->GetRelativeLocation(),Name==FString(TEXT("Body")) ? 8. : .01)) return false;
        return true;
    };
    TestTrue(TEXT("Joints stay where they are"),SameJoints());
    auto* ASC=Player->GetAbilitySystemComponent();
    ASC->AddLooseGameplayTag(TownTags::Lying);
    ASC->AddLooseGameplayTag(TownTags::Asleep);
    Resident->GetAbilitySystemComponent()->AddLooseGameplayTag(TownTags::Asleep);
    for (int32 Frame=0;Frame<90;++Frame) for (AActor* User : TArray<AActor*>{Player,Resident}) User->Tick(1.f/60);
    TestTrue(TEXT("Lies down"),FMath::Abs(Joint(Player,TEXT("Body"))->GetRelativeRotation().Pitch)>80.);
    TestTrue(TEXT("Hair lies down too"),FMath::Abs(Joint(Player,TEXT("Hair"))->GetUpVector().Z)<.35);
    TestEqual(TEXT("Lids over the eyes"),Lid(Player),0.);
    TestEqual(TEXT("A resident presses them together"),Lid(Resident),.09,.001);
    Resident->GetAbilitySystemComponent()->RemoveLooseGameplayTag(TownTags::Asleep);
    // Changing clothes in bed moves nobody.
    const FTransform Before=Joint(Player,TEXT("Head"))->GetComponentTransform();
    Body->Show(Style({{EKind::HairColor,TEXT("HairColor.B")}}));
    TestTrue(TEXT("Still in the same place"),Before.Equals(Joint(Player,TEXT("Head"))->GetComponentTransform(),.001) && Lid(Player)==0.);
    Body->Show(Style({{EKind::Eyes,TEXT("Eyes.Open")}}));
    TestEqual(TEXT("Pressed together where there are no lids"),Lid(Player),.09,.001);
    Body->Show(Style({{EKind::HairColor,TEXT("HairColor.B")}}));
    TestEqual(TEXT("Lids again"),Lid(Player),0.);
    TestEqual(TEXT("With a hat again"),On(Player,TEXT("Hair")),FString(TEXT("SM_Carp")));
    TestEqual(TEXT("Joints are used again"),Pieces(Player),17+7);
    ASC->RemoveLooseGameplayTag(TownTags::Lying);
    ASC->RemoveLooseGameplayTag(TownTags::Asleep);

    // Eight seconds of blinking. Both lids are the same things all the time.
    const auto* Lids=Joint(Player,TEXT("Lids"));
    const auto* Eyes=Joint(Player,TEXT("Eyes"));
    const auto Things=[&]{ return TArray<const UObject*>{Joint(Player,TEXT("Lids")),Lids->GetStaticMesh(),Lids->GetMaterial(0),Eyes->GetStaticMesh(),Eyes->GetMaterial(0)}; };
    const auto First=Things();
    const double Noon=World->TimeSeconds;
    int32 Blinks=0,Shut=0,Pressed=0;
    bool bOne=true,bSame=true,bWas=false;
    for (int32 Frame=0;Frame<480;++Frame)
    {
        World->TimeSeconds+=1./60;
        for (AActor* User : TArray<AActor*>{Player,Resident}) User->Tick(1.f/60);
        bOne&=Lid(Player)>=0;
        bSame&=Things()==First;
        Shut+=Lid(Player)==0;
        Blinks+=Lid(Player)==0 && !bWas;
        bWas=Lid(Player)==0;
        Pressed+=Lid(Resident)<.99;
    }
    World->TimeSeconds=Noon;
    TestTrue(TEXT("Either the eyes or the lids"),bOne);
    TestTrue(TEXT("Nothing new for a blink"),bSame);
    TestTrue(FString::Printf(TEXT("Blinks now and then: %d times, %d frames"),Blinks,Shut),Blinks>=2 && Blinks<=3 && Shut>=Blinks*4 && Shut<=Blinks*9);
    TestTrue(TEXT("A resident blinks as before"),Pressed>0 && Lid(Resident)>0);

    AddExpectedMessage(TEXT("No mesh .*NotThere"),ELogVerbosity::Warning,EAutomationExpectedErrorFlags::Contains,1);
    Body->Show(Style({{EKind::Hair,TEXT("Hair.Lost")}}));
    TestTrue(TEXT("A missing mesh shows the original"),IsOriginal(Player));
    Body->Show(Style({{EKind::Face,TEXT("Face.B")}}));
    TestFalse(TEXT("Dressed"),IsOriginal(Player));
    Body->Show({});
    TestTrue(TEXT("The first lines again"),IsDressed(Player,{}));

    // Colors, with a material like the one the parts will have.
    auto* Paint=NewObject<UMaterial>(GetTransientPackage());
    auto* Tint=NewObject<UMaterialExpressionVectorParameter>(Paint);
    Tint->ParameterName=TEXT("TintColor");
    Paint->GetExpressionCollection().AddExpression(Tint);
    Paint->GetEditorOnlyData()->BaseColor.Expression=Tint;
    Paint->PostEditChange();
    UStaticMesh* Plain=Joint(Twin,TEXT("Body"))->GetStaticMesh();
    auto* Cloth=DuplicateObject<UStaticMesh>(Plain,GetTransientPackage());
    Cloth->SetMaterial(0,Paint);
    const FLinearColor Red(.8f,.1f,.05f);
    FTownDress Dress;
    Dress.Pieces={{TEXT("Body"),Cloth,{Red,Red}},{TEXT("Hair"),Cloth,{Red}},{TEXT("Hat"),Cloth,{FLinearColor::Green}},{TEXT("Nose"),Cloth,{}},{TEXT("ArmL"),Plain,{Red}}};
    Player->Wear(Dress);
    const auto Coat=[&](const TCHAR* Name){ return Cast<UMaterialInstanceDynamic>(Joint(Player,Name)->GetMaterial(0)); };
    FLinearColor Seen;
    TestTrue(TEXT("Painted"),Coat(TEXT("Body")) && Coat(TEXT("Body"))->Parent==Paint && Coat(TEXT("Body"))->GetVectorParameterValue(FMaterialParameterInfo(TEXT("TintColor")),Seen) && Seen.Equals(Red));
    TestTrue(TEXT("One material for one color"),Coat(TEXT("Body"))==Coat(TEXT("Hair")) && Coat(TEXT("Hat")) && Coat(TEXT("Hat"))!=Coat(TEXT("Hair")));
    TestTrue(TEXT("Everything else keeps its material"),!Coat(TEXT("Nose")) && !Joint(Player,TEXT("ArmL"))->GetNumOverrideMaterials() && Joint(Player,TEXT("ArmL"))->GetMaterial(0)==Plain->GetMaterial(0));
    Player->Wear({});
    TestTrue(TEXT("No paint is left"),IsOriginal(Player));

    // The save of one person.
    auto* Styles=World->GetSubsystem<UTownStyleSubsystem>();
    auto* Saves=World->GetSubsystem<UTownOrchardSaveSubsystem>();
    const auto Chosen=Style({{EKind::Hair,TEXT("Hair.B")},{EKind::Hat,TEXT("Hat.Sold")},{EKind::TopColor,TEXT("TopColor.B")}});
    Player->Inventory->TryAdd(TownItems::Rod);
    Styles->Restore(*Player,Chosen);
    World->GetSubsystem<UTownNameSubsystem>()->Restore(*Player,TEXT("토리"));
    TestTrue(TEXT("A name does not change the look"),UTownStyleSubsystem::Chosen(Player)==Chosen);
    TArray<uint8> Bytes;
    auto* Data=Saves->Capture(Player);
    UGameplayStatics::SaveGameToMemory(Data,Bytes);
    auto* Back=Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if (!TestTrue(TEXT("Read again"),Back && Back->Version==13 && Back->Personal.Style==Chosen)) return false;
    TestTrue(TEXT("Put on"),Saves->RestorePersonal(Twin,Back) && UTownStyleSubsystem::Chosen(Twin)==Chosen && On(Twin,TEXT("Hat"))==TEXT("SM_CherryTree"));
    TestEqual(TEXT("With the name"),UTownNameSubsystem::Chosen(Twin),FString(TEXT("토리")));
    Back->Personal.Style.Hair=TEXT("Hair.Gone");
    TestTrue(TEXT("An ID that is gone"),Saves->RestorePersonal(Twin,Back) && On(Twin,TEXT("Hair"))==TEXT("SM_Carp") && On(Twin,TEXT("Hat"))==TEXT("SM_CherryTree"));
    // Files from before this, also of version 13, do not mention a look.
    for (const int32 Number : {3,12,13})
    {
        Styles->Restore(*Twin,Chosen);
        Styles->Restore(*Player,{});
        auto* Old=Saves->Capture(Player);
        Old->SetVersion(Number);
        Bytes.Reset();
        UGameplayStatics::SaveGameToMemory(Old,Bytes);
        const ANSICHAR Word[]="FTownStyle";
        bool bMentioned=false;
        for (int32 I=0;I+8<Bytes.Num() && !bMentioned;++I) bMentioned=!FMemory::Memcmp(&Bytes[I],Word+1,9);
        TestFalse(TEXT("Written as before"),bMentioned);
        const auto* Read=Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
        TestTrue(FString::Printf(TEXT("Version %d has chosen nothing"),Number),Read && Saves->RestorePersonal(Twin,Read) && UTownStyleSubsystem::Chosen(Twin).IsPlain() && IsDressed(Twin,{}));
    }
    for (AActor* User : TArray<AActor*>{Player,Twin,Resident}) User->Destroy();
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownStyleSleeveTest,"SubProject.GAS.StyleSleeves",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTownStyleSleeveTest::RunTest(const FString& Parameters)
{
    using namespace TownStyleTest;
    TownStyles::TestOptions().Empty();
    UWorld* World=FAutomationEditorCommonUtils::CreateNewMap();
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Player=World->SpawnActor<ATownPlayerCharacter>(Params);
    if (!TestNotNull(TEXT("A player"),Player)) return false;
    Player->DispatchBeginPlay();
    const auto Look=Style({{EKind::Skin,TEXT("Skin.Cocoa")},{EKind::TopColor,TEXT("TopColor.Coral")}});
    const FLinearColor Skin(TownStyles::Find(EKind::Skin,Look.Skin)->Color),Top(TownStyles::Find(EKind::TopColor,Look.TopColor)->Color);
    const auto Paint=[Player](const TCHAR* Name,int32 Slot)
    {
        FLinearColor Color=FLinearColor::Transparent;
        if (auto* Material=Joint(Player,Name)->GetMaterial(Slot)) Material->GetVectorParameterValue(FMaterialParameterInfo(TEXT("TintColor")),Color);
        return Color;
    };
    auto Dress=TownStyles::Dress(Look);
    Player->Wear(Dress);
    for (const TCHAR* Name : {TEXT("ForearmL"),TEXT("ForearmR")})
    {
        auto* Piece=Dress.Pieces.FindByPredicate([Name](const FTownDressPiece& Each){ return Each.Joint==Name; });
        if (!TestTrue(TEXT("The hand, then the sleeve"),Piece && Piece->Tints==TArray<FLinearColor>{Skin,Top})) return false;
        TestTrue(TEXT("The bare forearm is skin and nothing else"),Joint(Player,Name)->GetNumMaterials()==1 && Joint(Player,Name)->GetNumOverrideMaterials()==1 && Paint(Name,0)==Skin);
        // Any mesh with two colors stands in for a long sleeve.
        Piece->Mesh=Joint(Player,TEXT("Body"))->GetStaticMesh();
    }
    Player->Wear(Dress);
    for (const TCHAR* Name : {TEXT("ForearmL"),TEXT("ForearmR")})
        TestTrue(TEXT("A long sleeve in the color of the top"),Joint(Player,Name)->GetNumMaterials()==2 && Paint(Name,0)==Skin && Paint(Name,1)==Top && !(Skin==Top));
    Player->Destroy();
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownGuestStyleTest,"SubProject.Multiplayer.StylePIE",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTownGuestStyleTest::RunTest(const FString& Parameters)
{
    using namespace TownStyleTest;
    const auto Party=OpenWindows(this,3);
    if (!Party) return false;
    TownStyles::TestOptions()=Sample();
    auto& P=*Party;
    struct FCount { int32 Sent=0,Changes=0; FString Last; };
    const auto Count=MakeShared<FCount>();
    auto& C=*Count;
    const auto Step=[this](const TCHAR* Name,TFunction<bool()> Do){ ADD_LATENT_AUTOMATION_COMMAND(FTownGuestStep(this,Name,0.,MoveTemp(Do))); };
    const auto Everywhere=[Party,&P](int32 Who,const TCHAR* Part,const TCHAR* Mesh)
    {
        for (const auto& In : P.Windows) if (See(In,P[0]) && On(See(In,P[Who]),Part)!=Mesh) return false;
        return true;
    };
    const auto Pause=[Step,Party,&P]
    {
        Step(TEXT("A moment"),[Party,&P]{ P.Since=FPlatformTime::Seconds(); return true; });
        Step(TEXT("Passed"),[Party,&P]{ return FPlatformTime::Seconds()-P.Since>1.3; });
    };
    Step(TEXT("Everybody chooses"),[this,Party,&P]
    {
        for (const auto& In : P.Windows)
        {
            // A new island each.
            const auto Given=UTownStyleSubsystem::Chosen(In.Player());
            TestTrue(TEXT("The clothes of the first day"),In.Disk()->Personal.Style==Given && IsDressed(In.Player(),Given));
            // What they wear is what they own, and the looks below are all in the first lines.
            if (In.Player()!=P[2].Player()) In.Get<UTownStyleSubsystem>()->Restore(*In.Player(),{});
        }
        // The last one keeps them. Not the first line, so that there is something to see.
        for (int32 Try=0;Try<200 && (UTownStyleSubsystem::Chosen(P[2].Player()).Hat.IsNone() || UTownStyleSubsystem::Chosen(P[2].Player()).TopColor.IsNone());++Try)
        {
            P[2].Get<UTownStyleSubsystem>()->Restore(*P[2].Player(),{});
            P[2].Get<UTownStyleSubsystem>()->GiveFirstClothes(*P[2].Player());
        }
        const auto Once=UTownStyleSubsystem::Chosen(P[2].Player());
        for (int32 Try=0;Try<20;++Try) P[2].Get<UTownStyleSubsystem>()->GiveFirstClothes(*P[2].Player());
        TestTrue(TEXT("Given once"),Once==Style({{EKind::Hat,TEXT("Hat.None")},{EKind::TopColor,TEXT("TopColor.B")}}) && UTownStyleSubsystem::Chosen(P[2].Player())==Once);
        auto* Styles=P[1].Get<UTownStyleSubsystem>();
        TestTrue(TEXT("The guest"),Styles->Choose(*P[1].Player(),Style({{EKind::Hair,TEXT("Hair.B")},{EKind::Skin,TEXT("Skin.B")}})));
        TestFalse(TEXT("Not in the list"),Styles->Choose(*P[1].Player(),Style({{EKind::Hair,TEXT("Hair.Gone")}})));
        TestFalse(TEXT("Not bought"),Styles->Choose(*P[1].Player(),Style({{EKind::Hat,TEXT("Hat.Sold")}})));
        TestEqual(TEXT("Nothing changed"),On(P[1].Player(),TEXT("Hair")),FString(TEXT("SM_Bass")));
        TestTrue(TEXT("The host"),P[0].Get<UTownStyleSubsystem>()->Choose(*P[0].Player(),Style({{EKind::Face,TEXT("Face.B")}})));
        P.Since=FPlatformTime::Seconds();
        return true;
    });
    Step(TEXT("The first guest"),[this,Party,&P]{ return FPlatformTime::Seconds()-P.Since>1. && TestTrue(TEXT("On the way"),Visit(P,1)); });
    Step(TEXT("Seen as at home"),[this,Party,&P,Everywhere]
    {
        if (!P[1].Away() || !See(P[0],P[1]) || !See(P[1],P[0]) || !Everywhere(1,TEXT("Hair"),TEXT("SM_Bass")) || !Everywhere(0,TEXT("Head"),TEXT("SM_Miso_Head"))) return false;
        TestTrue(TEXT("In the guest's own save"),P[1].Disk()->Personal.Style==Style({{EKind::Hair,TEXT("Hair.B")},{EKind::Skin,TEXT("Skin.B")}}) && P[1].Disk()->Personal.Version==13);
        TestTrue(TEXT("Not in the host's"),P[0].Disk()->Personal.Style==Style({{EKind::Face,TEXT("Face.B")}}));
        return TestTrue(TEXT("Another look"),P[1].Get<UTownStyleSubsystem>()->Choose(*P[1].Player(),Style({{EKind::Hair,TEXT("Hair.B")},{EKind::Hat,TEXT("Hat.None")}})));
    });
    Step(TEXT("Changed for the host"),[this,Party,&P,Everywhere]
    {
        if (!Everywhere(1,TEXT("Hair"),TEXT("SM_Cherry")) || !Everywhere(1,TEXT("Hat"),TEXT(""))) return false;
        return TestTrue(TEXT("The late one"),Visit(P,2));
    });
    Step(TEXT("Seen by the one who came late"),[this,Party,&P,Everywhere]
    {
        if (!P[2].Away() || !See(P[2],P[1]) || !See(P[2],P[0]) || !See(P[1],P[2]) || !See(P[0],P[2]) ||
            !Everywhere(1,TEXT("Hair"),TEXT("SM_Cherry")) || !Everywhere(0,TEXT("Head"),TEXT("SM_Miso_Head"))) return false;
        for (const auto& In : P.Windows)
            if (const auto Given=UTownStyleSubsystem::Chosen(P[2].Player()); !(See(In,P[2])->Style->Get()==Given)) return false;
            else TestTrue(TEXT("The first clothes of somebody who never chose"),!Given.IsPlain() && IsDressed(See(In,P[2]),Given) && On(See(In,P[2]),TEXT("Hat")).IsEmpty());
        for (const auto& In : P.Windows)
            for (auto* Resident : In.Get<UTownNeighborSubsystem>()->Residents()) TestTrue(TEXT("Residents"),IsOriginal(Resident));
        // The host changes too.
        return TestTrue(TEXT("The host's hair"),P[0].Get<UTownStyleSubsystem>()->Choose(*P[0].Player(),Style({{EKind::Hair,TEXT("Hair.B")}})));
    });
    Step(TEXT("The host for everybody"),[this,Party,&P,Everywhere]
    {
        if (!Everywhere(0,TEXT("Hair"),TEXT("SM_Bass")) || !Everywhere(0,TEXT("Head"),TEXT("SM_Pip_Head"))) return false;
        // A game that does not check what it sends. What it says about a hat from the shop cannot be disproved.
        P[1].Player()->Card->ServerShow({TEXT("하늘"),Style({{EKind::Hair,TEXT("Nose.A")},{EKind::Hat,TEXT("Hat.Sold")},{EKind::Face,TEXT("Face.Gone")}})});
        return true;
    });
    Step(TEXT("Only what is in the list"),[this,Party,&P]
    {
        for (const int32 In : {0,2})
            if (On(See(P[In],P[1]),TEXT("Hat"))!=TEXT("SM_CherryTree") || On(See(P[In],P[1]),TEXT("Hair"))!=TEXT("SM_Carp") || On(See(P[In],P[1]),TEXT("Head"))!=TEXT("SM_Pip_Head")) return false;
        TestEqual(TEXT("With the name"),UTownNameSubsystem::NameOf(See(P[2],P[1])),FString(TEXT("하늘")));
        TestTrue(TEXT("The host passes on nothing else"),See(P[0],P[1])->Style->Get()==Style({{EKind::Hat,TEXT("Hat.Sold")}}));
        return TestEqual(TEXT("The guest's own screen is their own"),On(P[1].Player(),TEXT("Hair")),FString(TEXT("SM_Cherry")));
    });
    Pause();
    Step(TEXT("Many at once"),[Party,Count,&P,&C]{ C.Last=On(See(P[0],P[1]),TEXT("Hair")); return true; });
    Step(TEXT("Only a few are shown"),[this,Party,Count,&P,&C]
    {
        const FString Now=On(See(P[0],P[1]),TEXT("Hair"))+On(See(P[0],P[1]),TEXT("Head"));
        C.Changes+=Now!=C.Last;
        C.Last=Now;
        // One in every frame, each different from the one before.
        if (C.Sent<31) P[1].Player()->Card->ServerShow({TEXT("하늘"),++C.Sent%2 ? Style({{EKind::Hair,TEXT("Hair.B")}}) : Style({{EKind::Face,TEXT("Face.B")}})});
        return C.Sent==31 && Now==TEXT("SM_BassSM_Pip_Head") && TestTrue(TEXT("Changed seldom"),C.Changes<=4);
    });
    Pause();
    Step(TEXT("Still the last one"),[this,Party,&P]{ return TestEqual(TEXT("Hair"),On(See(P[2],P[1]),TEXT("Hair")),FString(TEXT("SM_Bass"))); });
    Step(TEXT("Back to the first lines"),[this,Party,&P]{ return TestTrue(TEXT("Nothing chosen"),P[1].Get<UTownStyleSubsystem>()->Choose(*P[1].Player(),{})); });
    Step(TEXT("The first lines for everybody"),[this,Party,&P]
    {
        for (const auto& In : P.Windows) if (!IsDressed(See(In,P[1]),{})) return false;
        TestTrue(TEXT("Chosen once more"),P[1].Get<UTownStyleSubsystem>()->Choose(*P[1].Player(),Style({{EKind::Face,TEXT("Face.B")}})));
        P.Since=FPlatformTime::Seconds();
        return true;
    });
    Step(TEXT("Goes home"),[Party,&P]{ if (FPlatformTime::Seconds()-P.Since<1.) return false; P[1].Session()->Leave(); return true; });
    Step(TEXT("The same at home"),[this,Party,&P]
    {
        if (!P[1].AtHome() || On(P[1].Player(),TEXT("Head"))!=TEXT("SM_Miso_Head")) return false;
        return TestTrue(TEXT("Saved"),P[1].Disk()->Personal.Style==Style({{EKind::Face,TEXT("Face.B")}}));
    });
    CloseWindows(this,Party);
    ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([]{ TownStyles::TestOptions().Empty(); },.1f));
    return true;
}
#endif
