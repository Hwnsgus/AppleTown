#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "TownCafeStaffSubsystem.generated.h"

class ATownCharacterBase;
class ATownNPCCharacter;

DECLARE_MULTICAST_DELEGATE(FTownCafeStaffChanged);

// One resident works the counter of the village cafe from noon to midnight: walks over, serves every order, goes home.
// What they take stays in a till of its own, apart from anything the player earns at the same counter.
UCLASS()
class SUBPROJECT_API UTownCafeStaffSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Deinitialize() override;

    // Called after the save is restored. Picks somebody the first time and keeps them from then on.
    void Start();
    void Stop();

    FName Employee() const { return EmployeeId; }
    int32 Till() const { return Coins; }
    bool IsOnShift() const { return bOnShift; }

    // The player takes the counter over. The employee comes back once it is free again.
    bool HandOver(ATownCharacterBase* User);

    static bool IsValidSnapshot(int32 SavedTill) { return SavedTill>=0; }
    // Somebody who no longer lives here only loses the job.
    bool Restore(FName Id,int32 SavedTill);

    FTownCafeStaffChanged OnChanged;

private:
    FName EmployeeId;
    int32 Coins=0;
    bool bOnShift=false;
    FTimerHandle Watch;

    ATownNPCCharacter* Find(FName Id) const;
    bool IsPlayerAtCounter() const;
    void Look();
    void GoToWork(ATownNPCCharacter& Resident);
    void Work(ATownNPCCharacter& Resident);
    void Receive(int32 Pay);
    void Finish();
};
