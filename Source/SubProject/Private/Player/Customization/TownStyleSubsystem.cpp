#include "Player/Customization/TownStyleSubsystem.h"
#include "Core/Character/TownCharacterBase.h"
#include "Engine/World.h"
#include "Player/Customization/TownStyleCatalog.h"
#include "Player/Customization/TownStyleComponent.h"
#include "Town/Save/TownOrchardSave.h"
#include "Town/Session/TownCardComponent.h"
#include "Town/Session/TownNameSubsystem.h"

FTownStyle UTownStyleSubsystem::Chosen(const ATownCharacterBase* Player)
{
    const auto* Card=Player ? Player->FindComponentByClass<UTownCardComponent>() : nullptr;
    return Card ? Card->Get().Style : FTownStyle();
}

void UTownStyleSubsystem::Restore(ATownCharacterBase& Player,const FTownStyle& Saved) const
{
    auto* Card=Player.FindComponentByClass<UTownCardComponent>();
    auto* Body=Player.FindComponentByClass<UTownStyleComponent>();
    if (!Card || !Body) return;
    auto Next=Card->Get();
    Next.Style=TownStyles::Clean(Saved);
    Card->Write(Next);
    Body->Show(Next.Style);
}

void UTownStyleSubsystem::GiveFirstClothes(ATownCharacterBase& Player) const
{
    const auto Now=Chosen(&Player);
    for (int32 I=0;I<int32(ETownStyleKind::Count);++I)
        if (TownStyles::IsClothes(ETownStyleKind(I)) && !Now.At(ETownStyleKind(I)).IsNone()) return;
    FRandomStream Chance(int32(GetTypeHash(FGuid::NewGuid())));
    Restore(Player,TownStyles::FirstClothes(Now,Chance));
}

bool UTownStyleSubsystem::MayWear(const ATownCharacterBase&,const FTownStyleOption& Option) const
{
    // Nothing can be bought yet. The clothes shop adds its question about this player here.
    return Option.From==ETownStyleFrom::Start;
}

bool UTownStyleSubsystem::Choose(ATownCharacterBase& Player,const FTownStyle& Style) const
{
    if (!Player.IsLocallyControlled() || !Player.FindComponentByClass<UTownCardComponent>()) return false;
    for (int32 I=0;I<int32(ETownStyleKind::Count);++I)
    {
        const auto Kind=ETownStyleKind(I);
        if (Style.At(Kind).IsNone()) continue;
        const auto* Option=TownStyles::Find(Kind,Style.At(Kind));
        if (!Option || !MayWear(Player,*Option)) return false;
    }
    Restore(Player,Style);
    GetWorld()->GetSubsystem<UTownNameSubsystem>()->Introduce(Player);
    GetWorld()->GetSubsystem<UTownOrchardSaveSubsystem>()->Schedule();
    return true;
}

void UTownStyleSubsystem::Accept(ATownCharacterBase& User,const FTownStyle& Wish) const
{
    // Whether a guest owns a hat cannot be checked. Only their own save says so, and a changed game could say anything.
    // It changes nothing but the picture, so being in the list is enough.
    if (auto* Body=User.FindComponentByClass<UTownStyleComponent>()) Body->Show(TownStyles::Clean(Wish));
}
