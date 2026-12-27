#include "Core/Inventory/TownInventoryComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownBagTest, "SubProject.Inventory.Storage",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownBagTest::RunTest(const FString& Parameters)
{
    auto* Bag = NewObject<UTownInventoryComponent>();
    TestFalse(TEXT("Unregistered ID"), Bag->TryAdd(TEXT("Unknown")));
    TestFalse(TEXT("Negative quantity"), Bag->TryAdd(TownItems::Apple, -1));
    TestFalse(TEXT("No overflow"), Bag->TryAdd(TownItems::Apple, MAX_int32));
    TestTrue(TEXT("Fill two slots"), Bag->TryAdd(TownItems::Apple, 13));
    TestEqual(TEXT("Limit"), Bag->GetSlot(0).Quantity, 10);
    TestEqual(TEXT("Overflow slot"), Bag->GetSlot(1).Quantity, 3);
    TestTrue(TEXT("Make gap"), Bag->RemoveAt(0, 4));
    TestFalse(TEXT("Reject overdraw"), Bag->RemoveAt(1, 4));
    TestTrue(TEXT("Merge two slots"), Bag->MoveStack(1, 0));
    TestTrue(TEXT("Move to end"), Bag->MoveStack(0, 19));
    TestTrue(TEXT("Fill existing stack before empty slot"), Bag->TryAdd(TownItems::Apple));
    TestEqual(TEXT("Conserved"), Bag->GetSlot(19).Quantity, 10);
    TestTrue(TEXT("Rod"), Bag->TryAdd(TownItems::Rod));
    TestTrue(TEXT("Swap"), Bag->MoveStack(0, 19));
    TestTrue(TEXT("Full bag"), Bag->TryAdd(TownItems::Carp, 89));
    TestEqual(TEXT("20 slots"), Bag->OccupiedSlots(), 20);
    const TArray<FTownStack> Before = Bag->Snapshot();
    TestFalse(TEXT("No partial transfer"), Bag->TryAdd(TownItems::Carp, 2));
    TestTrue(TEXT("No state mutation"), Bag->Snapshot() == Before);
    TestTrue(TEXT("Full bag still allows stacking"), Bag->TryAdd(TownItems::Carp));
    Bag->Organize();
    TestEqual(TEXT("Sort puts tools first"), Bag->GetSlot(0).Item, TownItems::Rod);
    TestEqual(TEXT("No loss"), Bag->Count(TownItems::Carp), 90);
    TArray<FTownStack> Invalid = Before;
    Invalid[0].Quantity = MAX_int32;
    TestFalse(TEXT("Corrupt snapshot"), Bag->Restore(Invalid));
    TestTrue(TEXT("Restore"), Bag->Restore(Before));
    TestTrue(TEXT("Same IDs and slot positions"), Bag->Snapshot() == Before);
    auto* SharedBag=NewObject<UTownInventoryComponent>();
    int32 Checked=0;
    for (const auto& Item : TownItems::Catalog())
    {
        if (!Item.IsFurniture()) continue;
        ++Checked;
        TestTrue(TEXT("Furniture stays in the common item catalog"),!TownItems::IsPickup(Item.Id) &&
            SharedBag->TryAdd(Item.Id,Item.StackLimit));
        if (Item.Id!=TownItems::Bed && Item.Id!=TownItems::Desk && Item.Id!=TownItems::Sofa)
            TestTrue(TEXT("Other stacks can be removed"),SharedBag->RemoveAt(SharedBag->FindSlot(Item.Id),Item.StackLimit));
    }
    TestEqual(TEXT("All furnishing types"),Checked,TownItems::Furniture().Num());
    TestEqual(TEXT("Three stacks kept"),SharedBag->OccupiedSlots(),3);
    const auto Furniture=SharedBag->Snapshot();
    SharedBag->Organize();
    TestTrue(TEXT("Furniture slots survive sorting and restore"),SharedBag->Restore(Furniture) &&
        SharedBag->Count(TownItems::Bed)==10 && SharedBag->Count(TownItems::Desk)==10 &&
        SharedBag->Count(TownItems::Sofa)==10);
    return true;
}
#endif
