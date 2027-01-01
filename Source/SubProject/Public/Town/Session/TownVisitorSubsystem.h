#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "TownVisitorSubsystem.generated.h"

class ATownCharacterBase;

// One guest on the host's list.
struct FTownVisitor
{
    // Stays the same as long as they are here.
    int32 Id = 0;
    FString Name;
    bool bMayEdit = false;
    // On their way home.
    bool bLeaving = false;
};

// Who is visiting, and what the host lets each of them do. Only the host's computer has anybody on the list.
UCLASS()
class SUBPROJECT_API UTownVisitorSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    TArray<FTownVisitor> List() const;
    bool AllowEditing(int32 Id,bool bNow) const;
    // They keep what they have, and cannot come back until this game has been started again.
    bool SendHome(int32 Id) const;

private:
    ATownCharacterBase* Find(int32 Id) const;
};
