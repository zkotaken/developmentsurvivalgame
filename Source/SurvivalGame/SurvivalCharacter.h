// Copyright V Game Development.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "BuildPiece.h"
#include "SurvivalCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UInputAction;
class UInputMappingContext;
class USurvivalStatsComponent;
class UInventoryComponent;
class UCraftingComponent;
class AHarvestableResource;
struct FInputActionValue;

/**
 * The player's survivor. Third-person camera, survival stats, inventory,
 * gathering from resource nodes and placing building pieces.
 *
 * Controls (prototype): WASD move, mouse look, Space jump, Shift sprint,
 * E or left mouse to gather, F to eat berries, B to toggle build mode,
 * 1 / 2 to pick foundation or wall, left mouse to place while building, C for the crafting
 * menu (1 / 2 / 3 craft while it is open), F5 quick save, F9 quick load.
 */
UCLASS()
class SURVIVALGAME_API ASurvivalCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ASurvivalCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void PawnClientRestart() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_PlayerState() override;
	virtual void FellOutOfWorld(const UDamageType& DamageType) override;

	/** Shapes the placeholder body for the male or female survivor chosen at the start. */
	void ApplyBodyLook();

	USurvivalStatsComponent* GetStats() const { return Stats; }
	UInventoryComponent* GetInventory() const { return Inventory; }
	UCraftingComponent* GetCrafting() const { return Crafting; }
	bool IsCraftMenuOpen() const { return bCraftMenuOpen; }

	/** The resource under the crosshair, if close enough to gather. */
	AHarvestableResource* GetFocusedResource() const { return FocusedResource.Get(); }
	bool IsInBuildMode() const { return bBuildMode; }
	EBuildPieceType GetSelectedPiece() const { return SelectedPiece; }
	FText GetPieceCostText(EBuildPieceType Piece) const;
	/** Short line of feedback for the HUD ("Not enough wood", ...). */
	const FText& GetStatusMessage() const { return StatusMessage; }
	float GetStatusMessageTimeLeft() const { return StatusMessageTimeLeft; }

	UPROPERTY(EditAnywhere, Category = "Survival") float WalkSpeed = 450.f;
	UPROPERTY(EditAnywhere, Category = "Survival") float SprintSpeed = 750.f;
	UPROPERTY(EditAnywhere, Category = "Survival") float SprintStaminaPerSecond = 20.f;
	UPROPERTY(EditAnywhere, Category = "Survival") float JumpStaminaCost = 10.f;
	UPROPERTY(EditAnywhere, Category = "Survival") float InteractRange = 350.f;
	UPROPERTY(EditAnywhere, Category = "Survival") float GatherCooldown = 0.6f;
	UPROPERTY(EditAnywhere, Category = "Survival") float BuildRange = 900.f;
	/** After stamina runs out, sprint stays off until stamina is back to this fraction of max. */
	UPROPERTY(EditAnywhere, Category = "Survival", meta = (ClampMin = 0, ClampMax = 1)) float SprintRecoverFraction = 0.25f;
	UPROPERTY(EditAnywhere, Category = "Survival") float RespawnDelay = 5.f;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Camera") TObjectPtr<USpringArmComponent> CameraBoom;
	UPROPERTY(VisibleAnywhere, Category = "Camera") TObjectPtr<UCameraComponent> FollowCamera;
	/** Placeholder body until the character art and animation are in. */
	UPROPERTY(VisibleAnywhere, Category = "Body") TObjectPtr<UStaticMeshComponent> BodyMesh;
	UPROPERTY(VisibleAnywhere, Category = "Body") TObjectPtr<UStaticMeshComponent> HeadMesh;
	UPROPERTY(VisibleAnywhere, Category = "Survival") TObjectPtr<USurvivalStatsComponent> Stats;
	UPROPERTY(VisibleAnywhere, Category = "Survival") TObjectPtr<UInventoryComponent> Inventory;
	UPROPERTY(VisibleAnywhere, Category = "Survival") TObjectPtr<UCraftingComponent> Crafting;

private:
	void CreateInput();

	void MoveForward(const FInputActionValue& Value);
	void MoveRight(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void StartJump();
	void StartSprint();
	void StopSprint();
	void PrimaryAction();
	void EatFood();
	void ToggleBuildMode();
	void SelectFoundation();
	void SelectWall();
	void SelectThird();
	void ToggleCraftMenu();
	void TryCraft(int32 RecipeIndex);
	void QuickSave();
	void QuickLoad();
	UFUNCTION() void HandleCraftFinished(FName ItemId);

	void UpdateFocus();
	void TryPlacePiece();
	bool ComputePlacement(FTransform& OutTransform) const;
	void ShowStatus(const FText& Message, float Duration = 3.f);

	UFUNCTION() void HandleDeath();
	void Respawn();

	UPROPERTY(Transient) TObjectPtr<UInputMappingContext> MappingContext;
	UPROPERTY(Transient) TObjectPtr<UInputAction> MoveForwardAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> MoveBackAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> MoveRightAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> MoveLeftAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> LookAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> JumpAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> SprintAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> PrimaryInputAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> EatAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> BuildModeAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> SelectFoundationAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> SelectWallAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> SelectThirdAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> CraftMenuAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> QuickSaveAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> QuickLoadAction;

	TWeakObjectPtr<AHarvestableResource> FocusedResource;
	bool bWantsSprint = false;
	bool bSprintExhausted = false;
	bool bBuildMode = false;
	bool bCraftMenuOpen = false;
	EBuildPieceType SelectedPiece = EBuildPieceType::Foundation;
	float GatherCooldownLeft = 0.f;
	FText StatusMessage;
	float StatusMessageTimeLeft = 0.f;
	FTimerHandle RespawnTimer;
};
