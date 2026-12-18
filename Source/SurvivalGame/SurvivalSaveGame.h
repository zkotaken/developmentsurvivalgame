// Copyright V Game Development.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "BuildPiece.h"
#include "InventoryComponent.h"
#include "SurvivalTypes.h"
#include "SurvivalSaveGame.generated.h"

USTRUCT()
struct FSavedBuildPiece
{
	GENERATED_BODY()

	UPROPERTY() EBuildPieceType Type = EBuildPieceType::Foundation;
	UPROPERTY() FTransform Transform;
};

/** Everything written to disk for one V save slot. Single player for now; one player block. */
UCLASS()
class SURVIVALGAME_API USurvivalSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/** Bumped whenever the layout changes, so old saves can be upgraded or rejected. */
	static constexpr int32 CurrentVersion = 1;

	UPROPERTY() int32 Version = CurrentVersion;
	UPROPERTY() FDateTime SavedAt;
	UPROPERTY() FString MapName;

	UPROPERTY() ESurvivorBody Body = ESurvivorBody::Male;
	UPROPERTY() bool bHasPlayer = false;
	UPROPERTY() FTransform PlayerTransform;
	UPROPERTY() FRotator ControlRotation = FRotator::ZeroRotator;
	UPROPERTY() float Health = 100.f;
	UPROPERTY() float Stamina = 100.f;
	UPROPERTY() float Hunger = 100.f;
	UPROPERTY() float Thirst = 100.f;
	UPROPERTY() TArray<FItemStack> Inventory;

	UPROPERTY() TArray<FSavedBuildPiece> BuildPieces;
};
