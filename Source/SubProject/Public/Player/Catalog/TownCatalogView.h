#pragma once

#include "Core/Inventory/TownItems.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "TownCatalogView.generated.h"

class ATownController;

// Local navigation only. The book owns discoveries, the bag owns quantities, the shop owns purchases.
UCLASS()
class SUBPROJECT_API UTownCatalogView : public ULocalPlayerSubsystem
{
    GENERATED_BODY()
public:
    static constexpr int32 PerPage=12;
    static constexpr int32 FindsPerPage=20;
    bool IsOpen() const { return Reader.IsValid(); }
    bool Open(ATownController* PC);
    void Close();
    virtual void Deinitialize() override;
    void Click(FName Button);
    void Next(int32 Direction);
    void Claim(ATownController* PC);
    bool CanClaim(const ATownController* PC) const;

    // Furniture first, then every section of finds.
    static TConstArrayView<FName> Chapters();
    static FString ChapterName(FName Id);
    FName Chapter() const { return Chapters()[Leaf]; }
    bool ShowsFurniture() const { return Leaf==0; }
    TArray<FName> List() const;
    int32 PageSize() const { return ShowsFurniture() ? PerPage : FindsPerPage; }

    ETownFurnitureGroup Group() const { return Section; }
    int32 Page() const { return Current; }
    int32 Pages() const;
    int32 Selection() const { return Picked; }
    FName Selected() const;
    bool Confirming() const { return bConfirm; }
    FString Notice() const;
private:
    TWeakObjectPtr<ATownController> Reader;
    ETownFurnitureGroup Section=ETownFurnitureGroup::All;
    int32 Leaf=0;
    int32 Current=0;
    int32 Picked=0;
    bool bConfirm=false;
    double Until=0;
    FString Message;

    void Pick(int32 Index);
    void Say(const FString& Text);
};
