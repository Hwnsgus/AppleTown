#include "Object/Collectible/TownCoast.h"
#include "Core/Interaction/TownInteractionPoint.h"

namespace TownCoast
{
// Each spot lies out at sea and its reach just crosses the island's border, where the sight check ends.
constexpr double Out=300, Reach=345, Step=340;
}

ATownCoast::ATownCoast()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Sea")));
}

void ATownCoast::Surround(const FVector2D& Land)
{
    const auto Add=[this](double X,double Y)
    {
        auto* Spot=NewObject<UTownInteractionPoint>(this);
        Spot->Action=ETownAction::Fish;
        Spot->Radius=TownCoast::Reach;
        Spot->DisplayName=NSLOCTEXT("Town","Sea","바다");
        Spot->Prompt=NSLOCTEXT("Town","PrepareSea","바다낚시 준비");
        Spot->SetupAttachment(GetRootComponent());
        Spot->SetRelativeLocation(FVector(X,Y,60));
        Spot->RegisterComponent();
        Spots.Add(Spot);
    };
    const auto Line=[&](double Half,TFunctionRef<void(double)> Each)
    {
        const int32 Count=FMath::CeilToInt(2*Half/TownCoast::Step);
        for (int32 I=0;I<Count;++I) Each(-Half+(I+.5)*2*Half/Count);
    };
    for (const double Side : {-1.,1.})
    {
        Line(Land.Y,[&](double Y){ Add(Side*(Land.X+TownCoast::Out),Y); });
        Line(Land.X,[&](double X){ Add(X,Side*(Land.Y+TownCoast::Out)); });
    }
}
