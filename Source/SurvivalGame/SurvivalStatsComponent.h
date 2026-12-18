// Copyright V Game Development.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SurvivalStatsComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnSurvivorDied);

/**
 * Health, stamina, hunger and thirst for any living thing in V.
 * Hunger and thirst drain over time; when either is empty the owner starves and loses health.
 */
UCLASS(ClassGroup = (Survival), meta = (BlueprintSpawnableComponent))
class SURVIVALGAME_API USurvivalStatsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USurvivalStatsComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Survival") void ApplyDamage(float Amount);
	UFUNCTION(BlueprintCallable, Category = "Survival") void Heal(float Amount);
	UFUNCTION(BlueprintCallable, Category = "Survival") void Eat(float Amount);
	UFUNCTION(BlueprintCallable, Category = "Survival") void Drink(float Amount);

	/** Spends stamina if there is enough. Returns false and spends nothing otherwise. */
	UFUNCTION(BlueprintCallable, Category = "Survival") bool TryConsumeStamina(float Amount);

	UFUNCTION(BlueprintPure, Category = "Survival") bool IsDead() const { return bIsDead; }

	/** Sets all four stats at once, clamped to their limits. Used when loading a save. */
	void RestoreState(float InHealth, float InStamina, float InHunger, float InThirst);

	UPROPERTY(BlueprintAssignable, Category = "Survival") FOnSurvivorDied OnDied;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival|Max") float MaxHealth = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival|Max") float MaxStamina = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival|Max") float MaxHunger = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival|Max") float MaxThirst = 100.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Survival|Current") float Health = 100.f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Survival|Current") float Stamina = 100.f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Survival|Current") float Hunger = 100.f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Survival|Current") float Thirst = 100.f;

	/** Points lost per minute. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival|Rates") float HungerDrainPerMinute = 2.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival|Rates") float ThirstDrainPerMinute = 3.f;
	/** Health lost per second while starving or dehydrated. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival|Rates") float StarvationDamagePerSecond = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival|Rates") float StaminaRegenPerSecond = 15.f;
	/** Seconds after spending stamina before it starts to come back. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival|Rates") float StaminaRegenDelay = 1.5f;
	/** Health regained per second while well fed and watered (both above 75%). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival|Rates") float WellFedRegenPerSecond = 0.5f;

private:
	void Die();

	float TimeSinceStaminaUse = 0.f;
	bool bIsDead = false;
};
