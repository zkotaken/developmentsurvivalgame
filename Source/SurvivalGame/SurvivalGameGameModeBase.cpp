// Copyright V Game Development.

#include "SurvivalGameGameModeBase.h"
#include "SurvivalCharacter.h"
#include "SurvivalHUD.h"
#include "SurvivalPlayerController.h"
#include "SurvivalPlayerState.h"
#include "SurvivalSaveGame.h"
#include "SurvivalSaveSubsystem.h"
#include "SurvivalStatsComponent.h"
#include "InventoryComponent.h"
#include "BuildPiece.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ASurvivalGameGameModeBase::ASurvivalGameGameModeBase()
{
	DefaultPawnClass = ASurvivalCharacter::StaticClass();
	PlayerControllerClass = ASurvivalPlayerController::StaticClass();
	PlayerStateClass = ASurvivalPlayerState::StaticClass();
	HUDClass = ASurvivalHUD::StaticClass();
}

void ASurvivalGameGameModeBase::BeginPlay()
{
	Super::BeginPlay();
	if (AutosaveSeconds > 0.f)
	{
		GetWorldTimerManager().SetTimer(AutosaveTimer, this, &ASurvivalGameGameModeBase::Autosave, AutosaveSeconds, true);
	}
}

void ASurvivalGameGameModeBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Save on quitting the game or stopping play, but not when a quick load is replacing the level.
	USurvivalSaveSubsystem* Saves = GetGameInstance() ? GetGameInstance()->GetSubsystem<USurvivalSaveSubsystem>() : nullptr;
	const bool bQuickLoading = EndPlayReason == EEndPlayReason::LevelTransition;
	if (bSessionStarted && Saves && !bQuickLoading)
	{
		Saves->SaveWorld(GetWorld(), FindPlayerSurvivor());
	}
	Super::EndPlay(EndPlayReason);
}

ASurvivalCharacter* ASurvivalGameGameModeBase::FindPlayerSurvivor() const
{
	const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	return PC ? Cast<ASurvivalCharacter>(PC->GetPawn()) : nullptr;
}

void ASurvivalGameGameModeBase::StartNewGame(APlayerController* Player, ESurvivorBody Body)
{
	ASurvivalPlayerState* State = Player ? Player->GetPlayerState<ASurvivalPlayerState>() : nullptr;
	if (!State || State->bHasChosenBody)
	{
		return;
	}
	if (USurvivalSaveSubsystem* Saves = GetGameInstance()->GetSubsystem<USurvivalSaveSubsystem>())
	{
		Saves->DeleteSave();
	}
	bSessionStarted = true;
	State->SetBody(Body);
	RestartPlayer(Player);
}

bool ASurvivalGameGameModeBase::ContinueFromSave(APlayerController* Player)
{
	ASurvivalPlayerState* State = Player ? Player->GetPlayerState<ASurvivalPlayerState>() : nullptr;
	USurvivalSaveSubsystem* Saves = GetGameInstance()->GetSubsystem<USurvivalSaveSubsystem>();
	USurvivalSaveGame* Save = Saves ? Saves->LoadSave() : nullptr;
	if (!State || State->bHasChosenBody || !Save || !Save->bHasPlayer)
	{
		return false;
	}
	if (Save->MapName != UGameplayStatics::GetCurrentLevelName(this, true))
	{
		UE_LOG(LogTemp, Warning, TEXT("Save is for map %s, not this one; starting fresh."), *Save->MapName);
		return false;
	}

	if (!bWorldRestored)
	{
		bWorldRestored = true;
		for (const FSavedBuildPiece& Saved : Save->BuildPieces)
		{
			ABuildPiece* Piece = GetWorld()->SpawnActorDeferred<ABuildPiece>(ABuildPiece::StaticClass(), Saved.Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			if (Piece)
			{
				Piece->PieceType = Saved.Type;
				Piece->FinishSpawning(Saved.Transform);
			}
		}
	}

	bSessionStarted = true;
	PendingPlayerRestore = Save;
	State->SetBody(Save->Body);
	RestartPlayer(Player);
	return true;
}

void ASurvivalGameGameModeBase::ApplyPendingPlayerRestore(ASurvivalCharacter* Survivor)
{
	if (!Survivor || !PendingPlayerRestore)
	{
		return;
	}
	const USurvivalSaveGame* Save = PendingPlayerRestore;
	PendingPlayerRestore = nullptr;

	Survivor->TeleportTo(Save->PlayerTransform.GetLocation(), Save->PlayerTransform.Rotator(), false, true);
	if (AController* Controller = Survivor->GetController())
	{
		Controller->SetControlRotation(Save->ControlRotation);
	}
	Survivor->GetStats()->RestoreState(Save->Health, Save->Stamina, Save->Hunger, Save->Thirst);
	Survivor->GetInventory()->SetStacks(Save->Inventory);
}

bool ASurvivalGameGameModeBase::SaveNow()
{
	USurvivalSaveSubsystem* Saves = GetGameInstance()->GetSubsystem<USurvivalSaveSubsystem>();
	return bSessionStarted && Saves && Saves->SaveWorld(GetWorld(), FindPlayerSurvivor());
}

void ASurvivalGameGameModeBase::Autosave()
{
	const ASurvivalCharacter* Survivor = FindPlayerSurvivor();
	if (Survivor && !Survivor->GetStats()->IsDead())
	{
		SaveNow();
	}
}

bool ASurvivalGameGameModeBase::QuickLoad()
{
	USurvivalSaveSubsystem* Saves = GetGameInstance()->GetSubsystem<USurvivalSaveSubsystem>();
	const USurvivalSaveGame* Save = Saves ? Saves->LoadSave() : nullptr;
	if (!Save || !Save->bHasPlayer)
	{
		return false;
	}
	Saves->SetContinueOnNextLevel(true);
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
	return true;
}
