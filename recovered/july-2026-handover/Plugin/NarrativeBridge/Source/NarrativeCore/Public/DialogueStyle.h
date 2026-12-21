// Copyright Jacob Siler. All rights reserved.

// DialogueStyle.h  (Runtime → NarrativeCore module)
#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "DialogueStyle.generated.h"

UENUM(BlueprintType)
enum class EDialogueBoxPosition : uint8
{
	Top     UMETA(DisplayName="Top"),
	Middle  UMETA(DisplayName="Middle"),
	Bottom  UMETA(DisplayName="Bottom")
};

UENUM(BlueprintType)
enum class EDialogueBoxHorizontal : uint8
{
	Fill    UMETA(DisplayName="Fill Width"),
	Left    UMETA(DisplayName="Left"),
	Center  UMETA(DisplayName="Center"),
	Right   UMETA(DisplayName="Right")
};

/** Where the speaker portrait sits relative to the dialogue text. */
UENUM(BlueprintType)
enum class EDialoguePortraitPlacement : uint8
{
	/** No portrait, even if the speaker has one. */
	Hidden  UMETA(DisplayName="Hidden"),
	/** Portrait to the left of the text block. The usual JRPG / visual-novel layout. */
	Left    UMETA(DisplayName="Left of text"),
	/** Portrait to the right of the text block. */
	Right   UMETA(DisplayName="Right of text")
};


/**
 * Dialogue UI style for the built-in Slate dialogue box.
 *
 * Assign one under Project Settings -> Plugins -> Narrative Bridge, or per-runner on
 * the Dialogue Runner component. Every field has a working default, so an unassigned
 * style renders the same plain box the plugin has always shown.
 *
 * Designed to cover 2D RPG textbox conventions (nine-slice frame, name plate,
 * portrait slot, typewriter reveal) without excluding 3D projects, which use the
 * same conventions more often than not.
 */
UCLASS(BlueprintType)
class NARRATIVECORE_API UDialogueStyle : public UDataAsset
{
	GENERATED_BODY()

public:

	// ============================================================
	// Layout
	// ============================================================

	/** Vertical anchor of the dialogue box on screen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout",
		meta=(ToolTip="Vertical anchor of the dialogue box on screen."))
	EDialogueBoxPosition DefaultScreenPosition = EDialogueBoxPosition::Bottom;

	/** Horizontal alignment of the dialogue box on screen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout",
		meta=(ToolTip="Horizontal alignment of the dialogue box on screen."))
	EDialogueBoxHorizontal DefaultHorizontal = EDialogueBoxHorizontal::Fill;

	/** Space between the screen edge and the box. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout",
		meta=(ToolTip="Space between the screen edge and the dialogue box."))
	FMargin ScreenMargin = FMargin(48.f, 32.f);

	/** Space between the box frame and its contents. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout",
		meta=(ToolTip="Space between the box frame and its contents."))
	FMargin ContentPadding = FMargin(16.f, 12.f);

	/**
	 * Fixed box width in slate units. 0 means size to content / fill.
	 * Pixel-art games usually want a fixed width so the box does not jitter
	 * between short and long lines.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout",
		meta=(ClampMin="0.0", UIMax="2000.0",
			ToolTip="Fixed box width. 0 = size to content. A fixed width stops the box resizing between lines."))
	float FixedBoxWidth = 0.f;

	/** Minimum box height, so short lines do not produce a thin sliver. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout",
		meta=(ClampMin="0.0", UIMax="1000.0",
			ToolTip="Minimum box height. Stops one-word lines rendering as a thin sliver."))
	float MinBoxHeight = 0.f;

	// ============================================================
	// Frame
	// ============================================================

	/**
	 * Frame behind the dialogue box.
	 *
	 * Set Draw As to Box or Border and fill in the Margin to get a nine-slice frame
	 * that stretches without distorting its corners -- the standard way to draw an
	 * RPG textbox. Leave the brush with no texture to fall back to a flat tint using
	 * DefaultBackgroundColor.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Frame",
		meta=(ToolTip="Nine-slice frame for the dialogue box. Set Draw As = Box and fill in Margin for a classic RPG textbox. Leave empty for a flat colour."))
	FSlateBrush FrameBrush;

	/** Tint applied to the frame, or the flat fill colour when no frame texture is set. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Frame",
		meta=(ToolTip="Tint for the frame brush, or the flat fill colour when no frame texture is set."))
	FLinearColor DefaultBackgroundColor = FLinearColor(0.f, 0.f, 0.f, 0.85f);

	// ============================================================
	// Text
	// ============================================================

	/** Font for the dialogue body text. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Text",
		meta=(ToolTip="Font for the dialogue body text."))
	FSlateFontInfo DefaultFont = FCoreStyle::GetDefaultFontStyle("Regular", 14);

	/** Colour for the dialogue body text. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Text",
		meta=(ToolTip="Colour for the dialogue body text."))
	FLinearColor DefaultTextColor = FLinearColor::White;

	// ============================================================
	// Name plate
	// ============================================================

	/** Show the speaker's name above the line. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Name Plate",
		meta=(ToolTip="Show the speaker's name above the line."))
	bool bShowSpeakerName = true;

	/** Font for the speaker name. Defaults larger and bolder than the body text. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Name Plate",
		meta=(EditCondition="bShowSpeakerName", EditConditionHides,
			ToolTip="Font for the speaker name."))
	FSlateFontInfo SpeakerFont = FCoreStyle::GetDefaultFontStyle("Bold", 16);

	/** Colour for the speaker name. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Name Plate",
		meta=(EditCondition="bShowSpeakerName", EditConditionHides,
			ToolTip="Colour for the speaker name."))
	FLinearColor SpeakerTextColor = FLinearColor(1.f, 0.9f, 0.6f, 1.f);

	/**
	 * Optional plate drawn behind the speaker name.
	 * Leave empty for a bare name with no backing.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Name Plate",
		meta=(EditCondition="bShowSpeakerName", EditConditionHides,
			ToolTip="Optional nine-slice plate drawn behind the speaker name."))
	FSlateBrush SpeakerPlateBrush;

	// ============================================================
	// Portrait
	// ============================================================

	/**
	 * Where the speaker portrait sits.
	 *
	 * Portraits come from the speaker's entry in the Variable Registry, with an
	 * optional per-line expression override. Speakers with no portrait simply render
	 * without one, so mixing portrait and portrait-less speakers is fine.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Portrait",
		meta=(ToolTip="Where the speaker portrait sits relative to the text. Portraits are set per-speaker in the Variable Registry."))
	EDialoguePortraitPlacement PortraitPlacement = EDialoguePortraitPlacement::Left;

	/** Displayed size of the portrait, in slate units. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Portrait",
		meta=(EditCondition="PortraitPlacement != EDialoguePortraitPlacement::Hidden", EditConditionHides,
			ClampMin="16.0", UIMax="512.0",
			ToolTip="Displayed size of the portrait, in slate units."))
	FVector2D PortraitSize = FVector2D(128.f, 128.f);

	/** Space between the portrait and the text block. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Portrait",
		meta=(EditCondition="PortraitPlacement != EDialoguePortraitPlacement::Hidden", EditConditionHides,
			ClampMin="0.0", UIMax="128.0",
			ToolTip="Space between the portrait and the text block."))
	float PortraitSpacing = 12.f;

	/**
	 * Optional frame drawn behind the portrait.
	 * Leave empty to draw the portrait with no backing.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Portrait",
		meta=(EditCondition="PortraitPlacement != EDialoguePortraitPlacement::Hidden", EditConditionHides,
			ToolTip="Optional frame drawn behind the portrait."))
	FSlateBrush PortraitFrameBrush;

	// ============================================================
	// Typewriter
	// ============================================================

	/**
	 * Reveal the line one character at a time instead of all at once.
	 *
	 * Off by default so existing projects render exactly as they did before. Pressing
	 * the advance key or clicking while text is still revealing completes the line
	 * immediately rather than skipping it, which is the behaviour players expect.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Typewriter",
		meta=(ToolTip="Reveal the line one character at a time. Advancing mid-reveal completes the line rather than skipping it."))
	bool bUseTypewriter = false;

	/** Characters revealed per second. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Typewriter",
		meta=(EditCondition="bUseTypewriter", EditConditionHides,
			ClampMin="1.0", UIMax="200.0",
			ToolTip="Characters revealed per second."))
	float TypewriterCharsPerSecond = 40.f;

	/** Optional sound played as characters appear. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Typewriter",
		meta=(EditCondition="bUseTypewriter", EditConditionHides,
			ToolTip="Optional blip played as characters appear."))
	TSoftObjectPtr<class USoundBase> TypewriterSound;

	/** Play the typewriter sound at most once every N characters. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Typewriter",
		meta=(EditCondition="bUseTypewriter", EditConditionHides,
			ClampMin="1", UIMax="16",
			ToolTip="Play the typewriter sound at most once every N characters."))
	int32 TypewriterSoundEveryNChars = 3;

	// ============================================================
	// Choices
	// ============================================================

	/** Font for choice buttons. Falls back to the body font when unset. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Choices",
		meta=(ToolTip="Font for choice buttons."))
	FSlateFontInfo ChoiceFont = FCoreStyle::GetDefaultFontStyle("Regular", 14);

	/** Colour for an unselected choice. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Choices",
		meta=(ToolTip="Colour for an unselected choice."))
	FLinearColor ChoiceTextColor = FLinearColor(0.85f, 0.85f, 0.85f, 1.f);

	/** Colour for the choice currently under the keyboard/gamepad cursor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Choices",
		meta=(ToolTip="Colour for the choice currently highlighted by keyboard or gamepad."))
	FLinearColor ChoiceHighlightColor = FLinearColor(1.f, 0.95f, 0.5f, 1.f);

	/**
	 * Prefix drawn before the highlighted choice.
	 * A simple text cursor reads clearly in pixel art where a hover tint may not.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Choices",
		meta=(ToolTip="Prefix drawn before the highlighted choice, e.g. a pointer glyph."))
	FString ChoiceCursorPrefix = TEXT("> ");

	/** Vertical space between choices. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Choices",
		meta=(ClampMin="0.0", UIMax="64.0",
			ToolTip="Vertical space between choices."))
	float ChoiceSpacing = 4.f;

	// ============================================================
	// Advance indicator
	// ============================================================

	/** Show the "Next" control. Turn off for games advanced purely by key press. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Advance",
		meta=(ToolTip="Show the Next control. Turn off for games advanced purely by key press."))
	bool bShowNextButton = true;

	/** Label on the advance control. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Advance",
		meta=(EditCondition="bShowNextButton", EditConditionHides,
			ToolTip="Label on the advance control."))
	FText NextButtonLabel = FText::FromString(TEXT("Next"));
};
