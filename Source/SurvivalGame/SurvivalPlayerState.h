// Copyright V Game Development.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "SurvivalTypes.h"
#include "SurvivalPlayerState.generated.h"

/** Per-player data that outlives a single body: survives death and is shared with other players. */
UCLASS()
class SURVIVALGAME_API ASurvivalPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	/** Keeps the choice across seamless travel and reconnects. */
	virtual void CopyProperties(APlayerState* PlayerState) override;
	virtual void OverrideWith(APlayerState* PlayerState) override;

	/** Server only: records the player's choice and pushes it to clients right away. */
	void SetBody(ESurvivorBody NewBody);

	UPROPERTY(ReplicatedUsing = OnRep_Body, BlueprintReadOnly, Category = "Survivor") ESurvivorBody Body = ESurvivorBody::Male;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Survivor") bool bHasChosenBody = false;

private:
	UFUNCTION() void OnRep_Body();
};
