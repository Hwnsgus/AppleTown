#pragma once

#include "Object/TownProp.h"
#include "TownPond.generated.h"

UCLASS()
class SUBPROJECT_API ATownPond : public ATownProp
{
    GENERATED_BODY()
public:
    ATownPond();

private:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<class UCapsuleComponent> Shore;
};
