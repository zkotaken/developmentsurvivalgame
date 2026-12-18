// Copyright V Game Development.

#include "SurvivalStatsComponent.h"

USurvivalStatsComponent::USurvivalStatsComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void USurvivalStatsComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (bIsDead)
	{
		return;
	}

	Hunger = FMath::Clamp(Hunger - HungerDrainPerMinute / 60.f * DeltaTime, 0.f, MaxHunger);
	Thirst = FMath::Clamp(Thirst - ThirstDrainPerMinute / 60.f * DeltaTime, 0.f, MaxThirst);

	TimeSinceStaminaUse += DeltaTime;
	if (TimeSinceStaminaUse >= StaminaRegenDelay)
	{
		Stamina = FMath::Min(Stamina + StaminaRegenPerSecond * DeltaTime, MaxStamina);
	}

	if (Hunger <= 0.f || Thirst <= 0.f)
	{
		ApplyDamage(StarvationDamagePerSecond * DeltaTime);
	}
	else if (Hunger > MaxHunger * 0.75f && Thirst > MaxThirst * 0.75f)
	{
		Heal(WellFedRegenPerSecond * DeltaTime);
	}
}

void USurvivalStatsComponent::ApplyDamage(float Amount)
{
	if (bIsDead || Amount <= 0.f)
	{
		return;
	}
	Health = FMath::Max(Health - Amount, 0.f);
	if (Health <= 0.f)
	{
		Die();
	}
}

void USurvivalStatsComponent::Heal(float Amount)
{
	if (!bIsDead && Amount > 0.f)
	{
		Health = FMath::Min(Health + Amount, MaxHealth);
	}
}

void USurvivalStatsComponent::Eat(float Amount)
{
	if (!bIsDead)
	{
		Hunger = FMath::Clamp(Hunger + Amount, 0.f, MaxHunger);
	}
}

void USurvivalStatsComponent::Drink(float Amount)
{
	if (!bIsDead)
	{
		Thirst = FMath::Clamp(Thirst + Amount, 0.f, MaxThirst);
	}
}

bool USurvivalStatsComponent::TryConsumeStamina(float Amount)
{
	if (bIsDead || Stamina < Amount)
	{
		return false;
	}
	Stamina -= Amount;
	TimeSinceStaminaUse = 0.f;
	return true;
}

void USurvivalStatsComponent::RestoreState(float InHealth, float InStamina, float InHunger, float InThirst)
{
	if (bIsDead)
	{
		return;
	}
	// A save never holds a dead survivor, so health is kept above zero.
	Health = FMath::Clamp(InHealth, 1.f, MaxHealth);
	Stamina = FMath::Clamp(InStamina, 0.f, MaxStamina);
	Hunger = FMath::Clamp(InHunger, 0.f, MaxHunger);
	Thirst = FMath::Clamp(InThirst, 0.f, MaxThirst);
}

void USurvivalStatsComponent::Die()
{
	bIsDead = true;
	OnDied.Broadcast();
}
