// Copyright V Game Development.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InventoryComponent.h"
#include "CraftingComponent.generated.h"

/** One thing that can be made by hand: what it costs, what it gives and how long it takes. */
USTRUCT(BlueprintType)
struct FCraftingRecipe
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crafting") FName OutputItemId;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crafting", meta = (ClampMin = 1)) int32 OutputCount = 1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crafting") FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crafting") TArray<FItemStack> Ingredients;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crafting", meta = (ClampMin = 0)) float CraftSeconds = 2.f;
};

UENUM(BlueprintType)
enum class ECraftResult : uint8
{
	Started,
	Busy,
	MissingIngredients,
	NoRoom,
	InvalidRecipe
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCraftFinished, FName, ItemId);

/**
 * Hand crafting from the owner's inventory. One item is crafted at a time: ingredients are taken
 * when crafting starts and the result is added when the timer ends. Cancelling refunds the ingredients.
 * Recipes are set on the component for the grey-box; they move to a data table after Phase 1.
 */
UCLASS(ClassGroup = (Survival), meta = (BlueprintSpawnableComponent))
class SURVIVALGAME_API UCraftingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCraftingComponent();

	UFUNCTION(BlueprintCallable, Category = "Crafting") ECraftResult StartCraft(int32 RecipeIndex);
	/** Stops the current craft and gives the ingredients back. */
	UFUNCTION(BlueprintCallable, Category = "Crafting") void CancelCraft();

	UFUNCTION(BlueprintPure, Category = "Crafting") bool IsCrafting() const { return ActiveRecipe != INDEX_NONE; }
	UFUNCTION(BlueprintPure, Category = "Crafting") int32 GetActiveRecipe() const { return ActiveRecipe; }
	/** 0 to 1 through the current craft, 0 when idle. */
	UFUNCTION(BlueprintPure, Category = "Crafting") float GetProgress() const;
	UFUNCTION(BlueprintPure, Category = "Crafting") bool CanAfford(int32 RecipeIndex) const;
	UFUNCTION(BlueprintPure, Category = "Crafting") const TArray<FCraftingRecipe>& GetRecipes() const { return Recipes; }
	/** "3 wood, 2 stone" */
	FText GetCostText(int32 RecipeIndex) const;

	UPROPERTY(BlueprintAssignable, Category = "Crafting") FOnCraftFinished OnCraftFinished;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crafting") TArray<FCraftingRecipe> Recipes;

private:
	UInventoryComponent* GetInventory() const;
	void FinishCraft();

	int32 ActiveRecipe = INDEX_NONE;
	FTimerHandle CraftTimer;
};
