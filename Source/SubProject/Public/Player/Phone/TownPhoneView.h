#pragma once

#include "Subsystems/LocalPlayerSubsystem.h"
#include "TownPhoneView.generated.h"

class ATownCharacterBase;
class ATownController;

enum class ETownPhonePage : uint8 { Closed, Home, Storage, Visitors };
enum class ETownPhoneApp : uint8 { Book, Bag, Storage, Decorate, Gifts, Visitors, Invite, Style, Wardrobe, Count };
enum class ETownShelfFilter : uint8 { All, Furniture, Finds, Count };

// The phone: one place that opens every tool for looking after belongings. It owns no belongings itself.
UCLASS()
class SUBPROJECT_API UTownPhoneView : public ULocalPlayerSubsystem
{
    GENERATED_BODY()
public:
    static constexpr int32 PerPage=24;
    virtual void Deinitialize() override;
    bool IsOpen() const { return Holder.IsValid(); }
    ETownPhonePage Page() const { return IsOpen() ? Current : ETownPhonePage::Closed; }
    bool Open(ATownController* PC);
    void Close();
    // One step back: from an app to the home screen, from there to the village.
    void Back();
    void Next(int32 Direction);
    void Click(FName Button);

    TArray<ETownPhoneApp> Apps() const;
    bool CanLaunch(ETownPhoneApp App) const;
    FString AppName(ETownPhoneApp App) const;
    static FName AppArt(ETownPhoneApp App);

    // The storage app. Either a bag slot or a kind on the shelf is chosen, never both.
    ETownShelfFilter Filter() const { return Shelf; }
    TArray<FName> Kinds() const;
    int32 ShelfPage() const { return FMath::Min(Sheet,ShelfPages()-1); }
    int32 ShelfPages() const;
    int32 BagSlot() const { return Slot; }
    FName Kept() const { return Kind; }
    FString Notice() const;
    // The visitors app: the one who would be sent home, until the host has confirmed it.
    int32 Doubt() const { return Asked; }

private:
    TWeakObjectPtr<ATownController> Holder;
    ETownPhonePage Current=ETownPhonePage::Home;
    ETownShelfFilter Shelf=ETownShelfFilter::All;
    int32 Sheet=0;
    int32 Slot=INDEX_NONE;
    FName Kind;
    int32 Asked=INDEX_NONE;
    FString Message;
    double Until=0;

    ATownCharacterBase* User() const;
    void Launch(ETownPhoneApp App);
    void Move(bool bAll);
    void Manage(FName Button);
    void Say(const FString& Text);
};