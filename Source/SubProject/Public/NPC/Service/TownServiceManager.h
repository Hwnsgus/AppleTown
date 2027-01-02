#pragma once

#include "UObject/Object.h"
#include "NPC/Service/TownServiceNPC.h"
#include "TownServiceManager.generated.h"

class ATownCharacterBase;
enum class ETownBusinessResult : uint8;
enum class ETownDonation : uint8;
enum class ETownRepayResult : uint8;
enum class ETownClothResult : uint8;
struct FTownCloth;

// The desk of one service NPC. Every request needs a talk with that NPC in progress and a job on their list,
// and is then handed to the subsystem that owns it.
UCLASS(Within=TownServiceNPC)
class SUBPROJECT_API UTownServiceManager : public UObject
{
    GENERATED_BODY()
public:
    bool IsServing(ATownCharacterBase* User) const;
    bool Offers(ETownService Service) const;
    // In a talk with this NPC, and it is their job.
    bool Serves(ATownCharacterBase* User,ETownService Service) const { return Offers(Service) && IsServing(User); }

    FText Say(const AActor* User,FName Topic) const;
    ETownBusinessResult Found(ATownCharacterBase* User,FName Trade,const FString& Name) const;
    ETownRepayResult Repay(ATownCharacterBase* User,int32 Amount) const;
    ETownDonation Donate(ATownCharacterBase* User,FName Item) const;
    ETownClothResult BuyCloth(ATownCharacterBase* User,const FTownCloth& Cloth) const;
    ETownClothResult SellCloth(ATownCharacterBase* User,const FTownCloth& Cloth) const;
    // Says goodbye and leaves the player free to build.
    bool Decorate(ATownCharacterBase* User) const;
};
