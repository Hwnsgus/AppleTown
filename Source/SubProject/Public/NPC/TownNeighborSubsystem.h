#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "TownNeighborSubsystem.generated.h"

class ATownCharacterBase;
class ATownNPCCharacter;
class UDataTable;
class UTownInteractionPoint;
class UTownResidentData;

// Roster of residents, and the flow of one conversation: context, line, friendship, invitation.
UCLASS()
class SUBPROJECT_API UTownNeighborSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    void Join(ATownNPCCharacter* Resident);
    void Leave(ATownNPCCharacter* Resident);
    TArray<ATownNPCCharacter*> Residents() const;
    ATownNPCCharacter* ResidentAt(FName Address) const;

    // One line about a topic, chosen by personality, time and friendship. Falls back to small talk.
    FText Line(const ATownNPCCharacter& Resident,const AActor* Listener,FName Topic);
    // The same for somebody with a job in the village instead of a home.
    FText Line(const UTownResidentData& Speaker,const AActor* Listener,FName Topic);

    // Awake, outside and not in a conversation, so somebody may invite them over.
    bool IsFree(const ATownNPCCharacter& Resident) const;

    // Homes furnished before invitations existed stay open to their decorator.
    void OpenHome(ATownCharacterBase* Player,FName Address) const;

    // Two free residents fall into a short back-and-forth. Either one's F catches it from the current line.
    void StartConversation(ATownNPCCharacter& Speaker,ATownNPCCharacter& Listener);
    bool IsConversing(const ATownNPCCharacter& Resident) const { return ConversationOf(Resident)!=nullptr; }
    // Advances every exchange in progress and ends whichever one no longer has both sides free to talk.
    void TickConversations(double Now);

private:
    struct FTownConversation
    {
        TWeakObjectPtr<ATownNPCCharacter> A;
        TWeakObjectPtr<ATownNPCCharacter> B;
        TArray<FText> Script;
        int32 Step=0;
        double NextAt=0;
    };

    TArray<TWeakObjectPtr<ATownNPCCharacter>> Roster;
    TMap<FName,FName> LastLine;
    TArray<FTownConversation> Conversations;
    FRandomStream Random;

    UPROPERTY()
    TObjectPtr<UDataTable> Lines;

    UFUNCTION()
    void Speak(AActor* User,UTownInteractionPoint* Point,FGuid Id);
    bool Admit(ATownCharacterBase* User,FName Address,FText& Refusal) const;
    // Friendships stay on the guest's own computer. It tells the host about an invitation when the guest stands at the door.
    bool IsWelcome(const ATownCharacterBase* User,const UTownInteractionPoint* Point) const;
    void Vouch(ATownCharacterBase* User,const UTownInteractionPoint* Point);
    FName TopicFor(const ATownNPCCharacter& Resident) const;
    FTownConversation* ConversationOf(const ATownNPCCharacter& Resident);
    const FTownConversation* ConversationOf(const ATownNPCCharacter& Resident) const;
    void EndConversation(int32 Index);
};
