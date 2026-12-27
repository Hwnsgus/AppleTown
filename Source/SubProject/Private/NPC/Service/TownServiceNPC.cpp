#include "NPC/Service/TownServiceNPC.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "NPC/Dialogue/TownDialogue.h"
#include "NPC/Service/TownServiceManager.h"

ATownServiceNPC::ATownServiceNPC()
{
    Manager=CreateDefaultSubobject<UTownServiceManager>(TEXT("Manager"));
}

void ATownServiceNPC::BeginPlay()
{
    if (Profile)
    {
        TalkPoint->DisplayName=Profile->DisplayName;
        if (!Profile->Look.IsNull()) Look=Profile->Look;
    }
    TalkPoint->OnStarted.AddUniqueDynamic(this,&ThisClass::Greet);
    Super::BeginPlay();
}

void ATownServiceNPC::Greet(AActor* User,UTownInteractionPoint* Point,FGuid Id)
{
    if (const FText Words=Manager->Say(User,TownTopics::Daily); !Words.IsEmpty()) Point->Dialogue=Words;
}
