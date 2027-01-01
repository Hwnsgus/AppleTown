#include "Core/Audio/TownFeedback.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

void UTownFeedback::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    if (!GetWorld()->IsGameWorld()) return;
    for (const TCHAR* Name : {TEXT("Bag"),TEXT("Bite"),TEXT("Cast"),TEXT("Catch"),TEXT("Chat"),
        TEXT("Equip"),TEXT("Full"),TEXT("Land"),TEXT("Leaves"),TEXT("Pickup"),TEXT("Sort"),TEXT("Splash"),TEXT("Step"),
        TEXT("Coin"),TEXT("Craft"),TEXT("Pour"),TEXT("Serve"),TEXT("Door")})
    {
        const FString Asset = FString::Printf(TEXT("/Game/SubProject/Core/Audio/S_%s.S_%s"),Name,Name);
        Sounds.Add(Name,LoadObject<USoundBase>(nullptr,*Asset));
    }
}

bool UTownFeedback::HasSound(FName Cue) const
{
    return Sounds.FindRef(Cue) != nullptr;
}

void UTownFeedback::Play(FName Cue, float Pitch, float Gain) const
{
    if (auto* Sound = Sounds.FindRef(Cue).Get())
        UGameplayStatics::PlaySound2D(GetWorld(), Sound, Gain, Pitch);
}

void UTownFeedback::Notify(const FText& Message, FName Cue, FName ItemId)
{
    LastMessage = Message;
    Until = GetWorld()->GetTimeSeconds() + 2.35;
    Item = ItemId;
    Play(Cue);
}

FText UTownFeedback::Message() const
{
    return Until > GetWorld()->GetTimeSeconds() ? LastMessage : FText::GetEmpty();
}
