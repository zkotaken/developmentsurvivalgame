// Copyright V Game Development.

#include "SurvivalSaveSubsystem.h"
#include "SurvivalSaveGame.h"
#include "SurvivalCharacter.h"
#include "SurvivalStatsComponent.h"
#include "InventoryComponent.h"
#include "CraftingComponent.h"
#include "SurvivalPlayerState.h"
#include "BuildPiece.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

DEFINE_LOG_CATEGORY_STATIC(LogVSave, Log, All);

const FString USurvivalSaveSubsystem::SlotName = TEXT("V_Slot0");

bool USurvivalSaveSubsystem::HasSave() const
{
	return UGameplayStatics::DoesSaveGameExist(SlotName, 0);
}

USurvivalSaveGame* USurvivalSaveSubsystem::LoadSave() const
{
	if (!HasSave())
	{
		return nullptr;
	}
	USurvivalSaveGame* Save = Cast<USurvivalSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
	if (!Save)
	{
		UE_LOG(LogVSave, Warning, TEXT("Save slot %s could not be read."), *SlotName);
		return nullptr;
	}
	if (Save->Version > USurvivalSaveGame::CurrentVersion)
	{
		UE_LOG(LogVSave, Warning, TEXT("Save slot %s is from a newer version (%d)."), *SlotName, Save->Version);
		return nullptr;
	}
	return Save;
}

bool USurvivalSaveSubsystem::SaveWorld(UWorld* World, ASurvivalCharacter* Player)
{
	if (!World)
	{
		return false;
	}

	USurvivalSaveGame* Save = Cast<USurvivalSaveGame>(UGameplayStatics::CreateSaveGameObject(USurvivalSaveGame::StaticClass()));
	Save->SavedAt = FDateTime::UtcNow();
	Save->MapName = UGameplayStatics::GetCurrentLevelName(World, true);

	const USurvivalStatsComponent* Stats = Player ? Player->GetStats() : nullptr;
	if (Player && Stats && !Stats->IsDead())
	{
		Save->bHasPlayer = true;
		if (const ASurvivalPlayerState* State = Player->GetPlayerState<ASurvivalPlayerState>())
		{
			Save->Body = State->Body;
		}
		Save->PlayerTransform = Player->GetActorTransform();
		Save->ControlRotation = Player->GetControlRotation();
		Save->Health = Stats->Health;
		Save->Stamina = Stats->Stamina;
		Save->Hunger = Stats->Hunger;
		Save->Thirst = Stats->Thirst;
		Save->Inventory = Player->GetInventory()->GetStacks();

		// Ingredients of a craft still in progress are saved as ingredients, so nothing is lost.
		if (const UCraftingComponent* Crafting = Player->FindComponentByClass<UCraftingComponent>(); Crafting && Crafting->IsCrafting())
		{
			for (const FItemStack& Ingredient : Crafting->GetRecipes()[Crafting->GetActiveRecipe()].Ingredients)
			{
				Save->Inventory.Add(Ingredient);
			}
		}
	}
	else if (const USurvivalSaveGame* Previous = LoadSave())
	{
		// A dead or missing player keeps the last good player state rather than wiping it.
		Save->bHasPlayer = Previous->bHasPlayer;
		Save->Body = Previous->Body;
		Save->PlayerTransform = Previous->PlayerTransform;
		Save->ControlRotation = Previous->ControlRotation;
		Save->Health = Previous->Health;
		Save->Stamina = Previous->Stamina;
		Save->Hunger = Previous->Hunger;
		Save->Thirst = Previous->Thirst;
		Save->Inventory = Previous->Inventory;
	}

	for (TActorIterator<ABuildPiece> It(World); It; ++It)
	{
		if (IsValid(*It))
		{
			Save->BuildPieces.Add({ It->PieceType, It->GetActorTransform() });
		}
	}

	const bool bSaved = UGameplayStatics::SaveGameToSlot(Save, SlotName, 0);
	UE_LOG(LogVSave, Log, TEXT("Saved to %s: %s, %d build pieces."), *SlotName, bSaved ? TEXT("ok") : TEXT("FAILED"), Save->BuildPieces.Num());
	return bSaved;
}

void USurvivalSaveSubsystem::DeleteSave()
{
	if (HasSave())
	{
		UGameplayStatics::DeleteGameInSlot(SlotName, 0);
	}
}

bool USurvivalSaveSubsystem::ConsumeContinueRequest()
{
	const bool bRequested = bContinueOnNextLevel;
	bContinueOnNextLevel = false;
	return bRequested;
}
