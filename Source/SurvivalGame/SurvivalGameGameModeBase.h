// Copyright V Game Development.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SurvivalGameGameModeBase.generated.h"

/** Rules for a V session: which classes make up a player, and when they spawn. */
UCLASS()
class SURVIVALGAME_API ASurvivalGameGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASurvivalGameGameModeBase();
};
