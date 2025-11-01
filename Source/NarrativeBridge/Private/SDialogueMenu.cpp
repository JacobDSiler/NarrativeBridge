#include "SDialogueMenu.h"
#include "DialogueRunnerComponent.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Engine/Engine.h"

#define LOCTEXT_NAMESPACE "SDialogueMenu"

void SDialogueMenu::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SBorder)
		.Padding(FMargin(12))
		[
			SNew(SVerticalBox)

			// Speaker
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0,0,0,6))
			[
				SAssignNew(SpeakerTextWidget, STextBlock)
				.Text_Lambda([this]() { return SpeakerText; })
				.Font(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 16))
			]

			// Line
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0,0,0,8))
			[
				SAssignNew(LineTextWidget, STextBlock)
				.Text_Lambda([this]() { return LineText; })
				.AutoWrapText(true)
				.Font(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 16))
			]

			// Choices
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0,0,0,8))
			[
				SAssignNew(ChoicesBoxWidget, SVerticalBox)
			]

			// Next
			+ SVerticalBox::Slot().AutoHeight()
			[
				SAssignNew(NextButtonWidget, SButton)
				.OnClicked(this, &SDialogueMenu::OnNextClicked)
				[
					SNew(STextBlock).Text(LOCTEXT("Next", "Next ▸"))
				]
			]
		]
	];

	// initial state
	SpeakerText = FText::GetEmpty();
	LineText = FText::GetEmpty();
	ChoiceTexts.Empty();
}

void SDialogueMenu::BindToRunner(UDialogueRunnerComponent* InRunner)
{
	if (!InRunner)
	{
		UE_LOG(LogTemp, Error, TEXT("SDialogueMenu::BindToRunner called with nullptr Runner"));
		return;
	}

	Runner = InRunner;
	if (!Runner.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("SDialogueMenu::BindToRunner – Runner invalid"));
		return;
	}

	// ✅ Bind to native delegates, not dynamic ones
	Runner->OnLineNative.AddRaw(this, &SDialogueMenu::HandleOnLine);
	Runner->OnChoicesNative.AddRaw(this, &SDialogueMenu::HandleOnChoices);
	Runner->OnTagNative.AddRaw(this, &SDialogueMenu::HandleOnTag);

	UE_LOG(LogTemp, Warning, TEXT("SDialogueMenu bound to runner %s"), *Runner->GetName());
}

void SDialogueMenu::SetMenuVisible(bool bVisible)
{
	SetVisibility(bVisible ? EVisibility::Visible : EVisibility::Collapsed);
}

void SDialogueMenu::HandleOnLine(const FNB_DialogueLine& Line)
{
	SpeakerText = FText::FromString(Line.Speaker.ToString());
	LineText = Line.Text;

	// On a line → show Next, hide choices
	if (NextButtonWidget.IsValid()) NextButtonWidget->SetVisibility(EVisibility::Visible);
	if (ChoicesBoxWidget.IsValid())
	{
		ChoiceTexts.Empty();
		ChoicesBoxWidget->ClearChildren();
		ChoicesBoxWidget->SetVisibility(EVisibility::Collapsed);
	}
}

void SDialogueMenu::HandleOnChoices(const TArray<FNB_DialogueChoice>& Choices)
{
	ChoiceTexts.Empty();
	for (const auto& C : Choices)
	{
		ChoiceTexts.Add(C.Text);
	}

	// Show choices, hide Next
	if (NextButtonWidget.IsValid()) NextButtonWidget->SetVisibility(EVisibility::Collapsed);
	RebuildChoices();
}

void SDialogueMenu::HandleOnTag(FName Key, const FString& Value)
{
	// For now, just log—extend to camera/music/sfx hooks as needed
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Cyan,
			FString::Printf(TEXT("[Tag] %s : %s"), *Key.ToString(), *Value));
	}
}

void SDialogueMenu::RebuildChoices()
{
	if (!ChoicesBoxWidget.IsValid()) return;
	ChoicesBoxWidget->ClearChildren();
	ChoicesBoxWidget->SetVisibility(EVisibility::Visible);

	for (int32 Index = 0; Index < ChoiceTexts.Num(); ++Index)
	{
		const FText& Choice = ChoiceTexts[Index];
		ChoicesBoxWidget->AddSlot().AutoHeight().Padding(FMargin(0,0,0,4))
		[
			SNew(SButton)
			.OnClicked_Lambda([this, Index]()
			{
				if (Runner.IsValid())
				{
					Runner->Choose(Index);
				}
				return FReply::Handled();
			})
			[
				SNew(STextBlock).Text(Choice)
			]
		];
	}
}

FReply SDialogueMenu::OnNextClicked()
{
	if (Runner.IsValid())
	{
		Runner->Advance();
	}
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
