#pragma once

#include "CoreMinimal.h"

class ATownCharacterBase;

namespace TownField
{
    int32 Date(FDateTime Calendar);
    int32 Today(UWorld* World);
    AActor* Show(UWorld* World,FVector At,const FString& Model);
    void Change(AActor* Visual,const FString& Model);
    // Out on the lawn. The room on screen is the host's own, so it says nothing about a guest.
    bool IsOutside(const ATownCharacterBase& User);
    void Hide(TWeakObjectPtr<AActor> Visual);
}
