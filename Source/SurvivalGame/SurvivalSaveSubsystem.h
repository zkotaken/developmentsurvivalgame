// Copyright V Game Development.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SurvivalSaveSubsystem.generated.h"

class USurvivalSaveGame;
class ASurvivalCharacter;

/**
 * Owns V's save slot: writing the world to disk, reading it back, and remembering across a
 * level reload that the next session should continue from the save (quick load).
 */
UCLASS()
class SURVIVALGAME_API USurvivalSaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static const FString SlotName;

	bool HasSave() const;
	/** Reads the slot from disk. Null if there is none or it is from an unsupported version. */
	USurvivalSaveGame* LoadSave() const;
	/** Writes the given world's player and build pieces to the slot. Returns false if nothing was written. */
	bool SaveWorld(UWorld* World, ASurvivalCharacter* Player);
	void DeleteSave();

	/** Quick load: set before reopening the level so the new session continues from the save. */
	void SetContinueOnNextLevel(bool bContinue) { bContinueOnNextLevel = bContinue; }
	/** Reads and clears the quick-load request. */
	bool ConsumeContinueRequest();

private:
	bool bContinueOnNextLevel = false;
};
