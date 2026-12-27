#pragma once

#include "Components/ActorComponent.h"
#include "TownBusinessComponent.generated.h"

USTRUCT()
struct SUBPROJECT_API FTownBusinessPlan
{
    GENERATED_BODY()

    // Unset until the player starts a business.
    UPROPERTY(SaveGame)
    FName Trade;

    UPROPERTY(SaveGame)
    FString Name;

    // Goods on sale today, by ID.
    UPROPERTY(SaveGame)
    TArray<FName> Menu;
};

// What one owner's shop is: its kind, its name and its menu. It never opens, sells or pays.
UCLASS(ClassGroup=(Town), meta=(BlueprintSpawnableComponent))
class SUBPROJECT_API UTownBusinessComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    static constexpr int32 NameLimit = 12;

    bool IsFounded() const { return !Plan.Trade.IsNone(); }
    const FTownBusinessPlan& Get() const { return Plan; }
    bool Sells(FName Good) const { return Plan.Menu.Contains(Good); }

    // Also changes an existing shop. A new kind starts with its whole menu.
    bool Found(FName Trade,const FString& Name);
    // The last item stays on the menu.
    bool Toggle(FName Good);

    // Trimmed to one short line. Empty when nothing readable is left.
    static FString CleanName(const FString& Name);
    static bool IsValidSnapshot(const FTownBusinessPlan& Saved);
    bool Restore(const FTownBusinessPlan& Saved);

    FSimpleMulticastDelegate OnChanged;

private:
    UPROPERTY()
    FTownBusinessPlan Plan;
};
