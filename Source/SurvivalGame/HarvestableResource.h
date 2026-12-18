// Copyright V Game Development.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HarvestableResource.generated.h"

class UStaticMeshComponent;
class ASurvivalCharacter;

UENUM(BlueprintType)
enum class EResourceType : uint8
{
	Tree,
	Rock,
	BerryBush,
	Water
};

/** What happened when the player tried to gather from a node. */
UENUM(BlueprintType)
enum class EHarvestResult : uint8
{
	Gathered,
	Drank,
	TooTired,
	InventoryFull,
	NotThirsty,
	Unavailable
};

/**
 * Something in the world the player can gather from: trees give wood, rocks give stone,
 * bushes give berries, water lets you drink. Depleted nodes hide and regrow after a delay.
 * Placeholder shapes for now; real meshes come with the art pass.
 */
UCLASS()
class SURVIVALGAME_API AHarvestableResource : public AActor
{
	GENERATED_BODY()

public:
	AHarvestableResource();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Called when the player hits or uses this node. Costs nothing unless something was gathered. */
	EHarvestResult Harvest(ASurvivalCharacter* Harvester);

	UFUNCTION(BlueprintPure, Category = "Resource") FText GetPromptText() const;
	UFUNCTION(BlueprintPure, Category = "Resource") bool IsDepleted() const { return bDepleted; }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource") EResourceType ResourceType = EResourceType::Tree;
	/** Hits before the node is used up. Ignored for water. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource", meta = (ClampMin = 1)) int32 MaxHits = 5;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource", meta = (ClampMin = 1)) int32 YieldPerHit = 2;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource", meta = (ClampMin = 0)) float RespawnSeconds = 120.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource") float StaminaCostPerHit = 8.f;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Resource") TObjectPtr<UStaticMeshComponent> Mesh;
	/** Second part for trees (the canopy). */
	UPROPERTY(VisibleAnywhere, Category = "Resource") TObjectPtr<UStaticMeshComponent> Crown;

private:
	FName GetItemId() const;
	void SetDepleted(bool bNewDepleted);
	void Respawn();
	void ApplyLook();

	int32 HitsRemaining = 0;
	bool bDepleted = false;
	FTimerHandle RespawnTimer;
};
