#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "DialogueStyle.h"
#include "DialogueRunnerComponent.h"

class SOverlay;
class SBorder;
class SVerticalBox;

/**
 * Slate widget for in-game dialogue. Supports style overrides via tags.
 */
class NARRATIVECORE_API SDialogueMenu : public SCompoundWidget
{
public:
    // Destructor
    ~SDialogueMenu();
    void Clear();

    SLATE_BEGIN_ARGS(SDialogueMenu) {}
        SLATE_ARGUMENT(TWeakObjectPtr<UDialogueStyle>, Style)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);

    void BindToRunner(UDialogueRunnerComponent* InRunner);
    void SetMenuVisible(bool bVisible);

    /** Change vertical anchor */
    void SetMenuAnchor(EDialogueBoxPosition NewPosition);
    /** Change horizontal alignment */
    void SetMenuHAlign(EDialogueBoxHorizontal NewHAlign);
    /** Change background color */
    void SetBackgroundColor(const FLinearColor& NewColor);

private:
    void BuildContent();
    void RebuildOverlay();
    
    static EVerticalAlignment   GetSlateVAlign(EDialogueBoxPosition);
    static EHorizontalAlignment GetSlateHAlign(EDialogueBoxHorizontal);

    // Event handlers
    void HandleOnLine(const FNB_DialogueLine& Line);
    void HandleOnChoices(const TArray<FNB_DialogueChoice>& Choices);
    void HandleOnTag(FName Key, const FString& Value);
    FReply OnNextClicked();
    void HandleConversationFinished(UDialogueRunnerComponent*);
    void RebuildChoices();

private:
    // Style / layout
    TWeakObjectPtr<UDialogueStyle> StyleAsset;
    EDialogueBoxPosition   EffectiveVPos     = EDialogueBoxPosition::Bottom;
    EDialogueBoxHorizontal EffectiveHAlign   = EDialogueBoxHorizontal::Fill;
    FLinearColor           EffectiveBgColor  = FLinearColor::Black;

    // Slate containers
    TSharedPtr<SOverlay>   RootOverlay;
    TSharedPtr<SBorder>    BorderWidget;
    TSharedPtr<SVerticalBox> ChoicesBoxWidget;

    // Text widgets
    TSharedPtr<STextBlock> SpeakerTextWidget;
    TSharedPtr<STextBlock> LineTextWidget;
    TSharedPtr<SButton>    NextButtonWidget;

    // Cached text and choices
    FText SpeakerText;
    FText LineText;
    TArray<FText> ChoiceTexts;
    
    // Runner ref
    TWeakObjectPtr<UDialogueRunnerComponent> Runner;
};