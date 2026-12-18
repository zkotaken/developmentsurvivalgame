// Copyright V Game Development.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "SurvivalTypes.h"

DECLARE_DELEGATE_OneParam(FOnBodyChosen, ESurvivorBody);
DECLARE_DELEGATE(FOnContinueChosen);

/** Full-screen start menu shown before the first spawn: Continue (when there is a save) or a new survivor. */
class SCharacterSelectWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCharacterSelectWidget) : _ShowContinue(false) {}
		SLATE_ARGUMENT(bool, ShowContinue)
		SLATE_EVENT(FOnBodyChosen, OnBodyChosen)
		SLATE_EVENT(FOnContinueChosen, OnContinueChosen)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	TSharedRef<SWidget> MakeChoiceButton(ESurvivorBody Body, const FText& Label);
	FReply HandleChoice(ESurvivorBody Body);
	FReply HandleContinue();

	FOnBodyChosen OnBodyChosen;
	FOnContinueChosen OnContinueChosen;
	bool bChosen = false;
};
