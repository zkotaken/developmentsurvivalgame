// Copyright V Game Development.

#pragma once

#include "CoreMinimal.h"
#include "SurvivalTypes.generated.h"

/** Body type picked at the start of the game. The full character creator builds on this later. */
UENUM(BlueprintType)
enum class ESurvivorBody : uint8
{
	Male,
	Female
};
