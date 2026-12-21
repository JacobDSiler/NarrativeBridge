#include "SConversationCrafterWidget.h"
#include "NarrativeGameContext.h"
#include "ConversationAssetEditor.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SWrapBox.h"

// ── Style helpers ─────────────────────────────────────────────────────────────

static TSharedRef<SWidget> NB_Label(const FString& Txt, bool bBold = false)
{
	return SNew(STextBlock)
		.Text(FText::FromString(Txt))
		.Font(bBold
			? FAppStyle::Get().GetFontStyle("DetailsView.CategoryFontStyle")
			: FAppStyle::Get().GetFontStyle("SmallFont"));
}

static TSharedRef<SWidget> NB_SectionHeader(const FString& Txt)
{
	return SNew(SBorder)
		.BorderBackgroundColor(FLinearColor(0.1f, 0.1f, 0.1f, 0.8f))
		.Padding(FMargin(8.f, 4.f))
		[
			SNew(STextBlock)
			.Text(FText::FromString(Txt))
			.Font(FAppStyle::Get().GetFontStyle("DetailsView.CategoryFontStyle"))
		];
}

// ============================================================================
// Construct
// ============================================================================
void SConversationCrafterWidget::Construct(const FArguments& InArgs)
{
	EditorPtr = InArgs._Editor;

	// Init operator options
	for (const FString& Op : { FString("=="), FString("!="), FString(">"),
		FString("<"), FString(">="), FString("<=") })
		OperatorOptions.Add(MakeShared<FString>(Op));

	ChildSlot
	[
		SNew(SSplitter)
		.Orientation(Orient_Horizontal)

		// ── Left panel: page list ─────────────────────────────────────────────
		+ SSplitter::Slot()
		.Value(0.28f)
		[
			BuildLeftPanel()
		]

		// ── Right panel: page detail ──────────────────────────────────────────
		+ SSplitter::Slot()
		.Value(0.72f)
		[
			BuildRightPanel()
		]
	];
}

// ============================================================================
// Left Panel
// ============================================================================
TSharedRef<SWidget> SConversationCrafterWidget::BuildLeftPanel()
{
	return SNew(SVerticalBox)

		// Search
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(4.f)
		[
			SNew(SSearchBox)
			.HintText(FText::FromString("Search pages..."))
		]

		// Page list
		+ SVerticalBox::Slot()
		.FillHeight(1.f)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()
			[
				SAssignNew(PageListBox, SVerticalBox)
			]
		]

		// Add page button
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(4.f)
		[
			SNew(SButton)
			.Text(FText::FromString("+ Add Page"))
			.ButtonStyle(FAppStyle::Get(), "FlatButton.Success")
			.HAlign(HAlign_Center)
			.OnClicked_Lambda([this]() -> FReply
			{
				OnAddPage();
				return FReply::Handled();
			})
		];
}

TSharedRef<SWidget> SConversationCrafterWidget::BuildPageListItem(
	const FNB_DialoguePage& Page, int32 Index)
{
	const bool bSelected = (Index == SelectedPageIndex);
	const bool bHasRequire = Page.Tags.Contains("require");
	const bool bIsTerminal = Page.Choices.Num() == 0;

	// Colour indicator
	FLinearColor DotColor = FLinearColor(0.4f, 0.4f, 0.4f); // grey = terminal
	if (bHasRequire)  DotColor = FLinearColor(0.2f, 0.8f, 0.3f); // green = entry
	if (!bIsTerminal && !bHasRequire) DotColor = FLinearColor(0.3f, 0.6f, 1.f); // blue = mid

	const FString Preview = Page.Lines.Num() > 0
		? Page.Lines[0].Text.ToString().Left(40)
		: TEXT("(no lines)");

	return SNew(SBorder)
		.BorderBackgroundColor(bSelected
			? FLinearColor(0.2f, 0.4f, 0.8f, 0.4f)
			: FLinearColor(0.f, 0.f, 0.f, 0.f))
		.Padding(FMargin(4.f, 3.f))
		[
			SNew(SButton)
			.ButtonStyle(FAppStyle::Get(), "SimpleButton")
			.OnClicked_Lambda([this, Index]() -> FReply
			{
				OnSelectPage(Index);
				return FReply::Handled();
			})
			[
				SNew(SHorizontalBox)

				// Colour dot
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(0.f, 0.f, 6.f, 0.f)
				[
					SNew(SBox).WidthOverride(8.f).HeightOverride(8.f)
					[
						SNew(SBorder)
						.BorderBackgroundColor(DotColor)
					]
				]

				// Page ID + preview
				+ SHorizontalBox::Slot()
				.FillWidth(1.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Text(FText::FromName(Page.PageId))
						.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
						.ColorAndOpacity(FSlateColor(
							bSelected ? FLinearColor::White : FLinearColor(0.8f,0.8f,0.8f)))
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Text(FText::FromString(Preview))
						.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
						.ColorAndOpacity(FSlateColor(FLinearColor(0.5f,0.5f,0.5f)))
					]
				]

				// Delete
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(SButton)
					.ButtonStyle(FAppStyle::Get(), "SimpleButton")
					.OnClicked_Lambda([this, Index]() -> FReply
					{
						OnDeletePage(Index);
						return FReply::Handled();
					})
					[
						SNew(SImage)
						.Image(FAppStyle::Get().GetBrush("Icons.Delete"))
						.ColorAndOpacity(FSlateColor(FLinearColor(0.7f,0.3f,0.3f)))
					]
				]
			]
		];
}

// ============================================================================
// Right Panel
// ============================================================================
TSharedRef<SWidget> SConversationCrafterWidget::BuildRightPanel()
{
	return SNew(SScrollBox)
		+ SScrollBox::Slot()
		[
			SAssignNew(RightPanelBox, SVerticalBox)
		];
}

void SConversationCrafterWidget::RebuildRightPanel()
{
	if (!RightPanelBox.IsValid()) return;
	RightPanelBox->ClearChildren();

	auto Editor = EditorPtr.Pin();
	if (!Editor) return;
	UConversationMock* Conv = Editor->GetConversation();
	if (!Conv || !Conv->Pages.IsValidIndex(SelectedPageIndex))
	{
		RightPanelBox->AddSlot().AutoHeight().Padding(16.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(
				"No page selected. Add a page or select one from the list."))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.5f,0.5f,0.5f)))
		];
		return;
	}

	FNB_DialoguePage& Page = Conv->Pages[SelectedPageIndex];

	// Page header
	RightPanelBox->AddSlot().AutoHeight()
	[ BuildPageHeader(Page) ];

	RightPanelBox->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
	[ NB_SectionHeader("Lines") ];

	RightPanelBox->AddSlot().AutoHeight()
	[ BuildLinesSection(Page) ];

	RightPanelBox->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
	[ NB_SectionHeader("Choices") ];

	RightPanelBox->AddSlot().AutoHeight()
	[ BuildChoicesSection(Page) ];
}

// ============================================================================
// Page Header
// ============================================================================
TSharedRef<SWidget> SConversationCrafterWidget::BuildPageHeader(FNB_DialoguePage& Page)
{
	return SNew(SBorder)
		.Padding(FMargin(8.f))
		.BorderBackgroundColor(FLinearColor(0.08f, 0.08f, 0.08f, 1.f))
		[
			SNew(SVerticalBox)

			// Page ID row
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f,0.f,8.f,0.f)
				[ NB_Label("Page ID", true) ]
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(SEditableTextBox)
					.Text(FText::FromName(Page.PageId))
					.HintText(FText::FromString("UniquePageId"))
					.OnTextCommitted_Lambda([this](const FText& T, ETextCommit::Type)
					{
						auto Ed = EditorPtr.Pin();
						if (!Ed) return;
						UConversationMock* C = Ed->GetConversation();
						if (C && C->Pages.IsValidIndex(SelectedPageIndex))
						{
							C->Pages[SelectedPageIndex].PageId = FName(*T.ToString());
							NotifyModified();
							RefreshFromAsset();
						}
					})
				]
			]

			// Page require condition
			+ SVerticalBox::Slot().AutoHeight()
			[
				BuildConditionBuilder(Page.Tags, FString::Printf(TEXT("page_%d_require"),
					SelectedPageIndex))
			]
		];
}

// ============================================================================
// Lines Section
// ============================================================================
TSharedRef<SWidget> SConversationCrafterWidget::BuildLinesSection(FNB_DialoguePage& Page)
{
	TSharedRef<SVerticalBox> VBox = SNew(SVerticalBox);

	for (int32 i = 0; i < Page.Lines.Num(); i++)
		VBox->AddSlot().AutoHeight().Padding(4.f, 2.f)
		[ BuildLineEntry(Page, i) ];

	VBox->AddSlot().AutoHeight().Padding(8.f, 4.f)
	[
		SNew(SButton)
		.Text(FText::FromString("+ Add Line"))
		.ButtonStyle(FAppStyle::Get(), "SimpleButton")
		.OnClicked_Lambda([this]() -> FReply
		{
			auto Ed = EditorPtr.Pin();
			if (Ed)
			{
				UConversationMock* C = Ed->GetConversation();
				if (C && C->Pages.IsValidIndex(SelectedPageIndex))
					OnAddLine(C->Pages[SelectedPageIndex]);
			}
			return FReply::Handled();
		})
	];

	return VBox;
}

TSharedRef<SWidget> SConversationCrafterWidget::BuildLineEntry(
	FNB_DialoguePage& Page, int32 LineIndex)
{
	FNB_DialogueLine& Line = Page.Lines[LineIndex];

	// Build speaker options from NVR + Game Context — rebuilt each row
	// Using a shared ptr so Slate keeps the array alive for the combo lifetime
	TSharedPtr<TArray<TSharedPtr<FString>>> SpeakerOpts =
		MakeShared<TArray<TSharedPtr<FString>>>();
	SpeakerOpts->Add(MakeShared<FString>(TEXT("Player")));
	for (const FName& N : GetAllSpeakerNames())
		if (!SpeakerOpts->ContainsByPredicate([&](const TSharedPtr<FString>& S)
			{ return S.IsValid() && *S == N.ToString(); }))
			SpeakerOpts->Add(MakeShared<FString>(N.ToString()));

	return SNew(SBorder)
		.BorderBackgroundColor(FLinearColor(0.06f, 0.06f, 0.06f, 1.f))
		.Padding(FMargin(8.f, 6.f))
		[
			SNew(SVerticalBox)

			// Speaker + delete row
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f,0.f,6.f,0.f)
				[ NB_Label("Speaker") ]
				+ SHorizontalBox::Slot().FillWidth(0.4f)
				[
					SNew(SVerticalBox)
					// Dropdown picker from registered speakers + game context characters
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SComboBox<TSharedPtr<FString>>)
						.OptionsSource(SpeakerOpts.Get())
						.OnGenerateWidget_Lambda([](TSharedPtr<FString> S) -> TSharedRef<SWidget>
						{
							return SNew(STextBlock)
								.Text(FText::FromString(S.IsValid() ? *S : TEXT("")))
								.Font(FAppStyle::Get().GetFontStyle("SmallFont"));
						})
						.OnSelectionChanged_Lambda([this, &Page, LineIndex](
							TSharedPtr<FString> Val, ESelectInfo::Type Type)
						{
							// Only apply on direct user selection, not programmatic
							if (Type == ESelectInfo::Direct) return;
							if (!Val || Val->IsEmpty()) return;
							auto Ed = EditorPtr.Pin();
							if (!Ed) return;
							UConversationMock* C = Ed->GetConversation();
							if (C && C->Pages.IsValidIndex(SelectedPageIndex)
								&& C->Pages[SelectedPageIndex].Lines.IsValidIndex(LineIndex))
							{
								C->Pages[SelectedPageIndex].Lines[LineIndex].Speaker =
									FName(**Val);
								NotifyModified();
								RebuildRightPanel();
							}
						})
						[
							SNew(STextBlock)
							.Text(FText::FromName(Line.Speaker.IsNone()
								? FName("Select speaker...") : Line.Speaker))
							.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
						]
					]
					// Free-type override field
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)
					[
						SNew(SEditableTextBox)
						.Text(FText::FromName(Line.Speaker))
						.HintText(FText::FromString("Or type custom name..."))
						.OnTextCommitted_Lambda([this, &Page, LineIndex](
							const FText& T, ETextCommit::Type)
						{
							auto Ed = EditorPtr.Pin();
							if (!Ed) return;
							UConversationMock* C = Ed->GetConversation();
							if (C && C->Pages.IsValidIndex(SelectedPageIndex)
								&& C->Pages[SelectedPageIndex].Lines.IsValidIndex(LineIndex))
							{
								C->Pages[SelectedPageIndex].Lines[LineIndex].Speaker =
									FName(*T.ToString());
								NotifyModified();
								RebuildRightPanel();
							}
						})
					]
				]
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[ SNew(SSpacer) ]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SButton)
					.ButtonStyle(FAppStyle::Get(), "SimpleButton")
					.ToolTipText(FText::FromString("Delete line"))
					.OnClicked_Lambda([this, &Page, LineIndex]() -> FReply
					{
						auto Ed = EditorPtr.Pin();
						if (Ed)
						{
							UConversationMock* C = Ed->GetConversation();
							if (C && C->Pages.IsValidIndex(SelectedPageIndex))
								OnDeleteLine(C->Pages[SelectedPageIndex], LineIndex);
						}
						return FReply::Handled();
					})
					[
						SNew(SImage)
						.Image(FAppStyle::Get().GetBrush("Icons.Delete"))
						.ColorAndOpacity(FSlateColor(FLinearColor(0.7f,0.3f,0.3f)))
					]
				]
			]

			// Dialogue text
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SMultiLineEditableTextBox)
				.Text(Line.Text)
				.HintText(FText::FromString("What the speaker says..."))
				.AutoWrapText(true)
				.OnTextCommitted_Lambda([this, &Page, LineIndex](
					const FText& T, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed) return;
					UConversationMock* C = Ed->GetConversation();
					if (C && C->Pages.IsValidIndex(SelectedPageIndex)
						&& C->Pages[SelectedPageIndex].Lines.IsValidIndex(LineIndex))
					{
						C->Pages[SelectedPageIndex].Lines[LineIndex].Text = T;
						NotifyModified();
					}
				})
			]
		];
}

// ============================================================================
// Choices Section
// ============================================================================
TSharedRef<SWidget> SConversationCrafterWidget::BuildChoicesSection(FNB_DialoguePage& Page)
{
	TSharedRef<SVerticalBox> VBox = SNew(SVerticalBox);

	for (int32 i = 0; i < Page.Choices.Num(); i++)
		VBox->AddSlot().AutoHeight().Padding(4.f, 2.f)
		[ BuildChoiceEntry(Page, i) ];

	VBox->AddSlot().AutoHeight().Padding(8.f, 4.f)
	[
		SNew(SButton)
		.Text(FText::FromString("+ Add Choice"))
		.ButtonStyle(FAppStyle::Get(), "SimpleButton")
		.OnClicked_Lambda([this]() -> FReply
		{
			auto Ed = EditorPtr.Pin();
			if (Ed)
			{
				UConversationMock* C = Ed->GetConversation();
				if (C && C->Pages.IsValidIndex(SelectedPageIndex))
					OnAddChoice(C->Pages[SelectedPageIndex]);
			}
			return FReply::Handled();
		})
	];

	return VBox;
}

TSharedRef<SWidget> SConversationCrafterWidget::BuildChoiceEntry(
	FNB_DialoguePage& Page, int32 ChoiceIndex)
{
	FNB_DialogueChoice& Choice = Page.Choices[ChoiceIndex];

	return SNew(SBorder)
		.BorderBackgroundColor(FLinearColor(0.06f, 0.08f, 0.06f, 1.f))
		.Padding(FMargin(8.f, 6.f))
		[
			SNew(SVerticalBox)

			// Choice text + delete
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(SEditableTextBox)
					.Text(Choice.Text)
					.HintText(FText::FromString("What the player says..."))
					.OnTextCommitted_Lambda([this, &Page, ChoiceIndex](
						const FText& T, ETextCommit::Type)
					{
						auto Ed = EditorPtr.Pin();
						if (!Ed) return;
						UConversationMock* C = Ed->GetConversation();
						if (C && C->Pages.IsValidIndex(SelectedPageIndex)
							&& C->Pages[SelectedPageIndex].Choices.IsValidIndex(ChoiceIndex))
						{
							C->Pages[SelectedPageIndex].Choices[ChoiceIndex].Text = T;
							NotifyModified();
						}
					})
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(4.f, 0.f)
				[
					SNew(SButton)
					.ButtonStyle(FAppStyle::Get(), "SimpleButton")
					.ToolTipText(FText::FromString("Delete choice"))
					.OnClicked_Lambda([this, &Page, ChoiceIndex]() -> FReply
					{
						auto Ed = EditorPtr.Pin();
						if (Ed)
						{
							UConversationMock* C = Ed->GetConversation();
							if (C && C->Pages.IsValidIndex(SelectedPageIndex))
								OnDeleteChoice(C->Pages[SelectedPageIndex], ChoiceIndex);
						}
						return FReply::Handled();
					})
					[
						SNew(SImage)
						.Image(FAppStyle::Get().GetBrush("Icons.Delete"))
						.ColorAndOpacity(FSlateColor(FLinearColor(0.7f,0.3f,0.3f)))
					]
				]
			]

			// Condition (require)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f)
			[
				BuildConditionBuilder(Choice.Tags,
					FString::Printf(TEXT("choice_%d_%d_require"),
						SelectedPageIndex, ChoiceIndex))
			]

			// Action pills
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)
			[
				BuildActionPills(Choice.Tags,
					FString::Printf(TEXT("page_%d_choice_%d"),
						SelectedPageIndex, ChoiceIndex))
			]
		];
}

// ============================================================================
// Condition Builder
// ============================================================================
TSharedRef<SWidget> SConversationCrafterWidget::BuildConditionBuilder(
	TMap<FName, FString>& Tags, const FString& FieldId)
{
	const FString CurrentExpr = Tags.Contains("require")
		? Tags["require"] : TEXT("");

	const bool bRaw = bRawModeByField.FindOrAdd(FieldId, false);

	TSharedRef<SHorizontalBox> Header = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f,0.f,6.f,0.f)
		[ NB_Label("Condition") ]
		+ SHorizontalBox::Slot().FillWidth(1.f)
		[ SNew(SSpacer) ]
		// Raw/builder toggle
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SButton)
			.Text(FText::FromString(bRaw ? "Use Builder" : "Raw"))
			.ButtonStyle(FAppStyle::Get(), "SimpleButton")
			.ToolTipText(FText::FromString(
				bRaw ? "Switch to dropdown condition builder"
				     : "Switch to raw expression editor"))
			.OnClicked_Lambda([this, FieldId]() -> FReply
			{
				bRawModeByField[FieldId] = !bRawModeByField[FieldId];
				RebuildRightPanel();
				return FReply::Handled();
			})
		];

	TSharedRef<SVerticalBox> VBox = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[ Header ];

	if (bRaw)
	{
		// Raw text field
		VBox->AddSlot().AutoHeight().Padding(0.f, 2.f)
		[
			SNew(SEditableTextBox)
			.Text(FText::FromString(CurrentExpr))
			.HintText(FText::FromString(
				"e.g. QuestState_FindRing==Started && HasRing==true"))
			.OnTextCommitted_Lambda([this, &Tags](const FText& T, ETextCommit::Type)
			{
				if (T.IsEmpty())
					Tags.Remove("require");
				else
					Tags.FindOrAdd("require") = T.ToString();
				NotifyModified();
			})
		];
	}
	else
	{
		// Dropdown builder — parse current expression into terms
		TArray<FConditionTerm> Terms = ParseCondition(CurrentExpr);
		if (Terms.Num() == 0)
			Terms.Add(FConditionTerm()); // One empty term to start

		const TArray<FName> VarNames = GetAllVariableNames();
		TSharedPtr<TArray<TSharedPtr<FString>>> VarOptions =
			MakeShared<TArray<TSharedPtr<FString>>>();
		VarOptions->Add(MakeShared<FString>("(none)"));
		for (const FName& N : VarNames)
			VarOptions->Add(MakeShared<FString>(N.ToString()));
		// Also add QuestState_ options
		for (const FName& Q : GetAllQuestIds())
			VarOptions->Add(MakeShared<FString>(
				FString::Printf(TEXT("QuestState_%s"), *Q.ToString())));

		for (int32 ti = 0; ti < Terms.Num(); ti++)
		{
			const FConditionTerm& Term = Terms[ti];
			const int32 TermIdx = ti;

			TSharedRef<SHorizontalBox> TermRow = SNew(SHorizontalBox);

			// OR / AND connector label (not first term)
			if (ti > 0)
			{
				TermRow->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(4.f, 0.f)
				[
					SNew(STextBlock)
					.Text(FText::FromString(Term.bIsOr ? "OR" : "AND"))
					.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
					.ColorAndOpacity(FSlateColor(FLinearColor(0.6f,0.6f,0.6f)))
				];
			}

			// Variable picker
			TermRow->AddSlot().FillWidth(0.4f).Padding(2.f, 0.f)
			[
				SNew(SComboBox<TSharedPtr<FString>>)
				.OptionsSource(VarOptions.Get())
				.OnGenerateWidget_Lambda([](TSharedPtr<FString> S)
				{
					return SNew(STextBlock)
						.Text(FText::FromString(*S))
						.Font(FAppStyle::Get().GetFontStyle("SmallFont"));
				})
				.OnSelectionChanged_Lambda([this, &Tags, Terms, TermIdx](
					TSharedPtr<FString> Val, ESelectInfo::Type) mutable
				{
					if (!Val) return;
					TArray<FConditionTerm> T = Terms;
					T[TermIdx].Variable = (*Val == "(none)") ? TEXT("") : *Val;
					const FString NewExpr = SerializeCondition(T);
					if (NewExpr.IsEmpty()) Tags.Remove("require");
					else Tags.FindOrAdd("require") = NewExpr;
					NotifyModified();
					RebuildRightPanel();
				})
				[
					SNew(STextBlock)
					.Text(FText::FromString(Term.Variable.IsEmpty()
						? "(none)" : Term.Variable))
					.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
				]
			];

			// Operator
			TermRow->AddSlot().FillWidth(0.18f).Padding(2.f, 0.f)
			[
				SNew(SComboBox<TSharedPtr<FString>>)
				.OptionsSource(&OperatorOptions)
				.OnGenerateWidget_Lambda([](TSharedPtr<FString> S)
				{
					return SNew(STextBlock)
						.Text(FText::FromString(*S))
						.Font(FAppStyle::Get().GetFontStyle("SmallFont"));
				})
				.OnSelectionChanged_Lambda([this, &Tags, Terms, TermIdx](
					TSharedPtr<FString> Val, ESelectInfo::Type) mutable
				{
					if (!Val) return;
					TArray<FConditionTerm> T = Terms;
					T[TermIdx].Operator = *Val;
					Tags.FindOrAdd("require") = SerializeCondition(T);
					NotifyModified();
				})
				[
					SNew(STextBlock)
					.Text(FText::FromString(Term.Operator))
					.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
				]
			];

			// Value
			TermRow->AddSlot().FillWidth(0.3f).Padding(2.f, 0.f)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromString(Term.Value))
				.HintText(FText::FromString("value"))
				.OnTextCommitted_Lambda([this, &Tags, Terms, TermIdx](
					const FText& T, ETextCommit::Type) mutable
				{
					TArray<FConditionTerm> Ts = Terms;
					Ts[TermIdx].Value = T.ToString();
					Tags.FindOrAdd("require") = SerializeCondition(Ts);
					NotifyModified();
				})
			];

			// Remove term
			TermRow->AddSlot().AutoWidth().Padding(2.f, 0.f)
			[
				SNew(SButton)
				.ButtonStyle(FAppStyle::Get(), "SimpleButton")
				.OnClicked_Lambda([this, &Tags, Terms, TermIdx]() -> FReply
				{
					TArray<FConditionTerm> T = Terms;
					T.RemoveAt(TermIdx);
					const FString NewExpr = SerializeCondition(T);
					if (NewExpr.IsEmpty()) Tags.Remove("require");
					else Tags.FindOrAdd("require") = NewExpr;
					NotifyModified();
					RebuildRightPanel();
					return FReply::Handled();
				})
				[
					SNew(STextBlock)
					.Text(FText::FromString("x"))
					.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
				]
			];

			VBox->AddSlot().AutoHeight().Padding(0.f, 1.f)[ TermRow ];
		}

		// + AND / + OR buttons
		VBox->AddSlot().AutoHeight().Padding(0.f, 4.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 4.f, 0.f)
			[
				SNew(SButton)
				.Text(FText::FromString("+ AND"))
				.ButtonStyle(FAppStyle::Get(), "SimpleButton")
				.OnClicked_Lambda([this, &Tags, Terms]() -> FReply
				{
					TArray<FConditionTerm> T = Terms;
					FConditionTerm New; New.bIsOr = false;
					T.Add(New);
					Tags.FindOrAdd("require") = SerializeCondition(T);
					NotifyModified();
					RebuildRightPanel();
					return FReply::Handled();
				})
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton)
				.Text(FText::FromString("+ OR"))
				.ButtonStyle(FAppStyle::Get(), "SimpleButton")
				.OnClicked_Lambda([this, &Tags, Terms]() -> FReply
				{
					TArray<FConditionTerm> T = Terms;
					FConditionTerm New; New.bIsOr = true;
					T.Add(New);
					Tags.FindOrAdd("require") = SerializeCondition(T);
					NotifyModified();
					RebuildRightPanel();
					return FReply::Handled();
				})
			]
		];
	}

	return VBox;
}

// ============================================================================
// Action Pills
// ============================================================================
TSharedRef<SWidget> SConversationCrafterWidget::BuildActionPills(
	TMap<FName, FString>& Tags, const FString& GotoContext)
{
	TSharedRef<SWrapBox> Pills = SNew(SWrapBox).UseAllottedSize(true);

	// Helper to add a pill
	auto AddPill = [&](const FString& Label, FLinearColor Color,
		TFunction<void()> OnClick)
	{
		Pills->AddSlot().Padding(2.f)
		[
			SNew(SButton)
			.Text(FText::FromString(Label))
			.ButtonStyle(FAppStyle::Get(), "SimpleButton")
			.OnClicked_Lambda([OnClick]() -> FReply { OnClick(); return FReply::Handled(); })
		];
	};

	// Go To
	const FString CurrentGoto = Tags.Contains("goto") ? *Tags.Find("goto") : TEXT("");
	const TArray<FString> PageIds = GetAllPageIds();
	TSharedPtr<TArray<TSharedPtr<FString>>> PageOpts =
		MakeShared<TArray<TSharedPtr<FString>>>();
	for (const FString& P : PageIds)
		PageOpts->Add(MakeShared<FString>(P));

	Pills->AddSlot().Padding(2.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(FText::FromString("Go To:"))
			.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).Padding(4.f, 0.f)
		[
			SNew(SComboBox<TSharedPtr<FString>>)
			.OptionsSource(PageOpts.Get())
			.OnGenerateWidget_Lambda([](TSharedPtr<FString> S)
			{
				return SNew(STextBlock)
					.Text(FText::FromString(*S))
					.Font(FAppStyle::Get().GetFontStyle("SmallFont"));
			})
			.OnSelectionChanged_Lambda([this, &Tags](
				TSharedPtr<FString> Val, ESelectInfo::Type)
			{
				if (!Val || Val->IsEmpty()) Tags.Remove("goto");
				else Tags.FindOrAdd("goto") = *Val;
				NotifyModified();
			})
			[
				SNew(STextBlock)
				.Text(FText::FromString(CurrentGoto.IsEmpty() ? "(none)" : CurrentGoto))
				.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
			]
		]
	];

	// Set Variable pill
	AddPill("Set Variable", FLinearColor(0.2f,0.5f,0.9f), [this, &Tags]()
	{
		// Simple inline: add a set tag with placeholder
		Tags.FindOrAdd("set") = TEXT("VarName=value");
		NotifyModified();
		RebuildRightPanel();
	});

	// Set Default pill
	AddPill("Set Default", FLinearColor(0.3f,0.6f,0.7f), [this, &Tags]()
	{
		Tags.FindOrAdd("setdefault") = TEXT("VarName=value");
		NotifyModified();
		RebuildRightPanel();
	});

	// Start Quest pill
	const TArray<FName> Quests = GetAllQuestIds();
	if (Quests.Num() > 0)
	{
		AddPill("Start Quest", FLinearColor(0.2f,0.7f,0.3f), [this, &Tags, Quests]()
		{
			Tags.FindOrAdd("QuestStart") = Quests[0].ToString();
			NotifyModified();
			RebuildRightPanel();
		});
		AddPill("Complete Quest", FLinearColor(0.3f,0.8f,0.5f), [this, &Tags, Quests]()
		{
			Tags.FindOrAdd("QuestComplete") = Quests[0].ToString();
			NotifyModified();
			RebuildRightPanel();
		});
	}

	// Fire Event pill
	AddPill("Fire Event", FLinearColor(0.8f,0.5f,0.2f), [this, &Tags]()
	{
		Tags.FindOrAdd("event") = TEXT("EventName");
		NotifyModified();
		RebuildRightPanel();
	});

	// Show existing non-system tags as editable pills
	for (auto& KVP : Tags)
	{
		const FName& Key = KVP.Key;
		if (Key == "require" || Key == "goto") continue;

		Pills->AddSlot().Padding(2.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromName(Key))
				.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.7f,0.7f,0.7f)))
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(2.f,0.f)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromString(KVP.Value))
				.MinDesiredWidth(80.f)
				.OnTextCommitted_Lambda([this, &Tags, Key](
					const FText& T, ETextCommit::Type)
				{
					Tags.FindOrAdd(Key) = T.ToString();
					NotifyModified();
				})
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton)
				.ButtonStyle(FAppStyle::Get(), "SimpleButton")
				.OnClicked_Lambda([this, &Tags, Key]() -> FReply
				{
					Tags.Remove(Key);
					NotifyModified();
					RebuildRightPanel();
					return FReply::Handled();
				})
				[
					SNew(STextBlock)
					.Text(FText::FromString("x"))
					.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
				]
			]
		];
	}

	return Pills;
}

// ============================================================================
// Condition parsing / serialization
// ============================================================================
TArray<SConversationCrafterWidget::FConditionTerm>
SConversationCrafterWidget::ParseCondition(const FString& Expr) const
{
	TArray<FConditionTerm> Terms;
	if (Expr.IsEmpty()) return Terms;

	// Split on || first, then && within each block
	TArray<FString> OrBlocks;
	Expr.ParseIntoArray(OrBlocks, TEXT("||"), true);

	for (int32 bi = 0; bi < OrBlocks.Num(); bi++)
	{
		TArray<FString> AndTerms;
		OrBlocks[bi].ParseIntoArray(AndTerms, TEXT("&&"), true);
		for (int32 ai = 0; ai < AndTerms.Num(); ai++)
		{
			FString Term = AndTerms[ai].TrimStartAndEnd();
			FConditionTerm CT;
			CT.bIsOr = (bi > 0 && ai == 0);

			// Find operator
			const TArray<FString> Operators = {
                TEXT(">="), TEXT("<="), TEXT("=="),
                TEXT("!="), TEXT(">"), TEXT("<")};
            for (const FString& Op : Operators)
			{
				FString L, R;
				if (Term.Split(Op, &L, &R))
				{
					CT.Variable = L.TrimStartAndEnd();
					CT.Operator = Op;
					CT.Value    = R.TrimStartAndEnd();
					break;
				}
			}
			if (CT.Variable.IsEmpty()) CT.Variable = Term;
			Terms.Add(CT);
		}
	}
	return Terms;
}

FString SConversationCrafterWidget::SerializeCondition(
	const TArray<FConditionTerm>& Terms) const
{
	FString Result;
	for (int32 i = 0; i < Terms.Num(); i++)
	{
		const FConditionTerm& T = Terms[i];
		if (T.Variable.IsEmpty()) continue;
		if (!Result.IsEmpty())
			Result += T.bIsOr ? TEXT(" || ") : TEXT(" && ");
		Result += T.Variable + T.Operator + T.Value;
	}
	return Result;
}

// ============================================================================
// Registry helpers
// ============================================================================
TArray<UNarrativeVariableRegistry*>
SConversationCrafterWidget::GetAllRegistries() const
{
	TArray<UNarrativeVariableRegistry*> Result;
	FAssetRegistryModule& AR =
		FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	FARFilter Filter;
	Filter.ClassPaths.Add(
		UNarrativeVariableRegistry::StaticClass()->GetClassPathName());
	Filter.bRecursivePaths = true;
	Filter.PackagePaths.Add("/Game");
	TArray<FAssetData> Assets;
	AR.Get().GetAssets(Filter, Assets);
	for (const FAssetData& A : Assets)
		if (UNarrativeVariableRegistry* R =
			Cast<UNarrativeVariableRegistry>(A.GetAsset()))
			Result.Add(R);
	return Result;
}

TArray<FName> SConversationCrafterWidget::GetAllVariableNames() const
{
	TArray<FName> Names;
	for (UNarrativeVariableRegistry* R : GetAllRegistries())
		for (const FNB_VariableEntry& E : R->Variables)
			if (E.IsValid()) Names.AddUnique(E.Name);
	return Names;
}

TArray<FName> SConversationCrafterWidget::GetAllQuestIds() const
{
	TArray<FName> Ids;
	for (UNarrativeVariableRegistry* R : GetAllRegistries())
		for (const FNB_QuestEntry& E : R->Quests)
			if (E.IsValid()) Ids.AddUnique(E.QuestId);
	return Ids;
}

TArray<FName> SConversationCrafterWidget::GetAllSpeakerNames() const
{
	TArray<FName> Names;

	// From NVR speaker registries
	for (UNarrativeVariableRegistry* R : GetAllRegistries())
		for (const FNB_SpeakerEntry& E : R->Speakers)
			if (E.IsValid()) Names.AddUnique(E.Name);

	// From Game Context character list
	FAssetRegistryModule& AR =
		FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	FARFilter Filter;
	Filter.ClassPaths.Add(
		UNarrativeGameContext::StaticClass()->GetClassPathName());
	Filter.bRecursivePaths = true;
	Filter.PackagePaths.Add("/Game");
	TArray<FAssetData> CtxAssets;
	AR.Get().GetAssets(Filter, CtxAssets);
	for (const FAssetData& A : CtxAssets)
		if (UNarrativeGameContext* Ctx =
			Cast<UNarrativeGameContext>(A.GetAsset()))
			for (const FName& N : Ctx->GetAllCharacterNames())
				Names.AddUnique(N);

	return Names;
}

TArray<FString> SConversationCrafterWidget::GetAllPageIds() const
{
	TArray<FString> Ids;
	auto Ed = EditorPtr.Pin();
	if (!Ed) return Ids;
	UConversationMock* C = Ed->GetConversation();
	if (!C) return Ids;
	for (const FNB_DialoguePage& P : C->Pages)
		Ids.Add(P.PageId.ToString());
	return Ids;
}

void SConversationCrafterWidget::PromptAddToRegistry(
	const FString& VarName, ENB_VarType SuggestedType)
{
	// For now log — full modal dialog will be added in validation pass
	UE_LOG(LogTemp, Warning,
		TEXT("[NarrativeBridge] Variable '%s' not registered. Consider adding to a registry."),
		*VarName);
}

// ============================================================================
// Actions
// ============================================================================
void SConversationCrafterWidget::OnAddPage()
{
	auto Ed = EditorPtr.Pin();
	if (!Ed) return;
	UConversationMock* C = Ed->GetConversation();
	if (!C) return;

	FNB_DialoguePage New;
	New.PageId = FName(*FString::Printf(TEXT("Page_%d"), C->Pages.Num()));
	C->Pages.Add(New);
	SelectedPageIndex = C->Pages.Num() - 1;
	NotifyModified();
	RefreshFromAsset();
}

void SConversationCrafterWidget::OnDeletePage(int32 Index)
{
	auto Ed = EditorPtr.Pin();
	if (!Ed) return;
	UConversationMock* C = Ed->GetConversation();
	if (!C || !C->Pages.IsValidIndex(Index)) return;

	C->Pages.RemoveAt(Index);
	SelectedPageIndex = FMath::Clamp(SelectedPageIndex, 0, C->Pages.Num() - 1);
	NotifyModified();
	RefreshFromAsset();
}

void SConversationCrafterWidget::OnSelectPage(int32 Index)
{
	SelectedPageIndex = Index;
	RebuildRightPanel();

	// Rebuild list to update selection highlight
	if (PageListBox.IsValid())
	{
		auto Ed = EditorPtr.Pin();
		if (!Ed) return;
		UConversationMock* C = Ed->GetConversation();
		if (!C) return;
		PageListBox->ClearChildren();
		for (int32 i = 0; i < C->Pages.Num(); i++)
			PageListBox->AddSlot().AutoHeight()
			[ BuildPageListItem(C->Pages[i], i) ];
	}
}

void SConversationCrafterWidget::OnAddLine(FNB_DialoguePage& Page)
{
	FNB_DialogueLine New;
	New.Speaker = TEXT("Speaker");
	New.Text    = FText::FromString(TEXT(""));
	Page.Lines.Add(New);
	NotifyModified();
	RebuildRightPanel();
}

void SConversationCrafterWidget::OnDeleteLine(FNB_DialoguePage& Page, int32 Index)
{
	if (Page.Lines.IsValidIndex(Index))
	{
		Page.Lines.RemoveAt(Index);
		NotifyModified();
		RebuildRightPanel();
	}
}

void SConversationCrafterWidget::OnAddChoice(FNB_DialoguePage& Page)
{
	FNB_DialogueChoice New;
	New.Text = FText::FromString(TEXT(""));
	Page.Choices.Add(New);
	NotifyModified();
	RebuildRightPanel();
}

void SConversationCrafterWidget::OnDeleteChoice(FNB_DialoguePage& Page, int32 Index)
{
	if (Page.Choices.IsValidIndex(Index))
	{
		Page.Choices.RemoveAt(Index);
		NotifyModified();
		RebuildRightPanel();
	}
}

void SConversationCrafterWidget::NotifyModified()
{
	auto Ed = EditorPtr.Pin();
	if (!Ed) return;
	UConversationMock* C = Ed->GetConversation();
	if (C) C->MarkPackageDirty();
}

void SConversationCrafterWidget::RefreshFromAsset()
{
	// Rebuild page list
	if (!PageListBox.IsValid()) return;
	auto Ed = EditorPtr.Pin();
	if (!Ed) return;
	UConversationMock* C = Ed->GetConversation();
	if (!C) return;

	PageListBox->ClearChildren();
	for (int32 i = 0; i < C->Pages.Num(); i++)
		PageListBox->AddSlot().AutoHeight()
		[ BuildPageListItem(C->Pages[i], i) ];

	RebuildRightPanel();
}
