#include "Town/Decoration/TownDecorationTypes.h"
#include "Core/Inventory/TownItems.h"

#define LOCTEXT_NAMESPACE "TownDecoration"

FIntPoint FTownFurnishing::Size() const
{
    const auto* Spec=TownItems::Find(Item);
    if (!Spec || !Spec->IsFurniture() || Turns>3) return FIntPoint::ZeroValue;
    const auto D=Spec->Footprint;
    return Turns%2 ? FIntPoint(D.Y,D.X) : D;
}

FName TownDecoration::PathArt(ETownPath Type)
{
    switch (Type)
    {
    case ETownPath::Earth: return TEXT("PathEarth");
    case ETownPath::Stone: return TEXT("PathStone");
    case ETownPath::Deck: return TEXT("PathDeck");
    default: return NAME_None;
    }
}

FText TownDecoration::PathName(ETownPath Type)
{
    switch (Type)
    {
    case ETownPath::Earth: return LOCTEXT("Earth","흙길");
    case ETownPath::Stone: return LOCTEXT("Stone","돌길");
    case ETownPath::Deck: return LOCTEXT("Deck","나무 데크");
    default: return LOCTEXT("Grass","길 지우기");
    }
}

FText TownDecoration::Explain(ETownEditResult Result)
{
    using E=ETownEditResult;
    switch (Result)
    {
    case E::Ok: return FText::GetEmpty();
    case E::Outside: return LOCTEXT("Outside","모든 칸이 꾸미기 영역 안에 들어와야 해요.");
    case E::Terrain: return LOCTEXT("Terrain","다른 물체나 지형이 있는 칸이에요.");
    case E::Reserved: return LOCTEXT("Reserved","출입구와 시작 지점은 비워 주세요.");
    case E::Planted: return LOCTEXT("Planted","심어 둔 식물이 있어요. 삽으로 먼저 뽑아 주세요.");
    case E::Occupied: return LOCTEXT("Occupied","다른 가구와 겹쳐요.");
    case E::Character: return LOCTEXT("Character","누군가 서 있는 자리예요.");
    case E::Pickup: return LOCTEXT("Pickup","바닥의 물건을 먼저 주워 주세요.");
    case E::Missing: return LOCTEXT("Missing","가방에 남은 수량이 없어요.");
    case E::NoSpace: return LOCTEXT("NoSpace","가방에 빈자리가 필요해요.");
    case E::Empty: return LOCTEXT("Empty","가구가 있는 칸을 골라 주세요.");
    case E::ResidentOwned: return LOCTEXT("ResidentOwned","집주인의 가구는 돌리거나 가져갈 수 없어요.");
    case E::HostFull: return LOCTEXT("HostFull","친구의 창고가 꽉 차서 거둘 수 없어요.");
    case E::NotAllowed: return LOCTEXT("NotAllowed","섬 주인이 편집 권한을 주면 꾸밀 수 있어요.");
    default: return LOCTEXT("Unavailable","지금은 꾸밀 수 없어요.");
    }
}
#undef LOCTEXT_NAMESPACE
