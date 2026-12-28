// Records play as numbered frames for the development diary videos. See Tools/Dev/reel.ps1.
#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AbilitySystemComponent.h"
#include "Async/Async.h"
#include "Camera/CameraComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Inventory/TownStorageComponent.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/HUDHitBox.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "NPC/Personality/TownResidentData.h"
#include "NPC/Service/TownServiceNPC.h"
#include "Object/Building/TownDoor.h"
#include "Object/Collectible/TownAppleTree.h"
#include "Object/Collectible/TownPickup.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Decoration/TownDecorator.h"
#include "Player/Input/TownController.h"
#include "Player/Phone/TownPhoneView.h"
#include "Player/UI/TownHUD.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Harvest/TownHarvestSubsystem.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "Town/Museum/TownExhibit.h"
#include "Town/Museum/TownMuseumSubsystem.h"
#include "UnrealClient.h"
#include "UObject/UObjectIterator.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

namespace TownReel
{
struct FCue
{
    float At;
    TFunction<void()> Do;
};

struct FClip
{
    FString Name;
    float Length;
    // Runs in order before recording. Each step waits for rooms to finish changing.
    TArray<TFunction<void()>> Setup;
    TArray<FCue> Cues;
    // Field of view outside, and in a room where the walls should fill the frame.
    float Lens = 46;
    float Inside = 38;
    bool bHud = true;
};

// One take after another. Time is fixed at 30 frames a second, however long a frame takes to save.
class FReel : public TSharedFromThis<FReel>
{
public:
    UWorld* World=nullptr;
    ATownController* PC=nullptr;
    ATownPlayerCharacter* User=nullptr;
    ATownHUD* HUD=nullptr;
    TArray<FClip> Clips;

    TArray<FVector> Path;
    TFunction<void()> OnReached;
    bool bWalking=false;
    FVector2D Pointer=FVector2D(-1,-1),From,To;
    float Travel=0,Moved=0;
    bool bPress=false;
    TFunction<void()> OnArrive;

    void Start()
    {
        FWorldDelegates::OnWorldTickStart.AddSP(this,&FReel::Tick);
        UGameViewportClient::OnScreenshotCaptured().AddSP(this,&FReel::Save);
    }

    // Walks around whatever is in the way.
    void Walk(FVector Where,TFunction<void()> Then=nullptr)
    {
        Path=Route(User->GetActorLocation(),Where);
        OnReached=MoveTemp(Then);
        bWalking=true;
    }
    TArray<FVector> Route(FVector Begin,FVector Finish) const
    {
        constexpr float Cell=25;
        Finish.Z=Begin.Z;
        const FIntPoint Last(FMath::RoundToInt32((Finish.X-Begin.X)/Cell),FMath::RoundToInt32((Finish.Y-Begin.Y)/Cell));
        const FIntPoint Low=FIntPoint(FMath::Min(0,Last.X)-16,FMath::Min(0,Last.Y)-16),High(FMath::Max(0,Last.X)+16,FMath::Max(0,Last.Y)+16);
        const auto Where=[&](FIntPoint At){ return Begin+FVector(At.X*Cell,At.Y*Cell,0); };
        FCollisionQueryParams Rules;
        Rules.AddIgnoredActor(User);
        TMap<FIntPoint,FIntPoint> Came{{FIntPoint::ZeroValue,FIntPoint::ZeroValue}};
        TArray<FIntPoint> Open{FIntPoint::ZeroValue};
        for (int32 I=0;I<Open.Num() && !Came.Contains(Last);++I)
            for (const FIntPoint Way : {FIntPoint(1,0),FIntPoint(-1,0),FIntPoint(0,1),FIntPoint(0,-1),FIntPoint(1,1),FIntPoint(1,-1),FIntPoint(-1,1),FIntPoint(-1,-1)})
            {
                const FIntPoint Next=Open[I]+Way;
                if (Next.X<Low.X || Next.Y<Low.Y || Next.X>High.X || Next.Y>High.Y || Came.Contains(Next)) continue;
                if (Next!=Last && World->OverlapBlockingTestByChannel(Where(Next)+FVector(0,0,12),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(38,60),Rules)) continue;
                Came.Add(Next,Open[I]);
                Open.Add(Next);
            }
        TArray<FVector> Found{Finish};
        if (!Came.Contains(Last)) { UE_LOG(LogTemp,Error,TEXT("Reel %s finds no way"),*Clips[Index].Name); return Found; }
        for (FIntPoint At=Came[Last];At!=FIntPoint::ZeroValue;At=Came[At]) Found.Insert(Where(At),0);
        return Found;
    }
    // How many tall things stand in this box of ground.
    int32 Crowd(const FBox2D& Ground,const AActor* Except=nullptr) const
    {
        int32 Count=0;
        const auto Test=[&](const FBoxSphereBounds& Bounds)
        {
            if (Bounds.BoxExtent.X>2500 || Bounds.Origin.Z+Bounds.BoxExtent.Z<110) return;
            const FVector2D Half(Bounds.BoxExtent.X,Bounds.BoxExtent.Y),Mid(Bounds.Origin.X,Bounds.Origin.Y);
            if (Ground.Intersect(FBox2D(Mid-Half,Mid+Half))) ++Count;
        };
        for (TObjectIterator<UStaticMeshComponent> It;It;++It)
        {
            if (It->GetWorld()!=World || !It->GetStaticMesh() || !It->IsVisible() || !It->GetOwner() || It->GetOwner()==Except || It->GetOwner()->IsA<APawn>()) continue;
            if (const auto* Many=Cast<UInstancedStaticMeshComponent>(*It))
                for (int32 I=0;I<Many->GetInstanceCount();++I)
                {
                    FTransform Place;
                    Many->GetInstanceTransform(I,Place,true);
                    Test(Many->GetStaticMesh()->GetBounds().TransformBy(Place));
                }
            else Test(It->Bounds);
        }
        return Count;
    }
    void Press() const { User->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()); }
    void Stand(FVector Place,float Yaw)
    {
        Place.Z=92;
        bWalking=false;
        User->SetActorLocationAndRotation(Place,FRotator(0,Yaw,0),false,nullptr,ETeleportType::TeleportPhysics);
    }
    void Aim(FVector2D Pixel,float Seconds,TFunction<void()> Then)
    {
        From=Pointer.X<0 ? Pixel+FVector2D(260,340) : Pointer;
        To=Pixel;
        Travel=Seconds;
        Moved=0;
        OnArrive=MoveTemp(Then);
    }
    // Moves to the drawn button and presses it there.
    void Click(FName Button,float Seconds=.45f)
    {
        const auto* Box=HUD->GetHitBoxWithName(Button);
        if (!Box) { UE_LOG(LogTemp,Error,TEXT("Reel %s has no button %s"),*Clips[Index].Name,*Button.ToString()); return; }
        int32 W,H,Hits=0;
        PC->GetViewportSize(W,H);
        FVector2D Sum=FVector2D::ZeroVector;
        for (int32 Y=0;Y<H;Y+=6) for (int32 X=0;X<W;X+=6)
            if (Box->Contains(FVector2D(X,Y))) { Sum+=FVector2D(X,Y); ++Hits; }
        if (Hits) Aim(Sum/Hits,Seconds,[this,Button]{ PC->ClickBag(Button); });
    }
    ATownDoor* Door(FName Address,bool bPassage,bool bExit=false) const
    {
        for (TActorIterator<ATownDoor> It(World);It;++It)
            if (It->bExit==bExit && It->bPassage==bPassage && (bExit || It->Address==Address)) return *It;
        UE_LOG(LogTemp,Error,TEXT("Reel has no door %s"),*Address.ToString());
        return nullptr;
    }
    void Enter(FName Address,bool bPassage)
    {
        if (auto* It=Door(Address,bPassage)) { Stand(It->Landing(),It->GetActorRotation().Yaw+180); Press(); }
    }
    FVector Room(float X,float Y) const
    {
        return World->GetSubsystem<UTownRoomSubsystem>()->CurrentGrid()->GetActorLocation()+FVector(X,Y,0);
    }
    void Lens(float Degrees) const
    {
        if (auto* Eye=PC->GetViewTarget() ? PC->GetViewTarget()->FindComponentByClass<UCameraComponent>() : nullptr) Eye->SetFieldOfView(Degrees);
    }
    // Puts a piece of furniture down with the mouse, on the first free cell of the list.
    void Drop(FName Item,TArray<FIntPoint> Cells,float Seconds=.4f)
    {
        auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
        for (const auto Cell : Cells)
        {
            if (Layout->CanPlace({Item,Cell,PC->Decorator()->Rotation()})!=ETownEditResult::Ok) continue;
            FVector2D Pixel;
            PC->ProjectWorldLocationToScreen(PC->Decorator()->OnScreenGround(Layout->ActiveGrid()->CellCenter(Cell)),Pixel);
            Aim(Pixel,Seconds,[this]
            {
                for (const auto Event : {IE_Pressed,IE_Released})
                    PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::LeftMouseButton,Event,FPlatformTime::Cycles64()));
            });
            return;
        }
        UE_LOG(LogTemp,Error,TEXT("Reel cannot place %s"),*Item.ToString());
    }

private:
    int32 Index=0,Step=0,Cue=0,Frame=0,Saved=0;
    float Clock=-1,Pause=1.5f;
    TArray<FString> Track;
    TArray<TFuture<void>> Writing;

    FString Folder() const { return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Reel")/Clips[Index].Name); }

    void Tick(UWorld* Ticked,ELevelTick,float Seconds)
    {
        if (Ticked!=World || Index>=Clips.Num()) return;
#if WITH_EDITOR
        if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) return;
#endif
        auto& Clip=Clips[Index];
        if (Clock<0)
        {
            Pause-=Seconds;
            if (Pause>0 || HUD->IsLoadingVillage() || World->GetSubsystem<UTownRoomSubsystem>()->IsChangingRooms()) return;
            if (Step<Clip.Setup.Num())
            {
                Clip.Setup[Step++]();
                Pause=.9f;
                return;
            }
            Clock=0;
            Cue=Frame=Saved=0;
            Track.Reset();
            IFileManager::Get().MakeDirectory(*Folder(),true);
        }
        while (Cue<Clip.Cues.Num() && Clip.Cues[Cue].At<=Clock+.001f) Clip.Cues[Cue++].Do();
        bPress=false;
        if (Travel>0)
        {
            Moved+=Seconds;
            const float Part=FMath::Min(1.f,Moved/Travel);
            Pointer=FMath::Lerp(From,To,FMath::InterpEaseInOut(0.f,1.f,Part,2.2f));
            PC->TestPointer=Pointer;
            if (Part>=1)
            {
                Travel=0;
                bPress=true;
                auto Then=MoveTemp(OnArrive);
                if (Then) Then();
            }
        }
        if (bWalking)
        {
            while (Path.Num() && FVector::Dist2D(Path[0],User->GetActorLocation())<(Path.Num()>1 ? 40 : 14)) Path.RemoveAt(0);
            if (Path.Num()) User->AddMovementInput((Path[0]-User->GetActorLocation()).GetSafeNormal2D());
            else
            {
                bWalking=false;
                auto Then=MoveTemp(OnReached);
                OnReached=nullptr;
                if (Then) Then();
            }
        }
        // Rooms bring their own camera, so the lens is set again after a door.
        Lens(World->GetSubsystem<UTownRoomSubsystem>()->CurrentAddress().IsNone() ? Clip.Lens : Clip.Inside);
        HUD->bShowHUD=Clip.bHud;
        int32 W,H;
        PC->GetViewportSize(W,H);
        Track.Add(FString::Printf(TEXT("[%.4f,%.4f,%d]"),Pointer.X/W,Pointer.Y/H,bPress ? 1 : 0));
        FScreenshotRequest::RequestScreenshot(Folder()/TEXT("frame.png"),false,false);
        ++Frame;
        Clock+=Seconds;
        if (Clock<Clip.Length) return;

        FFileHelper::SaveStringToFile(TEXT("[")+FString::Join(Track,TEXT(","))+TEXT("]"),*(Folder()/TEXT("pointer.json")));
        for (auto& Each : Writing) Each.Wait();
        Writing.Reset();
        UE_LOG(LogTemp,Display,TEXT("Reel %s: %d frames, %d saved"),*Clip.Name,Frame,Saved);
        Clock=-1;
        Step=0;
        Pause=.6f;
        bWalking=false;
        Travel=0;
        OnReached=nullptr;
        HUD->bShowHUD=true;
        Pointer=FVector2D(-1,-1);
        PC->TestPointer=Pointer;
        if (PC->IsOnPhone()) PC->TogglePhone();
        if (PC->IsReadingCatalog()) PC->ToggleCatalog();
        if (PC->bBagOpen) PC->ToggleBag();
        if (PC->IsDecorating()) PC->Decorator()->Finish();
        World->GetSubsystem<UTownInteractionSubsystem>()->CancelFor(User);
        if (++Index<Clips.Num()) return;
        UE_LOG(LogTemp,Display,TEXT("Reel Gallery finished"));
        FPlatformMisc::RequestExit(false);
    }

    void Save(int32 W,int32 H,const TArray<FColor>& Pixels)
    {
        if (Index>=Clips.Num() || Clock<0) return;
        const FString File=Folder()/FString::Printf(TEXT("%04d.jpg"),Saved++);
        while (Writing.Num()>=10) { Writing[0].Wait(); Writing.RemoveAt(0); }
        Writing.Add(Async(EAsyncExecution::ThreadPool,[File,W,H,Copy=Pixels]() mutable
        {
            for (auto& Pixel : Copy) Pixel.A=255;
            FImageUtils::SaveImageByExtension(*File,FImageView(Copy.GetData(),W,H),94);
        }));
    }
};

TSharedPtr<FReel> Playing;

void Script(FReel& R)
{
    using namespace TownItems;
    FReel* Me=&R;
    UWorld* World=R.World;
    auto* PC=R.PC;
    auto* User=R.User;
    auto* Bag=User->Inventory.Get();
    auto* Museum=World->GetSubsystem<UTownMuseumSubsystem>();
    auto* Actions=World->GetSubsystem<UTownInteractionSubsystem>();
    const FName Hall=UTownMuseumSubsystem::Hall;
    const auto Kind=[](const TCHAR* Prefix,FName Item){ return FName(Prefix,int32(Find(Item)-TownItems::Catalog().GetData())+1); };
    const auto App=[](ETownPhoneApp Id){ return FName(TEXT("PhoneApp"),int32(Id)+1); };
    const auto Empty=[=]{ for (int32 I=0;I<Bag->Capacity;++I) while (!Bag->GetSlot(I).IsEmpty() && Bag->GetSlot(I).Item!=Rod) Bag->RemoveAt(I); };
    const auto Out=[=]
    {
        if (World->GetSubsystem<UTownRoomSubsystem>()->CurrentAddress().IsNone()) return;
        if (auto* It=Me->Door(NAME_None,false,true)) { Me->Stand(It->Landing()-It->GetActorForwardVector()*60,0); Me->Press(); }
    };
    const auto Noon=[=]{ World->GetSubsystem<UTownClockSubsystem>()->SkipTo(ETownPhase::Afternoon); };

    // Up to the museum and in.
    R.Clips.Add({TEXT("enter"),5.2f,{Noon,[=]
    {
        Museum->Restore(UTownMuseumSubsystem::Wanted());
        auto* It=Me->Door(Hall,false);
        Me->Stand(It->Landing()+It->GetActorForwardVector()*430,It->GetActorRotation().Yaw+180);
    }},{{.3f,[=]{ Me->Walk(Me->Door(Hall,false)->Landing(),[=]{ Me->Press(); }); }}},50});

    // Donating at the desk.
    R.Clips.Add({TEXT("donate"),5.f,{[=]
    {
        Museum->Restore({Apple,Peach,Minnow,Carp,Trout,Tang,FossilEgg,FossilTooth,FossilAmmonite});
        Empty();
        for (const FName Item : {FossilSkullRex,FossilSkullTricera,FossilAmber,Koi,Clown}) Bag->TryAdd(Item);
        for (TActorIterator<ATownServiceNPC> It(World);It;++It)
            if (It->Profile && It->Profile->Id==TEXT("Beodeul")) Me->Stand(It->GetActorLocation()+It->GetActorForwardVector()*165+It->GetActorRightVector()*72,0);
        Me->Press();
    },[=]{ PC->ClickBag(FName(TEXT("SvcJob"),int32(ETownService::Museum)+1)); PC->ClickBag(FName(TEXT("SvcPart"),3)); }},
    {{.5f,[=]{ Me->Click(FName(TEXT("SvcGive"),UTownMuseumSubsystem::Wanted().Find(FossilSkullRex)+1),.6f); }},
     {2.0f,[=]{ Me->Click(FName(TEXT("SvcGive"),UTownMuseumSubsystem::Wanted().Find(FossilSkullTricera)+1),.5f); }},
     {3.3f,[=]{ Me->Click(FName(TEXT("SvcPart"),2),.5f); }}}});

    // From the hall through a passage.
    R.Clips.Add({TEXT("passage"),4.6f,{[=]{ Museum->Restore(UTownMuseumSubsystem::Wanted()); Empty(); Me->Stand(Me->Room(-120,0),90); }},
    {{.2f,[=]{ Me->Walk(Me->Door(TEXT("MuseumFish"),true)->Landing(),[=]{ Me->Press(); }); }}}});
    R.Clips.Last().Setup.Insert([=]{ if (World->GetSubsystem<UTownRoomSubsystem>()->CurrentAddress()!=Hall) Me->Enter(Hall,false); },0);

    R.Clips.Add({TEXT("fish"),5.f,{[=]{ Me->Stand(Me->Room(-840,-700),90); }},{{.1f,[=]{ Me->Walk(Me->Room(-840,850)); }}}});
    R.Clips.Add({TEXT("hub"),.2f,{[=]{ Me->Enter(Hall,true); },[=]{ Me->Enter(TEXT("MuseumFossil"),true); }},{}});
    R.Clips.Add({TEXT("bones"),5.2f,{[=]{ Me->Stand(Me->Room(-820,-560),45); }},{{.1f,[=]{ Me->Walk(Me->Room(-560,60)); }},{2.6f,[=]{ Me->Walk(Me->Room(-560,640)); }}},46,56});
    // The same hall without buttons, for the title.
    R.Clips.Add({TEXT("hero"),5.f,{[=]{ Me->Stand(Me->Room(-1000,-60),0); }},{{.1f,[=]{ Me->Walk(Me->Room(-470,-60)); }}},46,50,false});
    R.Clips.Add({TEXT("skulls"),4.f,{[=]{ Me->Stand(Me->Room(-840,-900),90); }},{{.1f,[=]{ Me->Walk(Me->Room(-840,850)); }}}});

    R.Clips.Add({TEXT("hub2"),.2f,{[=]{ Me->Enter(Hall,true); },[=]{ Me->Enter(TEXT("MuseumFruit"),true); }},{}});
    R.Clips.Add({TEXT("fruits"),4.6f,{[=]{ Me->Stand(Me->Room(-760,-560),90); }},{{.1f,[=]{ Me->Walk(Me->Room(-760,850)); }}},46,44});

    // Three kinds of fruit.
    int32 Tree=0;
    for (const FName Fruit : {Peach,Persimmon,Orange})
    {
        const auto Trunk=[=]
        {
            ATownAppleTree* Best=nullptr;
            int32 Least=0;
            for (TActorIterator<ATownAppleTree> It(World);It;++It)
            {
                if (It->Kind!=Fruit) continue;
                const FVector2D At(It->GetActorLocation());
                const int32 Around=Me->Crowd(FBox2D(At+FVector2D(-1150,-260),At+FVector2D(-70,330)),*It);
                if (!Best || Around<Least) { Best=*It; Least=Around; }
            }
            return Best->GetActorLocation();
        };
        R.Clips.Add({FString::Printf(TEXT("fruit%d"),Tree++),4.4f,{[=]{ Me->Enter(Hall,true); },Out,Noon,[=]{ Empty(); Me->Stand(Trunk()+FVector(-330,150,0),0); }},
        {{.1f,[=]{ Me->Walk(Trunk()+FVector(-150,60,0)); }},{.9f,[=]{ Me->Press(); }},{2.5f,[=]{ Me->Press(); }},{2.9f,[=]{ Me->Press(); }},{3.3f,[=]{ Me->Press(); }}},40});
        if (Tree>1) R.Clips.Last().Setup.RemoveAt(0,2);
    }

    // The sea.
    for (int32 Take=0;Take<5;++Take)
        R.Clips.Add({FString::Printf(TEXT("sea%d"),Take),5.6f,{Noon,[=]{ Empty(); if (!PC->HasRod()) Actions->ToggleRod(User); Me->Stand(FVector(3400,-40,0),0); }},
        {{.1f,[=]{ Me->Walk(FVector(3560,0,0)); }},
         {.8f,[=]{ if (auto* Spot=Actions->FindNearest(User)) Spot->BiteDelay=1.7f; Me->Press(); }},
         {1.2f,[=]{ Me->Press(); }},
         {3.4f,[=]{ Me->Press(); }}},40});

    const auto Lawn=[=]
    {
        FVector2D Best(0,0);
        int32 Least=MAX_int32;
        for (int32 X=-2000;X<=2000;X+=125) for (int32 Y=-2400;Y<=2400;Y+=125)
        {
            const FVector2D At(X,Y);
            const int32 Around=Me->Crowd(FBox2D(At+FVector2D(-1050,-200),At+FVector2D(-450,400)))+
                Me->Crowd(FBox2D(At+FVector2D(-450,-420),At+FVector2D(200,480)));
            if (Around<Least || (Around==Least && At.SizeSquared()<Best.SizeSquared())) { Best=At; Least=Around; }
        }
        UE_LOG(LogTemp,Display,TEXT("Reel lawn %s (%d around)"),*Best.ToString(),Least);
        return FVector(Best,12);
    };
    // Fossils on the ground all look alike, also in the bag.
    R.Clips.Add({TEXT("fossil"),5.4f,{[=]
    {
        if (PC->HasRod()) Actions->ToggleRod(User);
        Empty();
        for (const FName Item : {Peach,Cherry,Clown,Tang}) Bag->TryAdd(Item,2);
        const FVector At=Lawn();
        int32 I=0;
        for (const FName Item : {FossilSkullRex,FossilAmber,FossilSkullPara})
            World->GetSubsystem<UTownHarvestSubsystem>()->SpawnItem(Item,At+FVector(0,I*170,0),At+FVector(0,I++*170,0),0.f,true);
        Me->Stand(At+FVector(-60,-220,0),90);
    }},{{.1f,[=]{ Me->Walk(User->GetActorLocation()+FVector(0,600,0)); }},{.75f,[=]{ Me->Press(); }},{1.25f,[=]{ Me->Press(); }},{1.75f,[=]{ Me->Press(); }},{2.9f,[=]{ PC->ToggleBag(); }},
     {3.4f,[=]{ Me->Click(FName(TEXT("Slot"),Bag->FindSlot(FossilSkullRex)+1),.6f); }}},40});

    // The phone and its book.
    R.Clips.Add({TEXT("phone"),7.4f,{[=]
    {
        Empty();
        for (const auto& Spec : TownItems::Catalog())
            if ((Spec.IsFurniture() && GetTypeHash(Spec.Id.ToString())%3) || (Spec.bCollectible && Spec.Id!=Eel && Spec.Id!=Salmon && Spec.Id!=FossilFish && Spec.Id!=Angel))
                if (Bag->TryAdd(Spec.Id)) Bag->RemoveAt(Bag->FindSlot(Spec.Id));
        Museum->Restore({Apple,Peach,Minnow,Carp,Koi,Trout,Tang,Clown,FossilEgg,FossilTooth,FossilSkullRex});
        Me->Stand(FVector(-150,-330,0),180);
    },[]{},[]{},[]{}},{{.4f,[=]{ PC->TogglePhone(); }},{1.0f,[=]{ Me->Click(App(ETownPhoneApp::Book),.7f); }},
     {2.6f,[=]{ Me->Click(FName(TEXT("CatalogChapter"),2)); }},{3.8f,[=]{ Me->Click(FName(TEXT("CatalogChapter"),3)); }},{5.2f,[=]{ Me->Click(FName(TEXT("CatalogChapter"),4)); }}}});

    // Home: the storage, then decorating from it.
    R.Clips.Add({TEXT("storage"),4.6f,{[=]{ Me->Enter(TEXT("Player"),false); },[=]
    {
        Empty();
        for (const FName Item : {Sofa,PlushKoi,FishBowl}) Bag->TryAdd(Item);
        for (const FName Item : {Bed,Desk,Lamp,Planter,PlushWhale,PlushRex,BonesRex,AppleBasket,Shelf})
        {
            // Only what has been in the bag once can be placed.
            if (Bag->TryAdd(Item)) Bag->RemoveAt(Bag->FindSlot(Item));
            User->Storage->TryAdd(Item);
        }
        for (const FName Item : {Bed,Sofa}) Bag->TryAdd(Item,2);
        PC->TogglePhone();
    }},{{.3f,[=]{ Me->Click(App(ETownPhoneApp::Storage),.6f); }},{1.6f,[=]{ Me->Click(FName(TEXT("PhoneSlot"),Bag->FindSlot(Sofa)+1),.5f); }},{2.9f,[=]{ Me->Click(TEXT("PhoneMoveOne"),.5f); }}}});
    const auto Put=[=](float At,FName Item,TArray<FIntPoint> Cells)
    {
        return TArray<FCue>{{At,[=]{ Me->Click(Kind(TEXT("BuildItem"),Item),.35f); }},{At+.5f,[=]{ Me->Drop(Item,Cells,.4f); }}};
    };
    FClip Home{TEXT("decor"),7.4f,{[=]{ PC->Decorator()->Begin(PC); }},{},46,40};
    Home.Cues.Append(Put(.3f,Bed,{{1,0},{1,1},{0,0},{0,1}}));
    Home.Cues.Append(Put(1.4f,Desk,{{3,0},{4,0},{3,1},{4,1}}));
    Home.Cues.Append(Put(2.5f,Lamp,{{2,0},{0,0},{5,1},{0,3}}));
    Home.Cues.Append(Put(3.6f,Sofa,{{1,3},{0,3},{1,2},{3,3}}));
    Home.Cues.Append(Put(4.7f,Planter,{{5,0},{5,1},{5,2},{0,2}}));
    Home.Cues.Append(Put(5.8f,PlushKoi,{{4,2},{3,2},{4,3},{5,3}}));
    R.Clips.Add(MoveTemp(Home));

    // A moment in the finished room.
    R.Clips.Add({TEXT("home"),3.f,{[]{}},{{.3f,[=]{ Me->Walk(User->GetActorLocation()+FVector(-60,60,0)); }}},46,34});

    // Evening on the beach.
    R.Clips.Add({TEXT("end"),6.f,{Out,[=]{ World->GetSubsystem<UTownClockSubsystem>()->SkipTo(ETownPhase::Evening); Me->Stand(FVector(3480,-500,0),90); },[]{}},
    {{.1f,[=]{ Me->Walk(FVector(3480,1800,0)); }}},50,38,false});
}

FAutoConsoleCommandWithWorldAndArgs Record(TEXT("Town.Reel"),TEXT("Record play clips in -game -TownNoSave. Optional: names of the clips to keep."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Names,UWorld* World)
    {
        if (GIsEditor || !World || World->WorldType!=EWorldType::Game || !World->GetMapName().EndsWith(TEXT("L_Orchard")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) return;
        Playing=MakeShared<FReel>();
        Playing->World=World;
        Playing->PC=Cast<ATownController>(World->GetFirstPlayerController());
        Playing->User=Playing->PC ? Playing->PC->GetPawn<ATownPlayerCharacter>() : nullptr;
        Playing->HUD=Playing->PC ? Cast<ATownHUD>(Playing->PC->GetHUD()) : nullptr;
        if (!Playing->User || !Playing->HUD) { UE_LOG(LogTemp,Error,TEXT("Reel has no player")); return; }
        Script(*Playing);
        if (Names.Num()) Playing->Clips.RemoveAll([&](const FClip& Clip){ return !Names.Contains(Clip.Name); });
        Playing->Start();
    }));
}
#endif
