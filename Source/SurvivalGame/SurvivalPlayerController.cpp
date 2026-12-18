// Copyright V Game Development.

#include "SurvivalPlayerController.h"
#include "SurvivalPlayerState.h"
#include "SCharacterSelectWidget.h"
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
		if (!State || !State->bHasChosenBody)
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

	CharacterSelectWidget = SNew(SCharacterSelectWidget)
		.OnBodyChosen(FOnBodyChosen::CreateUObject(this, &ASurvivalPlayerController::HandleBodyChosen));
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

void ASurvivalPlayerController::HandleBodyChosen(ESurvivorBody Body)
{
	HideCharacterSelect();
	SetInputMode(FInputModeGameOnly());
	SetShowMouseCursor(false);
	ServerChooseBody(Body);
}

void ASurvivalPlayerController::ServerChooseBody_Implementation(ESurvivorBody Body)
{
	ASurvivalPlayerState* State = GetPlayerState<ASurvivalPlayerState>();
	if (!State || State->bHasChosenBody)
	{
		return;
	}
	State->SetBody(Body);

	if (AGameModeBase* GameMode = GetWorld()->GetAuthGameMode())
	{
		GameMode->RestartPlayer(this);
	}
}
