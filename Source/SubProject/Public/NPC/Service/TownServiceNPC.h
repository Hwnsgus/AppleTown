#pragma once

#include "NPC/Character/TownNPCCharacter.h"
#include "TownServiceNPC.generated.h"

// Something the player settles by talking to somebody. Add one to an NPC's list to give them that job.
UENUM(BlueprintType)
enum class ETownService : uint8
{
    Startup UMETA(DisplayName="창업"),
    Decorate UMETA(DisplayName="마을 꾸미기"),
    HomeLoan UMETA(DisplayName="집 대출금 갚기"),
    Museum UMETA(DisplayName="박물관 기증"),
    BuyClothes UMETA(DisplayName="옷 사기"),
    SellClothes UMETA(DisplayName="옷 팔기")
};

// Somebody with a job in the village instead of a home. The Blueprint chooses the face, the name and the jobs.
// The manager it owns carries the requests out, so nothing about shops, loans or exhibits lives in the character.
UCLASS(Blueprintable)
class SUBPROJECT_API ATownServiceNPC : public ATownNPCCharacter
{
    GENERATED_BODY()
public:
    ATownServiceNPC();

    // Name, look and the lines in Data/NPC/Dialogue.csv. Kept apart from Resident, which would add them to the neighbours.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Service")
    TObjectPtr<UTownResidentData> Profile;

    // Shown as buttons in this order. Without any, talking is just a chat.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Service")
    TArray<ETownService> Services;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Service")
    TObjectPtr<class UTownServiceManager> Manager;

protected:
    virtual void BeginPlay() override;

private:
    UFUNCTION()
    void Greet(AActor* User,UTownInteractionPoint* Point,FGuid Id);
};
