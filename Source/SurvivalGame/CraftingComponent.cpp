// Copyright V Game Development.

#include "CraftingComponent.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "V"

namespace
{
	FCraftingRecipe MakeRecipe(const TCHAR* OutputId, const FText& Name, float Seconds, std::initializer_list<FItemStack> Ingredients)
	{
		FCraftingRecipe Recipe;
		Recipe.OutputItemId = OutputId;
		Recipe.DisplayName = Name;
		Recipe.CraftSeconds = Seconds;
		Recipe.Ingredients = Ingredients;
		return Recipe;
	}
}

UCraftingComponent::UCraftingComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	Recipes.Add(MakeRecipe(TEXT("StoneHatchet"), LOCTEXT("StoneHatchet", "Stone hatchet"), 3.f, { { TEXT("Wood"), 3 }, { TEXT("Stone"), 2 } }));
	Recipes.Add(MakeRecipe(TEXT("StonePickaxe"), LOCTEXT("StonePickaxe", "Stone pickaxe"), 3.f, { { TEXT("Wood"), 3 }, { TEXT("Stone"), 3 } }));
}

UInventoryComponent* UCraftingComponent::GetInventory() const
{
	return GetOwner() ? GetOwner()->FindComponentByClass<UInventoryComponent>() : nullptr;
}

bool UCraftingComponent::CanAfford(int32 RecipeIndex) const
{
	const UInventoryComponent* Inventory = GetInventory();
	if (!Inventory || !Recipes.IsValidIndex(RecipeIndex))
	{
		return false;
	}
	// Sum per item, in case a recipe lists the same item twice.
	TMap<FName, int32> Needed;
	for (const FItemStack& Ingredient : Recipes[RecipeIndex].Ingredients)
	{
		Needed.FindOrAdd(Ingredient.ItemId) += Ingredient.Count;
	}
	for (const TPair<FName, int32>& Pair : Needed)
	{
		if (!Inventory->HasItems(Pair.Key, Pair.Value))
		{
			return false;
		}
	}
	return true;
}

ECraftResult UCraftingComponent::StartCraft(int32 RecipeIndex)
{
	UInventoryComponent* Inventory = GetInventory();
	if (!Inventory || !Recipes.IsValidIndex(RecipeIndex) || Recipes[RecipeIndex].OutputItemId.IsNone())
	{
		return ECraftResult::InvalidRecipe;
	}
	if (IsCrafting())
	{
		return ECraftResult::Busy;
	}
	if (!CanAfford(RecipeIndex))
	{
		return ECraftResult::MissingIngredients;
	}
	const FCraftingRecipe& Recipe = Recipes[RecipeIndex];
	// Room is checked before anything is taken. Using up the ingredients may free a slot, so this is conservative.
	if (Inventory->GetRoomFor(Recipe.OutputItemId) < Recipe.OutputCount)
	{
		return ECraftResult::NoRoom;
	}

	for (const FItemStack& Ingredient : Recipe.Ingredients)
	{
		Inventory->RemoveItem(Ingredient.ItemId, Ingredient.Count);
	}
	ActiveRecipe = RecipeIndex;

	if (Recipe.CraftSeconds <= 0.f)
	{
		FinishCraft();
	}
	else
	{
		GetWorld()->GetTimerManager().SetTimer(CraftTimer, this, &UCraftingComponent::FinishCraft, Recipe.CraftSeconds, false);
	}
	return ECraftResult::Started;
}

void UCraftingComponent::FinishCraft()
{
	if (!Recipes.IsValidIndex(ActiveRecipe))
	{
		ActiveRecipe = INDEX_NONE;
		return;
	}
	const FCraftingRecipe& Recipe = Recipes[ActiveRecipe];
	ActiveRecipe = INDEX_NONE;
	if (UInventoryComponent* Inventory = GetInventory())
	{
		Inventory->AddItem(Recipe.OutputItemId, Recipe.OutputCount);
	}
	OnCraftFinished.Broadcast(Recipe.OutputItemId);
}

void UCraftingComponent::CancelCraft()
{
	if (!IsCrafting())
	{
		return;
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CraftTimer);
	}
	if (UInventoryComponent* Inventory = GetInventory(); Inventory && Recipes.IsValidIndex(ActiveRecipe))
	{
		for (const FItemStack& Ingredient : Recipes[ActiveRecipe].Ingredients)
		{
			Inventory->AddItem(Ingredient.ItemId, Ingredient.Count);
		}
	}
	ActiveRecipe = INDEX_NONE;
}

float UCraftingComponent::GetProgress() const
{
	if (!IsCrafting())
	{
		return 0.f;
	}
	const UWorld* World = GetWorld();
	if (!World || !World->GetTimerManager().IsTimerActive(CraftTimer))
	{
		return 1.f;
	}
	const float Elapsed = World->GetTimerManager().GetTimerElapsed(CraftTimer);
	const float Total = Elapsed + World->GetTimerManager().GetTimerRemaining(CraftTimer);
	return Total > 0.f ? FMath::Clamp(Elapsed / Total, 0.f, 1.f) : 1.f;
}

FText UCraftingComponent::GetCostText(int32 RecipeIndex) const
{
	if (!Recipes.IsValidIndex(RecipeIndex))
	{
		return FText::GetEmpty();
	}
	TArray<FString> Parts;
	for (const FItemStack& Ingredient : Recipes[RecipeIndex].Ingredients)
	{
		Parts.Add(FString::Printf(TEXT("%d %s"), Ingredient.Count, *Ingredient.ItemId.ToString().ToLower()));
	}
	return FText::FromString(FString::Join(Parts, TEXT(", ")));
}

void UCraftingComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// A craft in progress when the owner goes away (death, level change) is refunded rather than lost.
	CancelCraft();
	Super::EndPlay(EndPlayReason);
}

#undef LOCTEXT_NAMESPACE
