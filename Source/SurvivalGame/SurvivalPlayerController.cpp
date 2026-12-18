// Copyright V Game Development.

#include "SurvivalPlayerController.h"
#include "SurvivalPlayerState.h"
#include "SCharacterSelectWidget.h"
#include "SurvivalGameGameModeBase.h"
#include "SurvivalSaveGame.h"
#include "SurvivalSaveSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/GameModeBase.h"
#include "Engine/World.h"

bool ASurvivalPlayerController::CanRestartPlayer()
{
	const ASurvivalPlayerState* State = GetPlayerState<ASurvivalPlayerState>();
	return Super::CanRestartPlayer() && State && State->bHasChosenBody;
}

void ASurvivalPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalController())
	{
		const ASurvivalPlayerState* State = GetPlayerState<ASurvivalPlayerState>();
		USurvivalSaveSubsystem* Saves = GetGameInstance() ? GetGameInstance()->GetSubsystem<USurvivalSaveSubsystem>() : nullptr;
		if (State && State->bHasChosenBody)
		{
			// Already playing (seamless travel); nothing to choose.
		}
		else if (Saves && Saves->ConsumeContinueRequest())
		{
			// Quick load reopened the level: go straight back into the saved game.
			ServerContinue();
		}
		else
		{
			ShowCharacterSelect();
		}
	}
}

void ASurvivalPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (CharacterSelectWidget.IsValid() && IsLocalController())
	{
		// The menu set the shared viewport to UI-only; hand it back in a normal state.
		SetInputMode(FInputModeGameOnly());
		SetShowMouseCursor(false);
	}
	HideCharacterSelect();
	Super::EndPlay(EndPlayReason);
}

void ASurvivalPlayerController::ShowCharacterSelect()
{
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (!Viewport || CharacterSelectWidget.IsValid())
	{
		return;
	}

	const USurvivalSaveSubsystem* Saves = GetGameInstance() ? GetGameInstance()->GetSubsystem<USurvivalSaveSubsystem>() : nullptr;
	const USurvivalSaveGame* Save = Saves ? Saves->LoadSave() : nullptr;

	CharacterSelectWidget = SNew(SCharacterSelectWidget)
		.ShowContinue(Save && Save->bHasPlayer)
		.OnBodyChosen(FOnBodyChosen::CreateUObject(this, &ASurvivalPlayerController::HandleBodyChosen))
		.OnContinueChosen(FOnContinueChosen::CreateUObject(this, &ASurvivalPlayerController::HandleContinueChosen));
	Viewport->AddViewportWidgetContent(CharacterSelectWidget.ToSharedRef(), 100);

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(CharacterSelectWidget);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	SetShowMouseCursor(true);
}

void ASurvivalPlayerController::HideCharacterSelect()
{
	if (!CharacterSelectWidget.IsValid())
	{
		return;
	}
	if (UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr)
	{
		Viewport->RemoveViewportWidgetContent(CharacterSelectWidget.ToSharedRef());
	}
	CharacterSelectWidget.Reset();
}

void ASurvivalPlayerController::CloseMenuForPlay()
{
	HideCharacterSelect();
	SetInputMode(FInputModeGameOnly());
	SetShowMouseCursor(false);
}

void ASurvivalPlayerController::HandleBodyChosen(ESurvivorBody Body)
{
	CloseMenuForPlay();
	ServerChooseBody(Body);
}

void ASurvivalPlayerController::HandleContinueChosen()
{
	CloseMenuForPlay();
	ServerContinue();
}

void ASurvivalPlayerController::ServerChooseBody_Implementation(ESurvivorBody Body)
{
	if (ASurvivalGameGameModeBase* GameMode = GetWorld()->GetAuthGameMode<ASurvivalGameGameModeBase>())
	{
		GameMode->StartNewGame(this, Body);
	}
}

void ASurvivalPlayerController::ServerContinue_Implementation()
{
	ASurvivalGameGameModeBase* GameMode = GetWorld()->GetAuthGameMode<ASurvivalGameGameModeBase>();
	if (GameMode && !GameMode->ContinueFromSave(this))
	{
		// The save could not be used (missing, other map, newer version): fall back to the menu.
		if (IsLocalController())
		{
			ShowCharacterSelect();
		}
	}
}
