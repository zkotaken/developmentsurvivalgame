// Copyright V Game Development.

#include "SCharacterSelectWidget.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "V"

void SCharacterSelectWidget::Construct(const FArguments& InArgs)
{
	OnBodyChosen = InArgs._OnBodyChosen;
	OnContinueChosen = InArgs._OnContinueChosen;
	const bool bShowContinue = InArgs._ShowContinue;

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(FLinearColor(0.02f, 0.02f, 0.025f, 0.92f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 8.f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("GameTitle", "V"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 96))
				.ColorAndOpacity(FLinearColor(0.85f, 0.72f, 0.45f))
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 40.f)
			[
				SNew(SBox)
				.Visibility(bShowContinue ? EVisibility::Visible : EVisibility::Collapsed)
				.WidthOverride(568.f)
				.HeightOverride(90.f)
				[
					SNew(SButton)
					.HAlign(HAlign_Center)
					.VAlign(VAlign_Center)
					.OnClicked(this, &SCharacterSelectWidget::HandleContinue)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("Continue", "Continue"))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 30))
					]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 48.f)
			[
				SNew(STextBlock)
				.Text(bShowContinue ? LOCTEXT("NewSurvivor", "Or start again as a new survivor") : LOCTEXT("ChooseSurvivor", "Choose your survivor"))
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 28))
				.ColorAndOpacity(FLinearColor(0.85f, 0.85f, 0.85f))
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(24.f, 0.f)
				[
					MakeChoiceButton(ESurvivorBody::Male, LOCTEXT("Male", "Male"))
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(24.f, 0.f)
				[
					MakeChoiceButton(ESurvivorBody::Female, LOCTEXT("Female", "Female"))
				]
			]
		]
	];
}

TSharedRef<SWidget> SCharacterSelectWidget::MakeChoiceButton(ESurvivorBody Body, const FText& Label)
{
	return SNew(SBox)
		.WidthOverride(260.f)
		.HeightOverride(90.f)
		[
			SNew(SButton)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			.OnClicked(this, &SCharacterSelectWidget::HandleChoice, Body)
			[
				SNew(STextBlock)
				.Text(Label)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 30))
			]
		];
}

FReply SCharacterSelectWidget::HandleChoice(ESurvivorBody Body)
{
	// Guard against a double click spawning twice.
	if (!bChosen)
	{
		bChosen = true;
		OnBodyChosen.ExecuteIfBound(Body);
	}
	return FReply::Handled();
}

FReply SCharacterSelectWidget::HandleContinue()
{
	if (!bChosen)
	{
		bChosen = true;
		OnContinueChosen.ExecuteIfBound();
	}
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
