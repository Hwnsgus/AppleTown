#include "Player/Customization/TownStyleStage.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Town/Environment/TownDaylightSubsystem.h"
#include "Town/Housing/TownRoomCamera.h"

namespace
{
// Above every roof, but near enough that a host keeps sending the village to a guest who is changing.
constexpr double StageHeight=2500.;
constexpr float StageLens=40.f;
constexpr float StageTilt=4.f;
// The model looks at the camera, which looks the same way as the one in the village.
constexpr double StageFront=180.;
const FVector SitterSpot(-1500,0,0);
}

ATownMannequin::ATownMannequin()
{
    bReplicates=false;
    bAlwaysRelevant=false;
    StartupAbilities.Reset();
    SetActorEnableCollision(false);
    AutoPossessAI=EAutoPossessAI::Disabled;
    GetCharacterMovement()->DefaultLandMovementMode=MOVE_None;
    GetCharacterMovement()->GravityScale=0;
    GetCharacterMovement()->PrimaryComponentTick.bStartWithTickEnabled=false;
}

ATownStyleStage::ATownStyleStage()
{
    PrimaryActorTick.bCanEverTick=false;
    bReplicates=false;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Floor"));
    Sky=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Sky"));
    Sky->SetupAttachment(RootComponent);
    Sky->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Sky->SetCastShadow(false);
    Lens=CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("Lens"));
    Lens->SetupAttachment(RootComponent);
    Lens->bCaptureEveryFrame=false;
    Lens->bCaptureOnMovement=false;
    Lens->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
    Lens->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
    Lens->FOVAngle=24.f;
}

ATownStyleStage* ATownStyleStage::Build(const ATownCharacterBase& Player)
{
    auto* World=Player.GetWorld();
    FActorSpawnParameters Params;
    Params.ObjectFlags|=RF_Transient;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    const FVector Place=Player.GetActorLocation()+FVector(0,0,StageHeight);
    auto* Stage=World->SpawnActor<ATownStyleStage>(Place,FRotator::ZeroRotator,Params);
    if (!Stage) return nullptr;
    // The painted sky of the island, smaller. Its clouds are level with the shoulders.
    Stage->Sky->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/SubProject/Town/Orchard/Scenery/SM_IslandSky.SM_IslandSky")));
    Stage->Sky->SetRelativeLocationAndRotation(FVector(0,0,0),FRotator::ZeroRotator);
    Stage->Sky->SetRelativeScale3D(FVector(.25));
    const auto Stand=[&](const FVector& Spot)
    {
        auto* Figure=World->SpawnActorDeferred<ATownMannequin>(ATownMannequin::StaticClass(),FTransform(FRotator(0,StageFront,0),Place+Spot),
            Stage,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if (!Figure) return Figure;
        Figure->Look=Player.Look;
        Figure->FinishSpawning(FTransform(FRotator(0,StageFront,0),Place+Spot));
        return Figure;
    };
    Stage->Model=Stand(FVector::ZeroVector);
    Stage->Sitter=Stand(SitterSpot);
    Stage->View=World->SpawnActor<ATownRoomCamera>(Place,FRotator::ZeroRotator,Params);
    if (!Stage->Model || !Stage->Sitter || !Stage->View)
    {
        Stage->Destroy();
        return nullptr;
    }
    auto* Eye=Stage->View->GetCameraComponent();
    Eye->bConstrainAspectRatio=false;
    Eye->SetFieldOfView(StageLens);
    // Nobody blinks in a picture.
    Stage->Sitter->SetActorTickEnabled(false);
    Stage->Lens->ShowOnlyActors={Stage->Sitter.Get(),Stage};
    // Colors are chosen by daylight, also in the evening and indoors.
    if (auto* Light=World->GetSubsystem<UTownDaylightSubsystem>()) Light->HoldNoon(true);
    return Stage;
}

void ATownStyleStage::EndPlay(const EEndPlayReason::Type Reason)
{
    if (auto* Light=GetWorld()->GetSubsystem<UTownDaylightSubsystem>()) Light->HoldNoon(false);
    for (AActor* Each : TArray<AActor*>{Model,Sitter,View}) if (IsValid(Each)) Each->Destroy();
    Super::EndPlay(Reason);
}

void ATownStyleStage::Frame(float Near,float Side,float Aspect,float Turn,float Seconds,bool bAtOnce)
{
    Close=bAtOnce ? Near : FMath::FInterpTo(Close,Near,Seconds,7.f);
    Model->SetActorRotation(FRotator(0,StageFront+Turn,0));
    const double Away=FMath::Lerp(660.,385.,Close),Height=FMath::Lerp(-8.,27.,Close);
    // The lens keeps its height on a wide window and its width on a narrow one.
    const double Half=FMath::Tan(FMath::DegreesToRadians(StageLens*.5))*FMath::Max(1.,Aspect/(16./9.));
    const FRotator Angle(-StageTilt,0,0);
    View->SetActorLocationAndRotation(GetActorLocation()+FVector(0,-Side*Half*Away,Height)-Angle.Vector()*Away,Angle);
}

void ATownStyleStage::Photograph(const FTownDress& Dress,bool bFace,UTextureRenderTarget2D* Picture)
{
    Sitter->Wear(Dress);
    const FRotator Angle(-StageTilt,0,0);
    Lens->SetRelativeLocationAndRotation(SitterSpot+FVector(0,0,bFace ? 42 : 0)-Angle.Vector()*(bFace ? 420. : 690.),Angle);
    Lens->TextureTarget=Picture;
    Lens->CaptureScene();
}
