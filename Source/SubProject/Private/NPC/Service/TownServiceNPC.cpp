#include "NPC/Service/TownServiceNPC.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "NPC/Dialogue/TownDialogue.h"
#include "NPC/Service/TownServiceManager.h"

ATownServiceNPC::ATownServiceNPC()
{
    Manager=CreateDefaultSubobject<UTownServiceManager>(TEXT("Manager"));
    // Founding, paying back and giving away change the host's island.
    TalkPoint->bHostOnly=true;
    TalkPoint->HostOnlyReason=NSLOCTEXT("TownService","HostOnly","마을 일은 섬 주인하고만 이야기해요.");
}

void ATownServiceNPC::BeginPlay()
{
    if (Profile)
    {
        TalkPoint->DisplayName=Profile->DisplayName;
        if (!Profile->Look.IsNull()) Look=Profile->Look;
    }
    if (Services.Contains(ETownService::Museum))
        TalkPoint->HostOnlyReason=NSLOCTEXT("TownService","HostGives","기증은 섬 주인만 할 수 있어요. 전시는 마음껏 구경하세요!");
    if (Services.Contains(ETownService::BuyClothes))
    {
        // Everybody has a purse and a wardrobe of their own, and there is one of each piece for everybody.
        TalkPoint->bHostOnly=false;
        TalkPoint->bForEverybody=true;
    }
    TalkPoint->OnStarted.AddUniqueDynamic(this,&ThisClass::Greet);
    Super::BeginPlay();
}

void ATownServiceNPC::Greet(AActor* User,UTownInteractionPoint* Point,FGuid Id)
{
    if (const FText Words=Manager->Say(User,TownTopics::Daily); !Words.IsEmpty()) Point->Dialogue=Words;
}
