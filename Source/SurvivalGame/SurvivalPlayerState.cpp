// Copyright V Game Development.

#include "SurvivalPlayerState.h"
#include "SurvivalCharacter.h"
#include "Net/UnrealNetwork.h"

void ASurvivalPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASurvivalPlayerState, Body);
	DOREPLIFETIME(ASurvivalPlayerState, bHasChosenBody);
}

void ASurvivalPlayerState::CopyProperties(APlayerState* PlayerState)
{
	Super::CopyProperties(PlayerState);
	if (ASurvivalPlayerState* Target = Cast<ASurvivalPlayerState>(PlayerState))
	{
		Target->Body = Body;
		Target->bHasChosenBody = bHasChosenBody;
	}
}

void ASurvivalPlayerState::OverrideWith(APlayerState* PlayerState)
{
	Super::OverrideWith(PlayerState);
	if (const ASurvivalPlayerState* Source = Cast<ASurvivalPlayerState>(PlayerState))
	{
		Body = Source->Body;
		bHasChosenBody = Source->bHasChosenBody;
	}
}

void ASurvivalPlayerState::SetBody(ESurvivorBody NewBody)
{
	Body = NewBody;
	bHasChosenBody = true;
	ForceNetUpdate();
}

void ASurvivalPlayerState::OnRep_Body()
{
	// The pawn may have arrived on this client before the choice did; refresh its look now.
	if (ASurvivalCharacter* Survivor = GetPawn<ASurvivalCharacter>())
	{
		Survivor->ApplyBodyLook();
	}
}
