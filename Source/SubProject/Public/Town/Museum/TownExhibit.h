#pragma once

#include "GameFramework/Actor.h"
#include "TownExhibit.generated.h"

// The place on a museum stand for one kind of find. Move it freely in the museum levels.
UCLASS()
class SUBPROJECT_API ATownExhibit : public AActor
{
    GENERATED_BODY()
public:
    ATownExhibit();

    // An ID from the item catalog. Leave it empty to keep the stand for a later find.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Exhibit")
    FName Item;

    // For a centerpiece instead of an item: appears once this whole section, such as Fossil, was donated.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Exhibit")
    FName Section;

    // Shown at its own size instead of the item's model.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Exhibit")
    TObjectPtr<class UStaticMesh> Display;

    // What a centerpiece is called and tells about itself.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Exhibit")
    FText Title;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Exhibit")
    FText Story;

    // The largest half extent of the find on display.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Exhibit", meta=(ClampMin="1",Units="cm"))
    float HalfSize = 22.f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Exhibit")
    TObjectPtr<class UStaticMeshComponent> Model;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Exhibit")
    TObjectPtr<class UTownInteractionPoint> Point;

    void Show(bool bOpen);

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
};
