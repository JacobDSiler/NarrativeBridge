#include "NarrativeRegistryEditorWidget.h"
#include "NarrativeRegistryEditor.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SExpandableArea.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"
#include "Framework/Application/SlateApplication.h"

#define NB_LABEL(Txt) SNew(STextBlock).Text(FText::FromString(Txt)) \
	.Font(FAppStyle::Get().GetFontStyle("SmallFont"))

#define NB_HEADER(Txt) SNew(STextBlock).Text(FText::FromString(Txt)) \
	.Font(FAppStyle::Get().GetFontStyle("DetailsView.CategoryFontStyle"))

// ============================================================================
// Construct
// ============================================================================
void SNarrativeRegistryEditorWidget::Construct(const FArguments& InArgs)
{
	EditorPtr = InArgs._Editor;
	Mode      = InArgs._Mode;

	ChildSlot
	[
		SNew(SVerticalBox)

		// ── Toolbar ──────────────────────────────────────────────────────────
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(4.f)
		[
			BuildToolbar()
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		[ SNew(SSeparator) ]

		// ── Scrollable content ────────────────────────────────────────────────
		+ SVerticalBox::Slot()
		.FillHeight(1.f)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()
			[
				SAssignNew(ContentBox, SVerticalBox)
			]
		]
	];

	Rebuild();
}

// ============================================================================
// Toolbar
// ============================================================================
TSharedRef<SWidget> SNarrativeRegistryEditorWidget::BuildToolbar()
{
	const FString AddLabel = (Mode == ENarrativeRegistryMode::Variables)
		? "+ Add Variable" : "+ Add Quest";

	return SNew(SHorizontalBox)

		// Search
		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		.Padding(0.f, 0.f, 8.f, 0.f)
		[
			SNew(SEditableTextBox)
			.HintText(FText::FromString("Search..."))
			.OnTextChanged_Lambda([this](const FText& T)
			{
				SearchText = T.ToString();
				Rebuild();
			})
		]

		// Add button
		+ SHorizontalBox::Slot()
		.AutoWidth()
		[
			SNew(SButton)
			.Text(FText::FromString(AddLabel))
			.ButtonStyle(FAppStyle::Get(), "FlatButton.Success")
			.ForegroundColor(FSlateColor::UseForeground())
			.OnClicked_Lambda([this]() -> FReply
			{
				return (Mode == ENarrativeRegistryMode::Variables)
					? OnAddVariable() : OnAddQuest();
			})
		];
}

// ============================================================================
// Rebuild — clears and re-populates ContentBox
// ============================================================================
void SNarrativeRegistryEditorWidget::Rebuild()
{
	if (!ContentBox.IsValid()) return;
	ContentBox->ClearChildren();

	auto Editor = EditorPtr.Pin();
	if (!Editor) return;

	if (Mode == ENarrativeRegistryMode::Variables)
		ContentBox->AddSlot().AutoHeight()[ BuildVariablesContent() ];
	else
		ContentBox->AddSlot().AutoHeight()[ BuildQuestsContent() ];
}

// ============================================================================
// Variables content
// ============================================================================
TSharedRef<SWidget> SNarrativeRegistryEditorWidget::BuildVariablesContent()
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return SNullWidget::NullWidget;
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (!Reg) return SNullWidget::NullWidget;

	TSharedRef<SVerticalBox> VBox = SNew(SVerticalBox);

	// Column headers
	VBox->AddSlot().AutoHeight().Padding(4.f, 8.f, 4.f, 2.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(0.20f)[ NB_HEADER("Name") ]
		+ SHorizontalBox::Slot().FillWidth(0.10f)[ NB_HEADER("Type") ]
		+ SHorizontalBox::Slot().FillWidth(0.08f)[ NB_HEADER("Default") ]
		+ SHorizontalBox::Slot().FillWidth(0.14f)[ NB_HEADER("Value") ]
		+ SHorizontalBox::Slot().FillWidth(0.20f)[ NB_HEADER("Category") ]
		+ SHorizontalBox::Slot().FillWidth(0.25f)[ NB_HEADER("Description") ]
		+ SHorizontalBox::Slot().AutoWidth()      [ NB_HEADER("") ]
	];

	VBox->AddSlot().AutoHeight()[ SNew(SSeparator) ];

	// Group by category
	TMap<FString, TArray<int32>> ByCategory;
	for (int32 i = 0; i < Reg->Variables.Num(); i++)
	{
		const FNB_VariableEntry& E = Reg->Variables[i];
		if (!SearchText.IsEmpty() &&
			!E.Name.ToString().Contains(SearchText, ESearchCase::IgnoreCase) &&
			!E.Description.Contains(SearchText, ESearchCase::IgnoreCase))
			continue;

		const FString Cat = E.Category.IsEmpty() ? TEXT("Uncategorized") : E.Category;
		ByCategory.FindOrAdd(Cat).Add(i);
	}

	// Sort: Uncategorized last
	TArray<FString> Cats;
	ByCategory.GetKeys(Cats);
	Cats.Sort([](const FString& A, const FString& B)
	{
		if (A == "Uncategorized") return false;
		if (B == "Uncategorized") return true;
		return A < B;
	});

	for (const FString& Cat : Cats)
	{
		VBox->AddSlot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
		[
			BuildCategorySection(Cat, ByCategory[Cat])
		];
	}

	// Empty state
	if (Reg->Variables.Num() == 0)
	{
		VBox->AddSlot().AutoHeight().Padding(16.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(
				"No variables yet. Click '+ Add Variable' to register your first variable."))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.5f, 0.5f, 0.5f)))
		];
	}

	return VBox;
}

TSharedRef<SWidget> SNarrativeRegistryEditorWidget::BuildCategorySection(
	const FString& Category, const TArray<int32>& Indices)
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return SNullWidget::NullWidget;

	// Default expanded
	if (!CategoryExpanded.Contains(Category))
		CategoryExpanded.Add(Category, true);

	TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	for (int32 Idx : Indices)
		Rows->AddSlot().AutoHeight()[ BuildVariableRow(Idx) ];

	// Add to category button
	Rows->AddSlot().AutoHeight().Padding(4.f, 2.f)
	[
		SNew(SButton)
		.Text(FText::FromString(FString::Printf(TEXT("+ Add to '%s'"), *Category)))
		.ButtonStyle(FAppStyle::Get(), "SimpleButton")
		.ForegroundColor(FSlateColor(FLinearColor(0.4f, 0.8f, 0.4f)))
		.OnClicked_Lambda([this, Category]() { return OnAddVariableToCategory(Category); })
	];

	return SNew(SExpandableArea)
		.AreaTitle(FText::FromString(
			FString::Printf(TEXT("%s  (%d)"), *Category, Indices.Num())))
		.InitiallyCollapsed(!CategoryExpanded[Category])
		.OnAreaExpansionChanged_Lambda([this, Category](bool bExpanded)
		{
			CategoryExpanded[Category] = bExpanded;
		})
		.BodyContent()[ Rows ];
}

TSharedRef<SWidget> SNarrativeRegistryEditorWidget::BuildVariableRow(int32 Index)
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return SNullWidget::NullWidget;
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (!Reg || !Reg->Variables.IsValidIndex(Index)) return SNullWidget::NullWidget;

	const bool bDuplicate = HasDuplicateName(Index);
	const FLinearColor RowTint = bDuplicate
		? FLinearColor(1.f, 0.3f, 0.3f, 0.15f)
		: FLinearColor(1.f, 1.f, 1.f, 0.f);

	// Type options
	TSharedPtr<TArray<TSharedPtr<FString>>> TypeOptions =
		MakeShared<TArray<TSharedPtr<FString>>>();
	TypeOptions->Add(MakeShared<FString>("Bool"));
	TypeOptions->Add(MakeShared<FString>("Int"));
	TypeOptions->Add(MakeShared<FString>("Float"));
	TypeOptions->Add(MakeShared<FString>("String"));

	auto GetTypeStr = [](ENB_VarType T) -> FString {
		switch(T) {
			case ENB_VarType::Bool:   return "Bool";
			case ENB_VarType::Int:    return "Int";
			case ENB_VarType::Float:  return "Float";
			case ENB_VarType::String: return "String";
		}
		return "Bool";
	};
	auto StrToType = [](const FString& S) -> ENB_VarType {
		if (S == "Int")    return ENB_VarType::Int;
		if (S == "Float")  return ENB_VarType::Float;
		if (S == "String") return ENB_VarType::String;
		return ENB_VarType::Bool;
	};

	FNB_VariableEntry& Entry = Reg->Variables[Index];

	return SNew(SBorder)
		.BorderBackgroundColor(RowTint)
		.Padding(FMargin(4.f, 2.f))
		[
			SNew(SHorizontalBox)

			// Name
			+ SHorizontalBox::Slot().FillWidth(0.20f).Padding(2.f, 0.f)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromName(Entry.Name))
				.HintText(FText::FromString("VarName"))
					.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed) return;
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (R && R->Variables.IsValidIndex(Index))
					{
						R->Variables[Index].Name = FName(*T.ToString());
						Ed->OnRegistryModified();
						Rebuild();
					}
				})
			]

			// Type
			+ SHorizontalBox::Slot().FillWidth(0.10f).Padding(2.f, 0.f)
			[
				SNew(SComboBox<TSharedPtr<FString>>)
				.OptionsSource(TypeOptions.Get())
				.OnSelectionChanged_Lambda([this, Index, StrToType](
					TSharedPtr<FString> Val, ESelectInfo::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed || !Val) return;
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (R && R->Variables.IsValidIndex(Index))
					{
						ENB_VarType NewType = StrToType(*Val);
						R->Variables[Index].Type = NewType;
						R->Variables[Index].DefaultValue =
							GetDefaultForType(NewType);
						Ed->OnRegistryModified();
						Rebuild();
					}
				})
				.OnGenerateWidget_Lambda([](TSharedPtr<FString> S)
				{
					return SNew(STextBlock)
						.Text(FText::FromString(*S))
						.Font(FAppStyle::Get().GetFontStyle("SmallFont"));
				})
				[
					SNew(STextBlock)
					.Text(FText::FromString(GetTypeStr(Entry.Type)))
					.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
				]
			]

			// Has Default checkbox
			+ SHorizontalBox::Slot().FillWidth(0.08f).Padding(2.f, 0.f)
			.VAlign(VAlign_Center).HAlign(HAlign_Center)
			[
				SNew(SCheckBox)
				.IsChecked(Entry.bHasDefault
					? ECheckBoxState::Checked
					: ECheckBoxState::Unchecked)
				.ToolTipText(FText::FromString(
					"Seed this variable with its default value at game start"))
				.OnCheckStateChanged_Lambda([this, Index](ECheckBoxState State)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed) return;
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (R && R->Variables.IsValidIndex(Index))
					{
						R->Variables[Index].bHasDefault =
							(State == ECheckBoxState::Checked);
						Ed->OnRegistryModified();
						Rebuild();
					}
				})
			]

			// Default value
			+ SHorizontalBox::Slot().FillWidth(0.14f).Padding(2.f, 0.f)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromString(Entry.DefaultValue))
				.HintText(FText::FromString(
					Entry.Type == ENB_VarType::Bool ? "true/false" : "0"))
				.IsEnabled(Entry.bHasDefault)
				.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed) return;
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (R && R->Variables.IsValidIndex(Index))
					{
						R->Variables[Index].DefaultValue = T.ToString();
						Ed->OnRegistryModified();
					}
				})
			]

			// Category
			+ SHorizontalBox::Slot().FillWidth(0.20f).Padding(2.f, 0.f)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromString(Entry.Category))
				.HintText(FText::FromString("Category (optional)"))
				.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed) return;
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (R && R->Variables.IsValidIndex(Index))
					{
						R->Variables[Index].Category = T.ToString();
						Ed->OnRegistryModified();
						Rebuild();
					}
				})
			]

			// Description
			+ SHorizontalBox::Slot().FillWidth(0.25f).Padding(2.f, 0.f)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromString(Entry.Description))
				.HintText(FText::FromString("What this variable tracks..."))
				.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed) return;
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (R && R->Variables.IsValidIndex(Index))
					{
						R->Variables[Index].Description = T.ToString();
						Ed->OnRegistryModified();
					}
				})
			]

			// Delete
			+ SHorizontalBox::Slot().AutoWidth().Padding(4.f, 0.f)
			[
				SNew(SButton)
				.ButtonStyle(FAppStyle::Get(), "SimpleButton")
				.ToolTipText(FText::FromString("Delete this variable"))
				.OnClicked_Lambda([this, Index]() { return OnDeleteVariable(Index); })
				[
					SNew(SImage)
					.Image(FAppStyle::Get().GetBrush("Icons.Delete"))
					.ColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.4f, 0.4f)))
				]
			]
		];
}

// ============================================================================
// Quests content
// ============================================================================
TSharedRef<SWidget> SNarrativeRegistryEditorWidget::BuildQuestsContent()
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return SNullWidget::NullWidget;
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (!Reg) return SNullWidget::NullWidget;

	TSharedRef<SVerticalBox> VBox = SNew(SVerticalBox);

	// Column headers
	VBox->AddSlot().AutoHeight().Padding(4.f, 8.f, 4.f, 2.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(0.18f)[ NB_HEADER("Quest ID") ]
		+ SHorizontalBox::Slot().FillWidth(0.22f)[ NB_HEADER("Display Name") ]
		+ SHorizontalBox::Slot().FillWidth(0.35f)[ NB_HEADER("Description") ]
		+ SHorizontalBox::Slot().FillWidth(0.20f)[ NB_HEADER("Category") ]
		+ SHorizontalBox::Slot().AutoWidth()      [ NB_HEADER("") ]
	];

	VBox->AddSlot().AutoHeight()[ SNew(SSeparator) ];

	for (int32 i = 0; i < Reg->Quests.Num(); i++)
	{
		const FNB_QuestEntry& E = Reg->Quests[i];
		if (!SearchText.IsEmpty() &&
			!E.QuestId.ToString().Contains(SearchText, ESearchCase::IgnoreCase) &&
			!E.DisplayName.Contains(SearchText, ESearchCase::IgnoreCase))
			continue;

		VBox->AddSlot().AutoHeight()[ BuildQuestRow(i) ];
	}

	if (Reg->Quests.Num() == 0)
	{
		VBox->AddSlot().AutoHeight().Padding(16.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(
				"No quests yet. Click '+ Add Quest' to register your first quest."))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.5f, 0.5f, 0.5f)))
		];
	}

	return VBox;
}

TSharedRef<SWidget> SNarrativeRegistryEditorWidget::BuildQuestRow(int32 Index)
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return SNullWidget::NullWidget;
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (!Reg || !Reg->Quests.IsValidIndex(Index)) return SNullWidget::NullWidget;

	FNB_QuestEntry& Entry = Reg->Quests[Index];

	return SNew(SBorder)
		.Padding(FMargin(4.f, 2.f))
		[
			SNew(SHorizontalBox)

			// Quest ID
			+ SHorizontalBox::Slot().FillWidth(0.18f).Padding(2.f, 0.f)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromName(Entry.QuestId))
				.HintText(FText::FromString("QuestId"))
				.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed) return;
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (R && R->Quests.IsValidIndex(Index))
					{
						R->Quests[Index].QuestId = FName(*T.ToString());
						Ed->OnRegistryModified();
						Rebuild();
					}
				})
			]

			// Display Name
			+ SHorizontalBox::Slot().FillWidth(0.22f).Padding(2.f, 0.f)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromString(Entry.DisplayName))
				.HintText(FText::FromString("Find the Villager's Ring"))
				.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed) return;
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (R && R->Quests.IsValidIndex(Index))
					{
						R->Quests[Index].DisplayName = T.ToString();
						Ed->OnRegistryModified();
					}
				})
			]

			// Description
			+ SHorizontalBox::Slot().FillWidth(0.35f).Padding(2.f, 0.f)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromString(Entry.Description))
				.HintText(FText::FromString("What the player needs to do..."))
				.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed) return;
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (R && R->Quests.IsValidIndex(Index))
					{
						R->Quests[Index].Description = T.ToString();
						Ed->OnRegistryModified();
					}
				})
			]

			// Category
			+ SHorizontalBox::Slot().FillWidth(0.20f).Padding(2.f, 0.f)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromString(Entry.Category))
				.HintText(FText::FromString("Act 1, Side Quest..."))
				.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed) return;
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (R && R->Quests.IsValidIndex(Index))
					{
						R->Quests[Index].Category = T.ToString();
						Ed->OnRegistryModified();
					}
				})
			]

			// Delete
			+ SHorizontalBox::Slot().AutoWidth().Padding(4.f, 0.f)
			[
				SNew(SButton)
				.ButtonStyle(FAppStyle::Get(), "SimpleButton")
				.ToolTipText(FText::FromString("Delete this quest"))
				.OnClicked_Lambda([this, Index]() { return OnDeleteQuest(Index); })
				[
					SNew(SImage)
					.Image(FAppStyle::Get().GetBrush("Icons.Delete"))
					.ColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.4f, 0.4f)))
				]
			]
		];
}

// ============================================================================
// Actions
// ============================================================================
FReply SNarrativeRegistryEditorWidget::OnAddVariable()
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return FReply::Handled();
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (!Reg) return FReply::Handled();

	FNB_VariableEntry New;
	New.Name = FName("NewVariable");
	New.Type = ENB_VarType::Bool;
	New.DefaultValue = TEXT("false");
	Reg->Variables.Add(New);
	Editor->OnRegistryModified();
	Rebuild();
	return FReply::Handled();
}

FReply SNarrativeRegistryEditorWidget::OnAddVariableToCategory(FString Category)
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return FReply::Handled();
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (!Reg) return FReply::Handled();

	FNB_VariableEntry New;
	New.Name     = FName("NewVariable");
	New.Type     = ENB_VarType::Bool;
	New.Category = Category == "Uncategorized" ? TEXT("") : Category;
	New.DefaultValue = TEXT("false");
	Reg->Variables.Add(New);
	Editor->OnRegistryModified();
	Rebuild();
	return FReply::Handled();
}

FReply SNarrativeRegistryEditorWidget::OnDeleteVariable(int32 Index)
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return FReply::Handled();
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (Reg && Reg->Variables.IsValidIndex(Index))
	{
		Reg->Variables.RemoveAt(Index);
		Editor->OnRegistryModified();
		Rebuild();
	}
	return FReply::Handled();
}

FReply SNarrativeRegistryEditorWidget::OnAddQuest()
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return FReply::Handled();
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (!Reg) return FReply::Handled();

	FNB_QuestEntry New;
	New.QuestId     = FName("NewQuest");
	New.DisplayName = TEXT("New Quest");
	Reg->Quests.Add(New);
	Editor->OnRegistryModified();
	Rebuild();
	return FReply::Handled();
}

FReply SNarrativeRegistryEditorWidget::OnDeleteQuest(int32 Index)
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return FReply::Handled();
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (Reg && Reg->Quests.IsValidIndex(Index))
	{
		Reg->Quests.RemoveAt(Index);
		Editor->OnRegistryModified();
		Rebuild();
	}
	return FReply::Handled();
}

// ============================================================================
// Helpers
// ============================================================================
FString SNarrativeRegistryEditorWidget::GetDefaultForType(ENB_VarType Type) const
{
	switch (Type)
	{
	case ENB_VarType::Bool:   return TEXT("false");
	case ENB_VarType::Int:    return TEXT("0");
	case ENB_VarType::Float:  return TEXT("0.0");
	case ENB_VarType::String: return TEXT("");
	}
	return TEXT("false");
}

bool SNarrativeRegistryEditorWidget::HasDuplicateName(int32 Index) const
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return false;
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (!Reg || !Reg->Variables.IsValidIndex(Index)) return false;

	const FName Name = Reg->Variables[Index].Name;
	if (Name.IsNone()) return false;

	int32 Count = 0;
	for (const FNB_VariableEntry& E : Reg->Variables)
		if (E.Name == Name) Count++;
	return Count > 1;
}
