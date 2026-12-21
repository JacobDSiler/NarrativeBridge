// Copyright Jacob Siler. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Styling/SlateBrush.h"
#include "DialogueStyle.h"
#include "DialogueRunnerComponent.h"

class UTexture2D;

class SOverlay;
class SBorder;
class SVerticalBox;
class SImage;
class STextBlock;
class SButton;

/**
 * Slate widget for in-game dialogue.
 *
 * Style comes from a UDialogueStyle asset when one is assigned (project settings or
 * per-runner); every field falls back to a sane default, so an unstyled project
 * renders the same plain box it always has.
 *
 * Supports speaker portraits, optional typewriter reveal, keyboard/gamepad
 * navigation, and per-page style overrides via dialogue tags.
 */
class NARRATIVECORE_API SDialogueMenu : public SCompoundWidget, public FGCObject
{
public:
    // ---- FGCObject --------------------------------------------------------
    //
    // This widget holds UObject pointers that nothing else keeps alive: the
    // portrait texture is loaded from a soft pointer, and the style asset is
    // referenced only weakly while raw FSlateBrush pointers INTO it are handed to
    // live SBorder/SImage widgets. In the editor RF_Standalone hides this; in a
    // packaged build those flags are dropped and the objects are collected out from
    // under the widget. Rooting them here is what makes portraits and styles safe
    // in a shipped game.
    virtual void AddReferencedObjects(FReferenceCollector& Collector) override;
    virtual FString GetReferencerName() const override { return TEXT("SDialogueMenu"); }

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

    /** Swap the style asset at runtime and rebuild. Safe to pass null. */
    void SetStyle(UDialogueStyle* NewStyle);

    // ---- SWidget ----------------------------------------------------------

    /** Drives the typewriter reveal. */
    virtual void Tick(const FGeometry& AllottedGeometry,
        const double InCurrentTime, const float InDeltaTime) override;

    /** Keyboard / gamepad advance and choice navigation. */
    virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

    /** Required for OnKeyDown to ever fire. */
    virtual bool SupportsKeyboardFocus() const override { return true; }

private:
    void BuildContent();
    void RebuildOverlay();
    void RebuildChoices();

    static EVerticalAlignment   GetSlateVAlign(EDialogueBoxPosition);
    static EHorizontalAlignment GetSlateHAlign(EDialogueBoxHorizontal);

    // ---- Style accessors, each with a fallback so StyleAsset may be null ----
    const UDialogueStyle* Style() const { return StyleAsset.Get(); }
    FSlateFontInfo   BodyFont() const;
    FSlateFontInfo   NameFont() const;
    FSlateFontInfo   ChoiceFontInfo() const;
    FLinearColor     BodyColor() const;
    FLinearColor     NameColor() const;
    EDialoguePortraitPlacement PortraitPlacement() const;

    // ---- Event handlers ---------------------------------------------------
    void HandleOnLine(const FNB_DialogueLine& Line);
    void HandleOnChoices(const TArray<FNB_DialogueChoice>& Choices);
    void HandleOnTag(FName Key, const FString& Value);
    FReply OnNextClicked();
    void HandleConversationFinished(UDialogueRunnerComponent*);

    /**
     * Advance, or complete the current typewriter reveal first.
     *
     * Players expect a mid-reveal press to finish the line rather than skip it, so
     * this returns true when it consumed the input to complete text.
     */
    bool AdvanceOrCompleteReveal();

    /** Point the portrait brush at this texture, or hide the portrait if null. */
    void SetPortraitTexture(UTexture2D* Texture);

    /** Fully revealed text vs. the substring currently shown. */
    FText GetVisibleLineText() const;

private:
    // Style / layout
    TWeakObjectPtr<UDialogueStyle> StyleAsset;
    EDialogueBoxPosition   EffectiveVPos     = EDialogueBoxPosition::Bottom;
    EDialogueBoxHorizontal EffectiveHAlign   = EDialogueBoxHorizontal::Fill;
    FLinearColor           EffectiveBgColor  = FLinearColor(0.f, 0.f, 0.f, 0.85f);

    // Slate containers
    TSharedPtr<SOverlay>     RootOverlay;
    TSharedPtr<SBorder>      BorderWidget;
    TSharedPtr<SVerticalBox> ChoicesBoxWidget;

    /**
     * The framed box, held separately from BorderWidget because an optional size
     * override wraps the border in an SBox. RebuildOverlay places this, so it must
     * be whichever of the two is outermost.
     */
    TSharedPtr<SWidget>      BoxedContent;

    // Text / image widgets
    TSharedPtr<STextBlock> SpeakerTextWidget;
    TSharedPtr<STextBlock> LineTextWidget;
    TSharedPtr<SButton>    NextButtonWidget;
    TSharedPtr<SImage>     PortraitWidget;
    TSharedPtr<class SBox> PortraitSizeBox;

    /** Brush the portrait image draws. Its resource object is swapped per line. */
    FSlateBrush PortraitBrush;

    /** Hard reference to the current portrait, kept alive via AddReferencedObjects. */
    TObjectPtr<UTexture2D> CurrentPortrait = nullptr;

    /**
     * Portrait set by a per-page `portrait=` tag, applied on the next line.
     *
     * Tags are broadcast before the line is, so applying the override immediately
     * would just be overwritten by the speaker lookup in HandleOnLine.
     */
    TObjectPtr<UTexture2D> PendingPortraitOverride = nullptr;

    /**
     * Hard reference to the style asset.
     *
     * StyleAsset is weak, but BuildContent hands raw FSlateBrush pointers into this
     * asset to live widgets, so it must not be collected while they exist.
     */
    TObjectPtr<UDialogueStyle> StyleKeepAlive = nullptr;

    // Cached text and choices
    FText SpeakerText;
    FText LineText;
    TArray<FText> ChoiceTexts;

    // ---- Typewriter state ----
    /** Characters of LineText currently revealed. Negative means "reveal all". */
    float RevealedChars = -1.f;
    /** Character count of the fully revealed line, cached to avoid re-measuring. */
    int32 FullLineLength = 0;
    /** Last index at which the typewriter blip played, for the every-N-chars rule. */
    int32 LastBlipCharIndex = 0;

    // ---- Choice navigation ----
    /** Index highlighted by keyboard/gamepad. INDEX_NONE when choices are not showing. */
    int32 HighlightedChoice = INDEX_NONE;

    // Runner ref
    TWeakObjectPtr<UDialogueRunnerComponent> Runner;
};
