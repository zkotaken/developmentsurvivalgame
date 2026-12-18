// Copyright V Game Development.

#include "InventoryComponent.h"

int32 UInventoryComponent::AddItem(FName ItemId, int32 Count)
{
	if (ItemId.IsNone() || Count <= 0)
	{
		return FMath::Max(Count, 0);
	}

	int32 Remaining = Count;
	for (FItemStack& Stack : Stacks)
	{
		if (Stack.ItemId == ItemId && Stack.Count < MaxStackSize)
		{
			const int32 Added = FMath::Min(Remaining, MaxStackSize - Stack.Count);
			Stack.Count += Added;
			Remaining -= Added;
			if (Remaining == 0)
			{
				break;
			}
		}
	}
	while (Remaining > 0 && Stacks.Num() < MaxSlots)
	{
		const int32 Added = FMath::Min(Remaining, MaxStackSize);
		Stacks.Add({ ItemId, Added });
		Remaining -= Added;
	}

	if (Remaining != Count)
	{
		OnInventoryChanged.Broadcast();
	}
	return Remaining;
}

void UInventoryComponent::SetStacks(const TArray<FItemStack>& NewStacks)
{
	Stacks.Reset();
	for (const FItemStack& Stack : NewStacks)
	{
		AddItem(Stack.ItemId, Stack.Count);
	}
	OnInventoryChanged.Broadcast();
}

bool UInventoryComponent::RemoveItem(FName ItemId, int32 Count)
{
	if (Count <= 0 || !HasItems(ItemId, Count))
	{
		return false;
	}
	int32 Remaining = Count;
	for (int32 i = Stacks.Num() - 1; i >= 0 && Remaining > 0; --i)
	{
		if (Stacks[i].ItemId == ItemId)
		{
			const int32 Taken = FMath::Min(Remaining, Stacks[i].Count);
			Stacks[i].Count -= Taken;
			Remaining -= Taken;
			if (Stacks[i].Count == 0)
			{
				Stacks.RemoveAt(i);
			}
		}
	}
	OnInventoryChanged.Broadcast();
	return true;
}

int32 UInventoryComponent::GetCount(FName ItemId) const
{
	int32 Total = 0;
	for (const FItemStack& Stack : Stacks)
	{
		if (Stack.ItemId == ItemId)
		{
			Total += Stack.Count;
		}
	}
	return Total;
}

int32 UInventoryComponent::GetRoomFor(FName ItemId) const
{
	if (ItemId.IsNone())
	{
		return 0;
	}
	int32 Room = FMath::Max(MaxSlots - Stacks.Num(), 0) * MaxStackSize;
	for (const FItemStack& Stack : Stacks)
	{
		if (Stack.ItemId == ItemId)
		{
			Room += FMath::Max(MaxStackSize - Stack.Count, 0);
		}
	}
	return Room;
}
