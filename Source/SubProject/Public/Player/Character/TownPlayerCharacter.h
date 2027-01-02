#pragma once

#include "Core/Character/TownCharacterBase.h"
#include "TownPlayerCharacter.generated.h"

UCLASS(Blueprintable)
class SUBPROJECT_API ATownPlayerCharacter : public ATownCharacterBase
{
    GENERATED_BODY()
public:
    ATownPlayerCharacter(const FObjectInitializer& Initializer=FObjectInitializer::Get());
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Catalog")
    TObjectPtr<class UTownFurnitureBookComponent> FurnitureBook;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Friendship")
    TObjectPtr<class UTownFriendshipComponent> Friendship;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Wallet")
    TObjectPtr<class UTownWalletComponent> Wallet;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Crafting")
    TObjectPtr<class UTownRecipeBookComponent> Recipes;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Work")
    TObjectPtr<class UTownWorkRecordComponent> Work;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Business")
    TObjectPtr<class UTownBusinessComponent> Business;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Business")
    TObjectPtr<class UTownStaffComponent> Staff;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Business")
    TObjectPtr<class UTownLedgerComponent> Ledger;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Housing")
    TObjectPtr<class UTownLoanComponent> Loan;

    // Kept at home, and shared with the bag while furnishing a room.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Housing")
    TObjectPtr<class UTownStorageComponent> Storage;

    // What the shop has ready to sell. The same kind of shelf as the cafe's.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Business")
    TObjectPtr<class UTownCafeStockComponent> Shelf;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Housing")
    TObjectPtr<class UTownPassComponent> Pass;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Decoration")
    TObjectPtr<class UTownEditPassComponent> EditPass;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Visit")
    TObjectPtr<class UTownCardComponent> Card;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Appearance")
    TObjectPtr<class UTownStyleComponent> Style;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Appearance")
    TObjectPtr<class UTownWardrobeComponent> Wardrobe;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="View")
    TObjectPtr<class UCameraComponent> TownCamera;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="View")
    TObjectPtr<class USpringArmComponent> Boom;
};
