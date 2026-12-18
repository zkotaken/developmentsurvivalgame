// Copyright V Game Development.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InventoryComponent.generated.h"

USTRUCT(BlueprintType)
struct FItemStack
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory") FName ItemId;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory") int32 Count = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryChanged);

/** A simple slot-limited inventory of stacked items, keyed by item id (Wood, Stone, Berries...). */
UCLASS(ClassGroup = (Survival), meta = (BlueprintSpawnableComponent))
class SURVIVALGAME_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Adds items, filling existing stacks first. Returns how many did not fit. */
	UFUNCTION(BlueprintCallable, Category = "Inventory") int32 AddItem(FName ItemId, int32 Count);

	/** Removes items only if the full amount is present. */
	UFUNCTION(BlueprintCallable, Category = "Inventory") bool RemoveItem(FName ItemId, int32 Count);

	UFUNCTION(BlueprintPure, Category = "Inventory") int32 GetCount(FName ItemId) const;
	/** How many more of this item would fit, counting space in existing stacks and empty slots. */
	UFUNCTION(BlueprintPure, Category = "Inventory") int32 GetRoomFor(FName ItemId) const;
	UFUNCTION(BlueprintPure, Category = "Inventory") bool HasItems(FName ItemId, int32 Count) const { return GetCount(ItemId) >= Count; }
	UFUNCTION(BlueprintPure, Category = "Inventory") const TArray<FItemStack>& GetStacks() const { return Stacks; }
	/** Replaces the contents (used when loading a save). Stacks are re-packed, so slot and stack limits still hold. */
	void SetStacks(const TArray<FItemStack>& NewStacks);

	UPROPERTY(BlueprintAssignable, Category = "Inventory") FOnInventoryChanged OnInventoryChanged;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory", meta = (ClampMin = 1)) int32 MaxSlots = 24;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory", meta = (ClampMin = 1)) int32 MaxStackSize = 100;

private:
	UPROPERTY(VisibleAnywhere, Category = "Inventory") TArray<FItemStack> Stacks;
};
