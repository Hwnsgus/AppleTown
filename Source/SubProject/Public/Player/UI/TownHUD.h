#pragma once

#include "GameFramework/HUD.h"
#include "TownHUD.generated.h"

UCLASS()
class SUBPROJECT_API ATownHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void DrawHUD() override;
    virtual void NotifyHitBoxClick(FName BoxName) override;
    bool IsLoadingVillage() const { return bLoading; }
private:
    bool bLoading = false;
    double ReadySince = -1;
    void DrawArrival(class ATownController* PC, bool bWaiting=false);
    UPROPERTY()
    TMap<FName,TObjectPtr<class UTexture2D>> Icons;
    void DrawBag(ATownController* PC, class UTownInventoryComponent* Bag);
    void DrawCatalog(ATownController* PC, class ATownCharacterBase* User);
    // What a carried item looks like. Fossils share one picture; the book and the museum tell them apart.
    class UTexture2D* BagIcon(FName Item) const;
    // Fruit, fish, fossils and materials share the book's frame with the furniture.
    void DrawFinds(ATownController* PC, ATownCharacterBase* User, float X, float Y);
    void DrawPhone(ATownController* PC, ATownCharacterBase* User);
    void DrawStorage(ATownController* PC, ATownCharacterBase* User);
    void DrawVisitors(ATownController* PC);
    void DrawPhoneKey(ATownController* PC, float X, float Y);
    void DrawSleep(ATownController* PC, class ATownCharacterBase* User);
    void DrawWaiting(ATownController* PC, float PromptY);
    // Over the heads of players, as long as there is more than one. Returns the room the names take up.
    TArray<FBox2D> DrawNames(ATownController* PC, ATownCharacterBase* User);
    void DrawNaming(ATownController* PC);
    // The three pages with a model beside the panel.
    void DrawStyling(ATownController* PC);
    void DrawWardrobe(ATownController* PC);
    void DrawBoutique(ATownController* PC);
    void DrawBubbles(ATownController* PC, ATownCharacterBase* User);
    void DrawSpeech(ATownController* PC, ATownCharacterBase* User, const class UTownInteractionPoint& Point, float PromptY);
    void DrawCafe(ATownController* PC, ATownCharacterBase* User);
    // Reading the notice at the cafe, before the shift has started.
    void DrawCafeNotice(ATownController* PC, ATownCharacterBase* User);
    // Ordering a drink from the resident at work.
    void DrawCafeOrder(ATownController* PC, ATownCharacterBase* User);
    // Buttons and orders in the player's shop, drawn over the room.
    void DrawOwner(ATownController* PC, ATownCharacterBase* User);
    // The shop's papers. Returns false while none are open.
    bool DrawDesk(ATownController* PC, ATownCharacterBase* User);
    // Talking to somebody with a job: the village manager or the museum's keeper.
    void DrawService(ATownController* PC, ATownCharacterBase* User);
    void DrawContract(ATownController* PC, ATownCharacterBase* User);
    // Returns true while the stall, the workbench, the cafe or the player's shop has the screen.
    bool DrawVisit(ATownController* PC, ATownCharacterBase* User);
    void DrawShop(ATownController* PC, ATownCharacterBase* User);
    // A guest at the counter of the host's own shop.
    void DrawStore(ATownController* PC, ATownCharacterBase* User);
    void DrawCraft(ATownController* PC, ATownCharacterBase* User);
    void DrawMessage(ATownController* PC);
    void DrawDecoration(ATownController* PC, UTownInventoryComponent* Bag);
};
