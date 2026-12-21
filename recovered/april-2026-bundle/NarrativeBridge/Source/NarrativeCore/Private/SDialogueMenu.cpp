// SDialogueMenu.cpp

#include "SDialogueMenu.h"
#include "DialogueStyle.h"
#include "DialogueRunnerComponent.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Engine/Engine.h"

#define LOCTEXT_NAMESPACE "SDialogueMenu"

SDialogueMenu::~SDialogueMenu()
{
    if (UDialogueRunnerComponent* R = Runner.Get())
    {
        R->OnLineNative.RemoveAll(this);
        R->OnChoicesNative.RemoveAll(this);
        R->OnConversationStarted.Clear();
        R->OnConversationFinished.Clear();
        Runner.Reset();
    }
}

void SDialogueMenu::Clear()
{
    SpeakerText = FText::GetEmpty();
    LineText    = FText::GetEmpty();
    ChoiceTexts.Empty();

    if (ChoicesBoxWidget.IsValid())
        ChoicesBoxWidget->ClearChildren();

    SetMenuVisible(false);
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

    // Defaults from style
    EffectiveVPos   = StyleAsset.IsValid() ? StyleAsset->DefaultScreenPosition : EDialogueBoxPosition::Bottom;
    EffectiveHAlign = StyleAsset.IsValid() ? StyleAsset->DefaultHorizontal     : EDialogueBoxHorizontal::Fill;
    EffectiveBgColor= StyleAsset.IsValid() ? StyleAsset->DefaultBackgroundColor: FLinearColor(0,0,0,0.5f);

    // Root overlay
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

void SDialogueMenu::BuildContent()
{
    // Build and cache the Border+VBox once
    RootOverlay->ClearChildren();

    // Use the engine’s built‐in white box as the “brush” to tint
    const FSlateBrush* WhiteBrush = FAppStyle::Get().GetBrush("GenericWhiteBox");

    SAssignNew(BorderWidget, SBorder)
        .Padding(FMargin(12))
        .BorderImage(WhiteBrush)                                       // <<< ensure brush
        .BorderBackgroundColor(EffectiveBgColor)                       // <<< tinted
    [
        SNew(SVerticalBox)

        // Speaker
        + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,6)
        [
            SAssignNew(SpeakerTextWidget, STextBlock)
            .Text_Lambda([this]() { return SpeakerText; })
            .Font(StyleAsset.IsValid() ? StyleAsset->DefaultFont : FCoreStyle::GetDefaultFontStyle("Regular",16))
            .ColorAndOpacity(StyleAsset.IsValid() ? StyleAsset->DefaultTextColor : FLinearColor::White)
        ]

        // Line
        + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,8)
        [
            SAssignNew(LineTextWidget, STextBlock)
            .Text_Lambda([this]() { return LineText; })
            .AutoWrapText(true)
            .Font(StyleAsset.IsValid() ? StyleAsset->DefaultFont : FCoreStyle::GetDefaultFontStyle("Regular",14))
            .ColorAndOpacity(StyleAsset.IsValid() ? StyleAsset->DefaultTextColor : FLinearColor::White)
        ]

        // Choices container
        + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,8)
        [
            SAssignNew(ChoicesBoxWidget, SVerticalBox)
        ]

        // Next button
        + SVerticalBox::Slot().AutoHeight()
        [
            SAssignNew(NextButtonWidget, SButton)
            .OnClicked(this, &SDialogueMenu::OnNextClicked)
            [
                SNew(STextBlock)
                .Text(LOCTEXT("Next","Next ▸"))
                .Font(StyleAsset.IsValid() ? StyleAsset->DefaultFont : FCoreStyle::GetDefaultFontStyle("Regular",14))
                .ColorAndOpacity(StyleAsset.IsValid() ? StyleAsset->DefaultTextColor : FLinearColor::White)
            ]
        ]
    ];
}

void SDialogueMenu::RebuildOverlay()
{
    if (!RootOverlay.IsValid() || !BorderWidget.IsValid())
        return;

    RootOverlay->ClearChildren();
    RootOverlay->AddSlot()
    .HAlign(GetSlateHAlign(EffectiveHAlign))
    .VAlign(GetSlateVAlign(EffectiveVPos))
    [
        BorderWidget.ToSharedRef()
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
        BorderWidget->SetBorderBackgroundColor(EffectiveBgColor);
}

void SDialogueMenu::BindToRunner(UDialogueRunnerComponent* InRunner)
{
    if (Runner.IsValid())
    {
        if (UDialogueRunnerComponent* Old = Runner.Get())
        {
            Old->OnLineNative.RemoveAll(this);
            Old->OnChoicesNative.RemoveAll(this);
            Old->OnConversationFinishedNative.RemoveAll(this);
            
        }
    }

    Runner = InRunner;

    if (UDialogueRunnerComponent* R = Runner.Get())
    {
        R->OnLineNative.AddRaw(this, &SDialogueMenu::HandleOnLine);
        R->OnChoicesNative.AddRaw(this, &SDialogueMenu::HandleOnChoices);
        R->OnConversationFinishedNative.AddRaw(this, &SDialogueMenu::HandleConversationFinished); // ✅ new
    }
}


void SDialogueMenu::SetMenuVisible(bool bVisible)
{
    SetVisibility(bVisible ? EVisibility::Visible : EVisibility::Collapsed);
}

void SDialogueMenu::HandleOnLine(const FNB_DialogueLine& Line)
{
    SpeakerText = FText::FromName(Line.Speaker);
    LineText    = Line.Text;

    NextButtonWidget->SetVisibility(EVisibility::Visible);
    ChoicesBoxWidget->SetVisibility(EVisibility::Collapsed);
    ChoicesBoxWidget->ClearChildren();
}

void SDialogueMenu::HandleOnChoices(const TArray<FNB_DialogueChoice>& Choices)
{
    NextButtonWidget->SetVisibility(EVisibility::Collapsed);
    ChoicesBoxWidget->SetVisibility(EVisibility::Visible);
    ChoicesBoxWidget->ClearChildren();

    ChoiceTexts.Empty();
    for (int32 i=0; i<Choices.Num(); ++i)
    {
        const FText& Txt = Choices[i].Text;
        ChoiceTexts.Add(Txt);
        ChoicesBoxWidget->AddSlot().AutoHeight().Padding(FMargin(0,0,0,4))
        [
            SNew(SButton)
            .OnClicked_Lambda([this,i]()
            {
                if (Runner.IsValid())
                    Runner->Choose(i);
                return FReply::Handled();
            })
            [
                SNew(STextBlock)
                .Text(Txt)
                .Font(StyleAsset.IsValid() ? StyleAsset->DefaultFont : FCoreStyle::GetDefaultFontStyle("Regular",14))
                .ColorAndOpacity(StyleAsset.IsValid() ? StyleAsset->DefaultTextColor : FLinearColor::White)
            ]
        ];
    }
}

void SDialogueMenu::HandleOnTag(FName Key, const FString& Value)
{
    // Vertical position override
    if (Key == TEXT("Position"))
    {
        if (Value.Equals(TEXT("Top"),   ESearchCase::IgnoreCase))    SetMenuAnchor(EDialogueBoxPosition::Top);
        if (Value.Equals(TEXT("Middle"),ESearchCase::IgnoreCase))    SetMenuAnchor(EDialogueBoxPosition::Middle);
        if (Value.Equals(TEXT("Bottom"),ESearchCase::IgnoreCase))    SetMenuAnchor(EDialogueBoxPosition::Bottom);
    }
    // Horizontal align override
    else if (Key == TEXT("HAlign"))
    {
        if (Value.Equals(TEXT("Fill"),  ESearchCase::IgnoreCase))    SetMenuHAlign(EDialogueBoxHorizontal::Fill);
        if (Value.Equals(TEXT("Left"),  ESearchCase::IgnoreCase))    SetMenuHAlign(EDialogueBoxHorizontal::Left);
        if (Value.Equals(TEXT("Center"),ESearchCase::IgnoreCase))    SetMenuHAlign(EDialogueBoxHorizontal::Center);
        if (Value.Equals(TEXT("Right"), ESearchCase::IgnoreCase))    SetMenuHAlign(EDialogueBoxHorizontal::Right);
    }
    // Background color override: expects hex string "#RRGGBBAA" or "RRGGBBAA"
    else if (Key == TEXT("BackgroundColor"))
    {
        FString Hex = Value.Replace(TEXT("#"), TEXT("")).Left(8);
        FColor Col = FColor::FromHex(Hex);
        SetBackgroundColor(Col.ReinterpretAsLinear());
    }
}

FReply SDialogueMenu::OnNextClicked()
{
    if (Runner.IsValid())
    {
        Runner->Advance();

        if (!Runner->IsActive())   // add a tiny helper bool getter on runner
            UE_LOG(LogTemp, Error, TEXT("Runner Inactive!"));
            //SetMenuVisible(false);
    }
    return FReply::Handled();
}

void SDialogueMenu::HandleConversationFinished(UDialogueRunnerComponent* /*Runner*/)
{
    // Hide and reset the menu when any conversation ends
    Clear();   // uses your existing Clear() helper, or:
    // SetMenuVisible(false);
    // SpeakerText = FText::GetEmpty();
    // LineText = FText::GetEmpty();
    // ChoicesBoxWidget->ClearChildren();
}

#undef LOCTEXT_NAMESPACE