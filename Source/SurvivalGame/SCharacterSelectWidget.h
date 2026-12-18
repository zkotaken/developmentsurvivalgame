// Copyright V Game Development.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "SurvivalTypes.h"

DECLARE_DELEGATE_OneParam(FOnBodyChosen, ESurvivorBody);

/** Full-screen "choose your survivor" menu shown before the first spawn. */
class SCharacterSelectWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCharacterSelectWidget) {}
		SLATE_EVENT(FOnBodyChosen, OnBodyChosen)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	TSharedRef<SWidget> MakeChoiceButton(ESurvivorBody Body, const FText& Label);
	FReply HandleChoice(ESurvivorBody Body);

	FOnBodyChosen OnBodyChosen;
	bool bChosen = false;
};
