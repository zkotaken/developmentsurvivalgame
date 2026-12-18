// Copyright V Game Development.

#include "SurvivalHUD.h"
#include "SurvivalCharacter.h"
#include "SurvivalStatsComponent.h"
#include "InventoryComponent.h"
#include "HarvestableResource.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"

void ASurvivalHUD::DrawBar(float X, float Y, float Fraction, const FLinearColor& Color, const FString& Label)
{
	const float Width = 220.f;
	const float Height = 16.f;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), X - 2.f, Y - 2.f, Width + 4.f, Height + 4.f);
	DrawRect(Color, X, Y, Width * FMath::Clamp(Fraction, 0.f, 1.f), Height);
	DrawText(Label, FLinearColor::White, X + Width + 10.f, Y, GEngine->GetSmallFont());
}

void ASurvivalHUD::DrawHUD()
{
	Super::DrawHUD();

	const ASurvivalCharacter* Survivor = Cast<ASurvivalCharacter>(GetOwningPawn());
	if (!Survivor || !Canvas)
	{
		return;
	}
	const USurvivalStatsComponent* Stats = Survivor->GetStats();
	const UInventoryComponent* Inventory = Survivor->GetInventory();
	UFont* Font = GEngine->GetSmallFont();
	const float CenterX = Canvas->ClipX * 0.5f;
	const float CenterY = Canvas->ClipY * 0.5f;

	// Stat bars, bottom left.
	float Y = Canvas->ClipY - 110.f;
	DrawBar(30.f, Y, Stats->Health / Stats->MaxHealth, FLinearColor(0.7f, 0.1f, 0.1f), FString::Printf(TEXT("Health %.0f"), Stats->Health));
	DrawBar(30.f, Y += 24.f, Stats->Stamina / Stats->MaxStamina, FLinearColor(0.85f, 0.75f, 0.2f), FString::Printf(TEXT("Stamina %.0f"), Stats->Stamina));
	DrawBar(30.f, Y += 24.f, Stats->Hunger / Stats->MaxHunger, FLinearColor(0.75f, 0.45f, 0.15f), FString::Printf(TEXT("Food %.0f"), Stats->Hunger));
	DrawBar(30.f, Y += 24.f, Stats->Thirst / Stats->MaxThirst, FLinearColor(0.2f, 0.45f, 0.85f), FString::Printf(TEXT("Water %.0f"), Stats->Thirst));

	// Crosshair.
	DrawRect(FLinearColor::White, CenterX - 1.f, CenterY - 1.f, 3.f, 3.f);

	// What the player is looking at.
	if (const AHarvestableResource* Resource = Survivor->GetFocusedResource())
	{
		DrawText(Resource->GetPromptText().ToString(), FLinearColor::White, CenterX + 16.f, CenterY + 10.f, Font, 1.2f);
	}

	// Inventory, top right.
	float InvY = 30.f;
	const float InvX = Canvas->ClipX - 200.f;
	DrawText(TEXT("Inventory"), FLinearColor(0.9f, 0.8f, 0.6f), InvX, InvY, Font, 1.2f);
	if (Inventory->GetStacks().Num() == 0)
	{
		DrawText(TEXT("(empty)"), FLinearColor(0.7f, 0.7f, 0.7f), InvX, InvY += 22.f, Font);
	}
	for (const FItemStack& Stack : Inventory->GetStacks())
	{
		DrawText(FString::Printf(TEXT("%s  x%d"), *Stack.ItemId.ToString(), Stack.Count), FLinearColor::White, InvX, InvY += 20.f, Font);
	}

	// Build mode, top centre.
	if (Survivor->IsInBuildMode())
	{
		const EBuildPieceType Piece = Survivor->GetSelectedPiece();
		const FString PieceName = Piece == EBuildPieceType::Wall ? TEXT("Wall") : TEXT("Foundation");
		DrawText(FString::Printf(TEXT("BUILD MODE  -  %s (%s)"), *PieceName, *Survivor->GetPieceCostText(Piece).ToString()),
			FLinearColor(1.f, 0.85f, 0.4f), CenterX - 180.f, 30.f, Font, 1.3f);
		DrawText(TEXT("Left mouse: place    1: foundation    2: wall    B: exit"), FLinearColor(0.85f, 0.85f, 0.85f), CenterX - 180.f, 56.f, Font);
	}

	// Feedback line.
	if (Survivor->GetStatusMessageTimeLeft() > 0.f)
	{
		DrawText(Survivor->GetStatusMessage().ToString(), FLinearColor(1.f, 0.6f, 0.5f), CenterX - 150.f, CenterY + 80.f, Font, 1.3f);
	}

	// Controls reminder, bottom right.
	DrawText(TEXT("WASD move  Shift sprint  Space jump  E/LMB gather  F eat  B build"),
		FLinearColor(0.7f, 0.7f, 0.7f, 0.8f), Canvas->ClipX - 470.f, Canvas->ClipY - 30.f, Font);
}
