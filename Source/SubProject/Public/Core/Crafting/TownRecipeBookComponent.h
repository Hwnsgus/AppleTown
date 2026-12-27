#pragma once

#include "Components/ActorComponent.h"
#include "TownRecipeBookComponent.generated.h"

// Remembers which recipes one character has discovered. Any correct shape works even before it is known.
UCLASS(ClassGroup=(Town), meta=(BlueprintSpawnableComponent))
class SUBPROJECT_API UTownRecipeBookComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    FSimpleMulticastDelegate OnChanged;

    UFUNCTION(BlueprintPure, Category="Crafting")
    bool Knows(FName Result) const;
    // Returns true only for something new.
    UFUNCTION(BlueprintCallable, Category="Crafting")
    bool Learn(FName Result);
    int32 KnownCount() const;

    const TArray<FName>& Snapshot() const { return Found; }
    static bool IsValidSnapshot(const TArray<FName>& Saved);
    bool Restore(const TArray<FName>& Saved);

private:
    UPROPERTY()
    TArray<FName> Found;
};
