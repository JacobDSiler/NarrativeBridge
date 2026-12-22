// Copyright Jacob Siler. All rights reserved.

// SDialogueMenu.cpp

#include "SDialogueMenu.h"
#include "DialogueStyle.h"
#include "DialogueRunnerComponent.h"
#include "NarrativeVariableRegistry.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "UObject/GCObject.h"
#include "Styling/AppStyle.h"
#include "Widgets/SOverlay.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

#define LOCTEXT_NAMESPACE "SDialogueMenu"

SDialogueMenu::~SDialogueMenu()
{
    if (UDialogueRunnerComponent* R = Runner.Get())
    {
        // RemoveAll(this), never Clear(). Clear() wipes every subscriber including
        // the runner's own handlers and any Blueprint the designer bound, which used
        // to silently break the cinematics camera restore among other things.
        R->OnLineNative.RemoveAll(this);
        R->OnChoicesNative.RemoveAll(this);
        R->OnTagNative.RemoveAll(this);
        R->OnConversationFinishedNative.RemoveAll(this);
        Runner.Reset();
    }
}

void SDialogueMenu::AddReferencedObjects(FReferenceCollector& Collector)
{
    Collector.AddReferencedObject(CurrentPortrait);
    Collector.AddReferencedObject(PendingPortraitOverride);
    Collector.AddReferencedObject(StyleKeepAlive);
}

void SDialogueMenu::Clear()
{
    SpeakerText = FText::GetEmpty();
    LineText    = FText::GetEmpty();
    ChoiceTexts.Empty();
    HighlightedChoice = INDEX_NONE;
    RevealedChars = -1.f;
    FullLineLength = 0;

    SetPortraitTexture(nullptr);

    if (ChoicesBoxWidget.IsValid())
    {
        ChoicesBoxWidget->ClearChildren();
    }

    SetMenuVisible(false);
}

// ---------------------------------------------------------------------------
// Style accessors. Every one falls back, so StyleAsset may be null throughout.
// ---------------------------------------------------------------------------

FSlateFontInfo SDialogueMenu::BodyFont() const
{
    const UDialogueStyle* S = Style();
    return S ? S->DefaultFont : FCoreStyle::GetDefaultFontStyle("Regular", 14);
}

FSlateFontInfo SDialogueMenu::NameFont() const
{
    const UDialogueStyle* S = Style();
    return S ? S->SpeakerFont : FCoreStyle::GetDefaultFontStyle("Bold", 16);
}

FSlateFontInfo SDialogueMenu::ChoiceFontInfo() const
{
    const UDialogueStyle* S = Style();
    return S ? S->ChoiceFont : FCoreStyle::GetDefaultFontStyle("Regular", 14);
}

FLinearColor SDialogueMenu::BodyColor() const
{
    const UDialogueStyle* S = Style();
    return S ? S->DefaultTextColor : FLinearColor::White;
}

FLinearColor SDialogueMenu::NameColor() const
{
    const UDialogueStyle* S = Style();
    return S ? S->SpeakerTextColor : FLinearColor(1.f, 0.9f, 0.6f, 1.f);
}

EDialoguePortraitPlacement SDialogueMenu::PortraitPlacement() const
{
    const UDialogueStyle* S = Style();
    return S ? S->PortraitPlacement : EDialoguePortraitPlacement::Left;
}

// Helper: map vertical enum to Slate
EVerticalAlignment SDialogueMenu::GetSlateVAlign(EDialogueBoxPosition Pos)
{
    switch (Pos)
    {
    case EDialogueBoxPosition::Top:    return VAlign_Top;
    case EDialogueBoxPosition::Middle: return VAlign_Center;
    case EDialogueBoxPosition::Bottom: return VAlign_Bottom;
    }
    return VAlign_Bottom;
}

// Helper: map horizontal enum to Slate
EHorizontalAlignment SDialogueMenu::GetSlateHAlign(EDialogueBoxHorizontal Align)
{
    switch (Align)
    {
    case EDialogueBoxHorizontal::Fill:   return HAlign_Fill;
    case EDialogueBoxHorizontal::Left:   return HAlign_Left;
    case EDialogueBoxHorizontal::Center: return HAlign_Center;
    case EDialogueBoxHorizontal::Right:  return HAlign_Right;
    }
    return HAlign_Fill;
}

void SDialogueMenu::Construct(const FArguments& InArgs)
{
    StyleAsset = InArgs._Style;
    // Raw brush pointers into this asset get handed to live widgets in BuildContent,
    // so a hard reference is required for as long as this widget exists.
    StyleKeepAlive = StyleAsset.Get();

    const UDialogueStyle* S = Style();
    EffectiveVPos    = S ? S->DefaultScreenPosition   : EDialogueBoxPosition::Bottom;
    EffectiveHAlign  = S ? S->DefaultHorizontal       : EDialogueBoxHorizontal::Fill;
    EffectiveBgColor = S ? S->DefaultBackgroundColor  : FLinearColor(0.f, 0.f, 0.f, 0.85f);

    ChildSlot
    [
        SAssignNew(RootOverlay, SOverlay)
    ];

    BuildContent();
    RebuildOverlay();

    SpeakerText = FText::GetEmpty();
    LineText    = FText::GetEmpty();
    ChoiceTexts.Empty();
}

void SDialogueMenu::SetStyle(UDialogueStyle* NewStyle)
{
    StyleAsset = NewStyle;
    StyleKeepAlive = NewStyle;

    const UDialogueStyle* S = Style();
    EffectiveVPos    = S ? S->DefaultScreenPosition   : EDialogueBoxPosition::Bottom;
    EffectiveHAlign  = S ? S->DefaultHorizontal       : EDialogueBoxHorizontal::Fill;
    EffectiveBgColor = S ? S->DefaultBackgroundColor  : FLinearColor(0.f, 0.f, 0.f, 0.85f);

    BuildContent();
    RebuildOverlay();

    // BuildContent creates a fresh, empty widget tree, so anything currently on
    // screen has to be re-applied or a mid-conversation style swap would blank the
    // portrait and silently drop the choices the player was looking at.
    SetPortraitTexture(CurrentPortrait);
    if (ChoiceTexts.Num() > 0)
    {
        RebuildChoices();
        if (ChoicesBoxWidget.IsValid()) { ChoicesBoxWidget->SetVisibility(EVisibility::Visible); }
        if (NextButtonWidget.IsValid()) { NextButtonWidget->SetVisibility(EVisibility::Collapsed); }
    }
}

void SDialogueMenu::BuildContent()
{
    const UDialogueStyle* S = Style();

    // Frame. A style with a real nine-slice brush uses it; otherwise fall back to
    // the engine white box tinted with the background colour, which is what the
    // plugin has always drawn.
    const FSlateBrush* FrameBrush =
        (S && S->FrameBrush.GetResourceObject() != nullptr)
            ? &S->FrameBrush
            : FAppStyle::Get().GetBrush("GenericWhiteBox");

    const FMargin ContentPadding = S ? S->ContentPadding : FMargin(16.f, 12.f);
    const FVector2D PortraitSize = S ? S->PortraitSize : FVector2D(128.f, 128.f);
    const float PortraitSpacing  = S ? S->PortraitSpacing : 12.f;
    const bool bShowName         = S ? S->bShowSpeakerName : true;
    const bool bShowNext         = S ? S->bShowNextButton : true;
    const EDialoguePortraitPlacement Placement = PortraitPlacement();

    // ---- Portrait -------------------------------------------------------
    PortraitBrush.SetResourceObject(nullptr);
    // Component-wise on purpose: FSlateBrush::ImageSize has changed between
    // FVector2D and FVector2f across engine versions, and assigning the members
    // avoids depending on which one this engine uses.
    PortraitBrush.ImageSize.X = PortraitSize.X;
    PortraitBrush.ImageSize.Y = PortraitSize.Y;
    PortraitBrush.DrawAs = ESlateBrushDrawType::Image;

    TSharedRef<SWidget> PortraitBlock = SNullWidget::NullWidget;

    // Drop pointers into the previous build first. SetStyle() re-runs this function,
    // and leaving these set would have SetPortraitTexture calling SetVisibility on
    // an orphaned SBox from the old tree.
    PortraitWidget.Reset();
    PortraitSizeBox.Reset();

    if (Placement != EDialoguePortraitPlacement::Hidden)
    {
        TSharedRef<SWidget> PortraitImage =
            SAssignNew(PortraitWidget, SImage).Image(&PortraitBrush);

        // Optional frame behind the portrait.
        if (S && S->PortraitFrameBrush.GetResourceObject() != nullptr)
        {
            PortraitImage =
                SNew(SBorder)
                .BorderImage(&S->PortraitFrameBrush)
                .Padding(FMargin(4.f))
                [
                    PortraitImage
                ];
        }

        PortraitBlock =
            SAssignNew(PortraitSizeBox, SBox)
            .WidthOverride(PortraitSize.X)
            .HeightOverride(PortraitSize.Y)
            .Visibility(EVisibility::Collapsed)   // shown only when a portrait resolves
            [
                PortraitImage
            ];
    }

    // ---- Text column ----------------------------------------------------
    TSharedRef<SVerticalBox> TextColumn = SNew(SVerticalBox);

    if (bShowName)
    {
        TSharedRef<SWidget> NamePlate =
            SAssignNew(SpeakerTextWidget, STextBlock)
            .Text_Lambda([this]() { return SpeakerText; })
            .Font(NameFont())
            .ColorAndOpacity(NameColor());

        if (S && S->SpeakerPlateBrush.GetResourceObject() != nullptr)
        {
            NamePlate =
                SNew(SBorder)
                .BorderImage(&S->SpeakerPlateBrush)
                .Padding(FMargin(8.f, 2.f))
                .HAlign(HAlign_Left)
                [
                    NamePlate
                ];
        }

        TextColumn->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0, 0, 0, 6)
        [
            NamePlate
        ];
    }

    TextColumn->AddSlot().AutoHeight().Padding(0, 0, 0, 8)
    [
        SAssignNew(LineTextWidget, STextBlock)
        .Text_Lambda([this]() { return GetVisibleLineText(); })
        .AutoWrapText(true)
        .Font(BodyFont())
        .ColorAndOpacity(BodyColor())
    ];

    TextColumn->AddSlot().AutoHeight().Padding(0, 0, 0, 8)
    [
        SAssignNew(ChoicesBoxWidget, SVerticalBox)
    ];

    if (bShowNext)
    {
        TextColumn->AddSlot().AutoHeight().HAlign(HAlign_Right)
        [
            SAssignNew(NextButtonWidget, SButton)
            .OnClicked(this, &SDialogueMenu::OnNextClicked)
            [
                SNew(STextBlock)
                .Text(S ? S->NextButtonLabel : LOCTEXT("Next", "Next"))
                .Font(BodyFont())
                .ColorAndOpacity(BodyColor())
            ]
        ];
    }
    else
    {
        NextButtonWidget.Reset();
    }

    // ---- Portrait + text row --------------------------------------------
    TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);

    if (Placement == EDialoguePortraitPlacement::Left)
    {
        Row->AddSlot().AutoWidth().VAlign(VAlign_Top).Padding(0, 0, PortraitSpacing, 0)
            [ PortraitBlock ];
        Row->AddSlot().FillWidth(1.f)[ TextColumn ];
    }
    else if (Placement == EDialoguePortraitPlacement::Right)
    {
        Row->AddSlot().FillWidth(1.f)[ TextColumn ];
        Row->AddSlot().AutoWidth().VAlign(VAlign_Top).Padding(PortraitSpacing, 0, 0, 0)
            [ PortraitBlock ];
    }
    else
    {
        Row->AddSlot().FillWidth(1.f)[ TextColumn ];
    }

    // ---- Frame ----------------------------------------------------------
    TSharedRef<SWidget> Framed =
        SAssignNew(BorderWidget, SBorder)
        .Padding(ContentPadding)
        .BorderImage(FrameBrush)
        .BorderBackgroundColor(EffectiveBgColor)
        [
            Row
        ];

    // Optional fixed size, so the box does not resize between short and long lines.
    const float FixedWidth = S ? S->FixedBoxWidth : 0.f;
    const float MinHeight  = S ? S->MinBoxHeight : 0.f;
    if (FixedWidth > 0.f || MinHeight > 0.f)
    {
        TSharedRef<SBox> Sizer = SNew(SBox)[ Framed ];
        if (FixedWidth > 0.f) { Sizer->SetWidthOverride(FixedWidth); }
        if (MinHeight > 0.f)  { Sizer->SetMinDesiredHeight(MinHeight); }
        Framed = Sizer;
    }

    RootOverlay->ClearChildren();
    BoxedContent = Framed;
}

void SDialogueMenu::RebuildOverlay()
{
    if (!RootOverlay.IsValid() || !BoxedContent.IsValid())
    {
        return;
    }

    const UDialogueStyle* S = Style();
    const FMargin ScreenMargin = S ? S->ScreenMargin : FMargin(48.f, 32.f);

    RootOverlay->ClearChildren();
    RootOverlay->AddSlot()
    .HAlign(GetSlateHAlign(EffectiveHAlign))
    .VAlign(GetSlateVAlign(EffectiveVPos))
    .Padding(ScreenMargin)
    [
        BoxedContent.ToSharedRef()
    ];
}

void SDialogueMenu::SetMenuAnchor(EDialogueBoxPosition NewPosition)
{
    EffectiveVPos = NewPosition;
    RebuildOverlay();
}

void SDialogueMenu::SetMenuHAlign(EDialogueBoxHorizontal NewHAlign)
{
    EffectiveHAlign = NewHAlign;
    RebuildOverlay();
}

void SDialogueMenu::SetBackgroundColor(const FLinearColor& NewColor)
{
    EffectiveBgColor = NewColor;
    if (BorderWidget.IsValid())
    {
        BorderWidget->SetBorderBackgroundColor(EffectiveBgColor);
    }
}

void SDialogueMenu::BindToRunner(UDialogueRunnerComponent* InRunner)
{
    if (UDialogueRunnerComponent* Old = Runner.Get())
    {
        Old->OnLineNative.RemoveAll(this);
        Old->OnChoicesNative.RemoveAll(this);
        Old->OnTagNative.RemoveAll(this);
        Old->OnConversationFinishedNative.RemoveAll(this);
    }

    Runner = InRunner;

    if (UDialogueRunnerComponent* R = Runner.Get())
    {
        R->OnLineNative.AddRaw(this, &SDialogueMenu::HandleOnLine);
        R->OnChoicesNative.AddRaw(this, &SDialogueMenu::HandleOnChoices);
        // Previously never bound, which left HandleOnTag -- and therefore every
        // per-page Position / HAlign / BackgroundColor override -- dead code.
        R->OnTagNative.AddRaw(this, &SDialogueMenu::HandleOnTag);
        R->OnConversationFinishedNative.AddRaw(this, &SDialogueMenu::HandleConversationFinished);
    }
}

void SDialogueMenu::SetMenuVisible(bool bVisible)
{
    SetVisibility(bVisible ? EVisibility::Visible : EVisibility::Collapsed);

    // Take focus so keyboard and gamepad input reaches OnKeyDown. Without this the
    // box is mouse-only, which is the wrong default for an RPG.
    if (bVisible)
    {
        FSlateApplication::Get().SetKeyboardFocus(
            SharedThis(this), EFocusCause::SetDirectly);
    }
}

// ---------------------------------------------------------------------------
// Portrait
// ---------------------------------------------------------------------------

void SDialogueMenu::SetPortraitTexture(UTexture2D* Texture)
{
    // Hard reference: FSlateBrush::ResourceObject is only visited by GC when the
    // brush is owned by a UObject, and this widget is not one.
    CurrentPortrait = Texture;
    PortraitBrush.SetResourceObject(Texture);

    if (PortraitSizeBox.IsValid())
    {
        // A speaker with no portrait is normal, not an error: collapse the slot so
        // the text reflows into the space rather than leaving a hole.
        PortraitSizeBox->SetVisibility(
            Texture ? EVisibility::Visible : EVisibility::Collapsed);
    }
}

// ---------------------------------------------------------------------------
// Typewriter
// ---------------------------------------------------------------------------

FText SDialogueMenu::GetVisibleLineText() const
{
    if (RevealedChars < 0.f)
    {
        return LineText;
    }

    const int32 Count = FMath::Clamp(FMath::FloorToInt(RevealedChars), 0, FullLineLength);
    if (Count >= FullLineLength)
    {
        return LineText;
    }

    return FText::FromString(LineText.ToString().Left(Count));
}

void SDialogueMenu::Tick(const FGeometry& AllottedGeometry,
    const double InCurrentTime, const float InDeltaTime)
{
    SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);

    // RevealedChars < 0 means "not revealing", which is also the state whenever the
    // typewriter is switched off. Nothing to do then.
    if (RevealedChars < 0.f || FullLineLength <= 0)
    {
        return;
    }

    const UDialogueStyle* S = Style();
    if (!S || !S->bUseTypewriter)
    {
        RevealedChars = -1.f;
        return;
    }

    if (RevealedChars >= (float)FullLineLength)
    {
        RevealedChars = -1.f;   // done; show the full text from here on
        return;
    }

    const float Rate = FMath::Max(1.f, S->TypewriterCharsPerSecond);
    RevealedChars = FMath::Min(RevealedChars + Rate * InDeltaTime, (float)FullLineLength);

    // Optional blip, throttled so a fast reveal does not machine-gun the mixer.
    if (!S->TypewriterSound.IsNull())
    {
        const int32 Current = FMath::FloorToInt(RevealedChars);
        const int32 Every = FMath::Max(1, S->TypewriterSoundEveryNChars);
        if (Current - LastBlipCharIndex >= Every)
        {
            LastBlipCharIndex = Current;
            if (USoundBase* Blip = S->TypewriterSound.LoadSynchronous())
            {
                if (UDialogueRunnerComponent* R = Runner.Get())
                {
                    UGameplayStatics::PlaySound2D(R, Blip);
                }
            }
        }
    }
}

bool SDialogueMenu::AdvanceOrCompleteReveal()
{
    // Mid-reveal input completes the line instead of advancing past it. This is
    // what players expect, and it stops a fast tapper skipping unread dialogue.
    if (RevealedChars >= 0.f && RevealedChars < (float)FullLineLength)
    {
        RevealedChars = (float)FullLineLength;
        return true;
    }

    if (Runner.IsValid())
    {
        Runner->Advance();
    }
    return false;
}

// ---------------------------------------------------------------------------
// Input
// ---------------------------------------------------------------------------

FReply SDialogueMenu::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
    const FKey Key = InKeyEvent.GetKey();

    const bool bAccept =
        Key == EKeys::SpaceBar || Key == EKeys::Enter ||
        Key == EKeys::E || Key == EKeys::Virtual_Accept ||
        Key == EKeys::Gamepad_FaceButton_Bottom;

    const bool bUp =
        Key == EKeys::Up || Key == EKeys::W ||
        Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up;

    const bool bDown =
        Key == EKeys::Down || Key == EKeys::S ||
        Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down;

    // ---- Choice navigation ----
    if (ChoiceTexts.Num() > 0)
    {
        if (bUp || bDown)
        {
            const int32 Delta = bDown ? 1 : -1;
            const int32 Count = ChoiceTexts.Num();
            HighlightedChoice = (HighlightedChoice == INDEX_NONE)
                ? (bDown ? 0 : Count - 1)
                : ((HighlightedChoice + Delta + Count) % Count);
            RebuildChoices();
            return FReply::Handled();
        }

        if (bAccept)
        {
            const int32 Index = (HighlightedChoice == INDEX_NONE) ? 0 : HighlightedChoice;
            if (Runner.IsValid() && ChoiceTexts.IsValidIndex(Index))
            {
                Runner->Choose(Index);
            }
            return FReply::Handled();
        }

        return FReply::Unhandled();
    }

    // ---- Line advance ----
    if (bAccept)
    {
        AdvanceOrCompleteReveal();
        return FReply::Handled();
    }

    return FReply::Unhandled();
}

// ---------------------------------------------------------------------------
// Runner events
// ---------------------------------------------------------------------------

void SDialogueMenu::HandleOnLine(const FNB_DialogueLine& Line)
{
    SpeakerText = FText::FromName(Line.Speaker);
    LineText    = Line.Text;

    // Portrait: speaker default, overridden by this line's expression if it has one.
    if (PortraitPlacement() != EDialoguePortraitPlacement::Hidden)
    {
        // A per-page `portrait=` tag wins over the speaker's own set. That is what
        // makes an unregistered speaker -- the voice behind the door -- possible.
        UTexture2D* Resolved = PendingPortraitOverride
            ? PendingPortraitOverride.Get()
            : FNarrativeSpeakerLibrary::ResolvePortrait(Line.Speaker, Line.Expression);

        SetPortraitTexture(Resolved);
        PendingPortraitOverride = nullptr;
    }

    // Typewriter: start a reveal, or show everything at once when it is off.
    const UDialogueStyle* S = Style();
    FullLineLength = LineText.ToString().Len();
    LastBlipCharIndex = 0;
    RevealedChars = (S && S->bUseTypewriter && FullLineLength > 0) ? 0.f : -1.f;

    ChoiceTexts.Empty();
    HighlightedChoice = INDEX_NONE;

    if (NextButtonWidget.IsValid())
    {
        NextButtonWidget->SetVisibility(EVisibility::Visible);
    }
    if (ChoicesBoxWidget.IsValid())
    {
        ChoicesBoxWidget->SetVisibility(EVisibility::Collapsed);
        ChoicesBoxWidget->ClearChildren();
    }
}

void SDialogueMenu::HandleOnChoices(const TArray<FNB_DialogueChoice>& Choices)
{
    if (NextButtonWidget.IsValid())
    {
        NextButtonWidget->SetVisibility(EVisibility::Collapsed);
    }
    if (ChoicesBoxWidget.IsValid())
    {
        ChoicesBoxWidget->SetVisibility(EVisibility::Visible);
    }

    ChoiceTexts.Empty();
    for (const FNB_DialogueChoice& Choice : Choices)
    {
        ChoiceTexts.Add(Choice.Text);
    }

    // Start on the first choice so a gamepad player always has a valid selection.
    HighlightedChoice = ChoiceTexts.Num() > 0 ? 0 : INDEX_NONE;
    RebuildChoices();
}

void SDialogueMenu::RebuildChoices()
{
    if (!ChoicesBoxWidget.IsValid())
    {
        return;
    }

    ChoicesBoxWidget->ClearChildren();

    const UDialogueStyle* S = Style();
    const float Spacing = S ? S->ChoiceSpacing : 4.f;
    const FLinearColor Normal    = S ? S->ChoiceTextColor : FLinearColor(0.85f, 0.85f, 0.85f, 1.f);
    const FLinearColor Highlight = S ? S->ChoiceHighlightColor : FLinearColor(1.f, 0.95f, 0.5f, 1.f);
    const FString CursorPrefix = S ? S->ChoiceCursorPrefix : TEXT("> ");

    for (int32 i = 0; i < ChoiceTexts.Num(); ++i)
    {
        const bool bHighlighted = (i == HighlightedChoice);

        // Pad the non-highlighted rows by the cursor's width so the list does not
        // shift horizontally as the selection moves.
        const FString Label = (bHighlighted ? CursorPrefix : FString::ChrN(CursorPrefix.Len(), TEXT(' ')))
            + ChoiceTexts[i].ToString();

        ChoicesBoxWidget->AddSlot().AutoHeight().Padding(FMargin(0, 0, 0, Spacing))
        [
            SNew(SButton)
            .OnClicked_Lambda([this, i]()
            {
                if (Runner.IsValid())
                {
                    Runner->Choose(i);
                }
                return FReply::Handled();
            })
            .OnHovered_Lambda([this, i]()
            {
                // Keep mouse hover and keyboard cursor in sync so the two input
                // methods never disagree about what is selected.
                //
                // Guarded: RebuildChoices() destroys and recreates these buttons, so
                // an unconditional rebuild would tear down the very button under the
                // cursor, whose replacement immediately fires OnHovered again --
                // rebuilding the list every frame and making clicks land on a
                // different widget than the press did.
                if (HighlightedChoice != i)
                {
                    HighlightedChoice = i;
                    RebuildChoices();
                }
            })
            [
                SNew(STextBlock)
                .Text(FText::FromString(Label))
                .Font(ChoiceFontInfo())
                .ColorAndOpacity(bHighlighted ? Highlight : Normal)
            ]
        ];
    }
}

void SDialogueMenu::HandleOnTag(FName Key, const FString& Value)
{
    // Vertical position override
    if (Key == TEXT("Position"))
    {
        if (Value.Equals(TEXT("Top"),   ESearchCase::IgnoreCase)) SetMenuAnchor(EDialogueBoxPosition::Top);
        if (Value.Equals(TEXT("Middle"),ESearchCase::IgnoreCase)) SetMenuAnchor(EDialogueBoxPosition::Middle);
        if (Value.Equals(TEXT("Bottom"),ESearchCase::IgnoreCase)) SetMenuAnchor(EDialogueBoxPosition::Bottom);
    }
    // Horizontal align override
    else if (Key == TEXT("HAlign"))
    {
        if (Value.Equals(TEXT("Fill"),  ESearchCase::IgnoreCase)) SetMenuHAlign(EDialogueBoxHorizontal::Fill);
        if (Value.Equals(TEXT("Left"),  ESearchCase::IgnoreCase)) SetMenuHAlign(EDialogueBoxHorizontal::Left);
        if (Value.Equals(TEXT("Center"),ESearchCase::IgnoreCase)) SetMenuHAlign(EDialogueBoxHorizontal::Center);
        if (Value.Equals(TEXT("Right"), ESearchCase::IgnoreCase)) SetMenuHAlign(EDialogueBoxHorizontal::Right);
    }
    // Background color override: expects hex "#RRGGBBAA" or "RRGGBBAA"
    else if (Key == TEXT("BackgroundColor"))
    {
        const FString Hex = Value.Replace(TEXT("#"), TEXT("")).Left(8);
        const FColor Col = FColor::FromHex(Hex);
        SetBackgroundColor(Col.ReinterpretAsLinear());
    }
    // Per-page portrait override, independent of the speaker's own set. Useful for
    // "the voice behind the door" style pages with no registered speaker.
    else if (Key == TEXT("portrait"))
    {
        // Stored, not applied. Tags are broadcast BEFORE the line is, so applying
        // this now would just be overwritten by the speaker lookup in HandleOnLine.
        const FSoftObjectPath Path(Value);
        PendingPortraitOverride = Cast<UTexture2D>(Path.TryLoad());
    }
}

FReply SDialogueMenu::OnNextClicked()
{
    AdvanceOrCompleteReveal();
    return FReply::Handled();
}

void SDialogueMenu::HandleConversationFinished(UDialogueRunnerComponent* /*Runner*/)
{
    Clear();
}

#undef LOCTEXT_NAMESPACE
