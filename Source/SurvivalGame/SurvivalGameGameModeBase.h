// Copyright V Game Development.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SurvivalTypes.h"
#include "SurvivalGameGameModeBase.generated.h"

class APlayerController;
class ASurvivalCharacter;
class USurvivalSaveGame;

/** Rules for a V session: which classes make up a player, when they spawn, and saving and loading. */
UCLASS()
class SURVIVALGAME_API ASurvivalGameGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASurvivalGameGameModeBase();

	/** New game: forgets any save and spawns the player with the chosen body. */
	void StartNewGame(APlayerController* Player, ESurvivorBody Body);
	/** Continue: rebuilds the saved world and spawns the player where they were. Falls back to false if there is no usable save. */
	bool ContinueFromSave(APlayerController* Player);

	/** Writes the current world to the save slot. */
	bool SaveNow();
	/** Reopens the level and continues from the save. False if there is no save to load. */
	bool QuickLoad();

	/** Called by a newly possessed survivor: applies the saved player state once, right after Continue. */
	void ApplyPendingPlayerRestore(ASurvivalCharacter* Survivor);

	/** Seconds between autosaves; 0 turns autosave off. */
	UPROPERTY(EditAnywhere, Category = "Save") float AutosaveSeconds = 120.f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void Autosave();
	ASurvivalCharacter* FindPlayerSurvivor() const;

	UPROPERTY(Transient) TObjectPtr<USurvivalSaveGame> PendingPlayerRestore;
	bool bWorldRestored = false;
	bool bSessionStarted = false;
	FTimerHandle AutosaveTimer;
};
