// Copyright V Game Development.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SurvivalTypes.h"
#include "SurvivalPlayerController.generated.h"

class SWidget;

/** Shows the survivor choice menu on first join and spawns the player once they pick. */
UCLASS()
class SURVIVALGAME_API ASurvivalPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	/** The game mode only spawns a body once a survivor has been chosen. */
	virtual bool CanRestartPlayer() override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void ShowCharacterSelect();
	void HideCharacterSelect();
	void HandleBodyChosen(ESurvivorBody Body);
	void HandleContinueChosen();
	void CloseMenuForPlay();

	UFUNCTION(Server, Reliable) void ServerChooseBody(ESurvivorBody Body);
	UFUNCTION(Server, Reliable) void ServerContinue();

	TSharedPtr<SWidget> CharacterSelectWidget;
};
