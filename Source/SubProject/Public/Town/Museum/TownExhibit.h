#pragma once

#include "GameFramework/Actor.h"
#include "TownExhibit.generated.h"

// The place on a museum stand for one kind of find. Move it freely in L_Museum.
UCLASS()
class SUBPROJECT_API ATownExhibit : public AActor
{
    GENERATED_BODY()
public:
    ATownExhibit();

    // An ID from the item catalog.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Exhibit")
    FName Item;

    // The largest half extent of the find on display.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Exhibit", meta=(ClampMin="1",Units="cm"))
    float HalfSize = 22.f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Exhibit")
    TObjectPtr<class UStaticMeshComponent> Model;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Exhibit")
    TObjectPtr<class UTownInteractionPoint> Point;

    void Show(bool bDonated);

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
};
