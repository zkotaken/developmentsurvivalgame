// Copyright V Game Development.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SurvivalHUD.generated.h"

/** Prototype HUD drawn on the canvas: stat bars, crosshair, prompts, inventory and build info. */
UCLASS()
class SURVIVALGAME_API ASurvivalHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawBar(float X, float Y, float Fraction, const FLinearColor& Color, const FString& Label);
};
