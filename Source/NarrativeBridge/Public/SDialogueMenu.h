#pragma once
#include "CoreMinimal.h"
#include "Dialogue.h"
#include "Runtime/Core/Public/Containers/Array.h"
#include "Runtime/Core/Public/Internationalization/Text.h"
#include "Runtime/Core/Public/UObject/WeakObjectPtrTemplates.h"
#include "Runtime/SlateCore/Public/Widgets/DeclarativeSyntaxSupport.h"
#include "Runtime/SlateCore/Public/Widgets/SCompoundWidget.h"
#include "Runtime/TraceLog/standalone_prologue.h"
#include "Widgets/SCompoundWidget.h"

class UDialogueRunnerComponent;

/** Simple runtime Slate dialogue panel */
class NARRATIVEBRIDGE_API SDialogueMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SDialogueMenu) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Bind to a runner: hooks delegates and initializes UI */
	void BindToRunner(UDialogueRunnerComponent* InRunner);

	/** Show/Hide */
	void SetMenuVisible(bool bVisible);

private:
	// UI helpers
	void RebuildChoices();
	FReply OnNextClicked();

	// Runner event handlers
	void HandleOnLine(const struct FNB_DialogueLine& Line);
	void HandleOnChoices(const TArray<struct FNB_DialogueChoice>& Choices);
	void HandleOnTag(FName Key, const FString& Value);

private:
	// Weak ref to the runner we listen to
	TWeakObjectPtr<UDialogueRunnerComponent> Runner;

	// Cached state for UI
	FText SpeakerText;
	FText LineText;
	TArray<FText> ChoiceTexts;

	// Slate widgets we update
	TSharedPtr<class STextBlock> SpeakerTextWidget;
	TSharedPtr<class STextBlock> LineTextWidget;
	TSharedPtr<class SVerticalBox> ChoicesBoxWidget;
	TSharedPtr<class SButton> NextButtonWidget;
};
