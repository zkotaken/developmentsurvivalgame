// Copyright V Game Development.

#include "SurvivalGameGameModeBase.h"
#include "SurvivalCharacter.h"
#include "SurvivalHUD.h"
#include "SurvivalPlayerController.h"
#include "SurvivalPlayerState.h"

ASurvivalGameGameModeBase::ASurvivalGameGameModeBase()
{
	DefaultPawnClass = ASurvivalCharacter::StaticClass();
	PlayerControllerClass = ASurvivalPlayerController::StaticClass();
	PlayerStateClass = ASurvivalPlayerState::StaticClass();
	HUDClass = ASurvivalHUD::StaticClass();
}
