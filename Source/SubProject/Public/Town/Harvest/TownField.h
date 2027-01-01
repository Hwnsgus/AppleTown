#pragma once

#include "CoreMinimal.h"

namespace TownField
{
    int32 Date(FDateTime Calendar);
    int32 Today(UWorld* World);
    AActor* Show(UWorld* World,FVector At,const FString& Model);
    void Change(AActor* Visual,const FString& Model);
    void Hide(TWeakObjectPtr<AActor> Visual);
}
