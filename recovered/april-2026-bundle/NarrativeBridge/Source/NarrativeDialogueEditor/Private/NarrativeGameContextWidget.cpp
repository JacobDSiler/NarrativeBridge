#include "NarrativeGameContextWidget.h"
#include "NarrativeGameContextEditor.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"

#define CTX_LABEL(Txt) SNew(STextBlock).Text(FText::FromString(Txt))\
	.Font(FAppStyle::Get().GetFontStyle("SmallFont"))\
	.ColorAndOpacity(FSlateColor(FLinearColor(0.6f,0.6f,0.6f)))

#define CTX_HEADER(Txt) SNew(STextBlock).Text(FText::FromString(Txt))\
	.Font(FAppStyle::Get().GetFontStyle("DetailsView.CategoryFontStyle"))

void SNarrativeGameContextWidget::Construct(const FArguments& InArgs)
{
	EditorPtr = InArgs._Editor;
	Tab       = InArgs._Tab;

	ChildSlot
	[
		SNew(SScrollBox)
		+ SScrollBox::Slot()
		[
			SAssignNew(ContentBox, SVerticalBox)
		]
	];

	Rebuild();
}

void SNarrativeGameContextWidget::Rebuild()
{
	if (!ContentBox.IsValid()) return;
	ContentBox->ClearChildren();

	auto Ed = EditorPtr.Pin();
	if (!Ed) return;

	switch (Tab)
	{
	case ENarrativeContextTab::Overview:
		ContentBox->AddSlot().AutoHeight()[ BuildOverview() ];
		break;
	case ENarrativeContextTab::Characters:
		ContentBox->AddSlot().AutoHeight()[ BuildCharacters() ];
		break;
	case ENarrativeContextTab::Factions:
		ContentBox->AddSlot().AutoHeight()[ BuildFactions() ];
		break;
	case ENarrativeContextTab::Glossary:
		ContentBox->AddSlot().AutoHeight()[ BuildGlossary() ];
		break;
	}
}

// ============================================================================
// Overview Tab
// ============================================================================
TSharedRef<SWidget> SNarrativeGameContextWidget::BuildOverview()
{
	auto Ed = EditorPtr.Pin();
	if (!Ed) return SNullWidget::NullWidget;
	UNarrativeGameContext* Ctx = Ed->GetContext();
	if (!Ctx) return SNullWidget::NullWidget;

	// World tone options
	TSharedPtr<TArray<TSharedPtr<FString>>> ToneOpts =
		MakeShared<TArray<TSharedPtr<FString>>>();
	for (const FString& T : {
		FString("Neutral"), FString("DarkGritty"), FString("Hopeful"),
		FString("Comedic"), FString("Mystery"),    FString("Horror"),
		FString("Political"), FString("Romantic") })
		ToneOpts->Add(MakeShared<FString>(T));

	auto FieldRow = [](const FString& Label,
		const FString& Hint, TSharedRef<SWidget> Field)
	{
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(8.f, 8.f, 8.f, 2.f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Label))
				.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.6f,0.6f,0.6f)))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(8.f, 0.f, 8.f, 4.f)
			[ Field ];
	};

	return SNew(SVerticalBox)

		// Header + Import button
		+ SVerticalBox::Slot().AutoHeight().Padding(8.f, 12.f, 8.f, 4.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				CTX_HEADER("Game / Story Context")
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton)
				.Text(FText::FromString("Import from Text/PDF"))
				.ButtonStyle(FAppStyle::Get(), "FlatButton.Primary")
				.ToolTipText(FText::FromString(
					"Import characters, setting, and lore from a text file or PDF. "
					"The AI will extract world-building data automatically."))
				.OnClicked_Lambda([this]() -> FReply
				{
					auto Ed2 = EditorPtr.Pin();
					if (Ed2) Ed2->ImportFromPDF();
					return FReply::Handled();
				})
			]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(8.f, 0.f, 8.f, 8.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(
				"This is your story bible. Fill it in manually or import from a text file. "
				"The AI dialogue generator reads this automatically so you never have to "
				"re-describe your world."))
			.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.5f,0.5f,0.5f)))
			.AutoWrapText(true)
		]

		+ SVerticalBox::Slot().AutoHeight()[ SNew(SSeparator) ]

		// Is Global
		+ SVerticalBox::Slot().AutoHeight().Padding(8.f, 8.f, 8.f, 4.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f,0.f,8.f,0.f)
			[
				SNew(SCheckBox)
				.IsChecked(Ctx->bIsGlobal
					? ECheckBoxState::Checked : ECheckBoxState::Unchecked)
				.ToolTipText(FText::FromString(
					"Mark as global — used automatically when no context is selected"))
				.OnCheckStateChanged_Lambda([this](ECheckBoxState S)
				{
					auto Ed2 = EditorPtr.Pin();
					if (!Ed2) return;
					Ed2->GetContext()->bIsGlobal = (S == ECheckBoxState::Checked);
					Ed2->OnContextModified();
				})
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString("Global context (auto-used when no context is selected)"))
				.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
			]
		]

		// Game Title
		+ SVerticalBox::Slot().AutoHeight()
		[
			FieldRow("Game / Story Title", "e.g. Stella Chronicles",
				SNew(SEditableTextBox)
				.Text(FText::FromString(Ctx->GameTitle))
				.HintText(FText::FromString("e.g. Stella Chronicles"))
				.OnTextCommitted_Lambda([this](const FText& T, ETextCommit::Type)
				{
					auto Ed2 = EditorPtr.Pin();
					if (!Ed2) return;
					Ed2->GetContext()->GameTitle = T.ToString();
					Ed2->OnContextModified();
				})
			)
		]

		// Genre
		+ SVerticalBox::Slot().AutoHeight()
		[
			FieldRow("Genre", "e.g. Steampunk Spy Thriller",
				SNew(SEditableTextBox)
				.Text(FText::FromString(Ctx->Genre))
				.HintText(FText::FromString("e.g. Steampunk Spy Thriller"))
				.OnTextCommitted_Lambda([this](const FText& T, ETextCommit::Type)
				{
					auto Ed2 = EditorPtr.Pin();
					if (!Ed2) return;
					Ed2->GetContext()->Genre = T.ToString();
					Ed2->OnContextModified();
				})
			)
		]

		// World Tone
		+ SVerticalBox::Slot().AutoHeight().Padding(8.f, 8.f, 8.f, 4.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(0.3f).VAlign(VAlign_Center)
			[ CTX_LABEL("World Tone") ]
			+ SHorizontalBox::Slot().FillWidth(0.7f)
			[
				SNew(SComboBox<TSharedPtr<FString>>)
				.OptionsSource(ToneOpts.Get())
				.OnGenerateWidget_Lambda([](TSharedPtr<FString> S) -> TSharedRef<SWidget>
				{
					return SNew(STextBlock)
						.Text(FText::FromString(S.IsValid() ? *S : TEXT("")))
						.Font(FAppStyle::Get().GetFontStyle("SmallFont"));
				})
				.OnSelectionChanged_Lambda([this](
					TSharedPtr<FString> Val, ESelectInfo::Type)
				{
					if (!Val) return;
					auto Ed2 = EditorPtr.Pin();
					if (!Ed2) return;
					// Map string to enum
					UNarrativeGameContext* C = Ed2->GetContext();
					const FString V = *Val;
					if      (V == "DarkGritty")  C->WorldTone = ENB_WorldTone::DarkGritty;
					else if (V == "Hopeful")     C->WorldTone = ENB_WorldTone::Hopeful;
					else if (V == "Comedic")     C->WorldTone = ENB_WorldTone::Comedic;
					else if (V == "Mystery")     C->WorldTone = ENB_WorldTone::Mystery;
					else if (V == "Horror")      C->WorldTone = ENB_WorldTone::Horror;
					else if (V == "Political")   C->WorldTone = ENB_WorldTone::Political;
					else if (V == "Romantic")    C->WorldTone = ENB_WorldTone::Romantic;
					else                         C->WorldTone = ENB_WorldTone::Neutral;
					Ed2->OnContextModified();
				})
				[
					SNew(STextBlock)
					.Text(FText::FromString("Neutral"))
					.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
				]
			]
		]

		// Setting
		+ SVerticalBox::Slot().AutoHeight()
		[
			FieldRow("Setting", "Where and when the story takes place...",
				SNew(SMultiLineEditableTextBox)
				.Text(FText::FromString(Ctx->Setting))
				.HintText(FText::FromString(
					"Where and when the story takes place. "
					"e.g. Stella, a steampunk planet of perpetual twilight, 1890s tech level."))
				.AutoWrapText(true)
				.OnTextCommitted_Lambda([this](const FText& T, ETextCommit::Type)
				{
					auto Ed2 = EditorPtr.Pin();
					if (!Ed2) return;
					Ed2->GetContext()->Setting = T.ToString();
					Ed2->OnContextModified();
				})
			)
		]

		// Key Lore
		+ SVerticalBox::Slot().AutoHeight()
		[
			FieldRow("Key Lore & World Rules",
				"Magic systems, tech level, key facts the AI must know...",
				SNew(SMultiLineEditableTextBox)
				.Text(FText::FromString(Ctx->KeyLore))
				.HintText(FText::FromString(
					"World rules the AI must respect — magic systems, tech level, "
					"political structures, taboos, key historical events."))
				.AutoWrapText(true)
				.OnTextCommitted_Lambda([this](const FText& T, ETextCommit::Type)
				{
					auto Ed2 = EditorPtr.Pin();
					if (!Ed2) return;
					Ed2->GetContext()->KeyLore = T.ToString();
					Ed2->OnContextModified();
				})
			)
		];
}

// ============================================================================
// Characters Tab
// ============================================================================
TSharedRef<SWidget> SNarrativeGameContextWidget::BuildCharacters()
{
	auto Ed = EditorPtr.Pin();
	if (!Ed) return SNullWidget::NullWidget;
	UNarrativeGameContext* Ctx = Ed->GetContext();
	if (!Ctx) return SNullWidget::NullWidget;

	TSharedRef<SVerticalBox> VBox = SNew(SVerticalBox);

	// Header
	VBox->AddSlot().AutoHeight().Padding(8.f, 12.f, 8.f, 4.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[ CTX_HEADER("Characters") ]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SButton)
			.Text(FText::FromString("+ Add Character"))
			.ButtonStyle(FAppStyle::Get(), "FlatButton.Success")
			.OnClicked(this, &SNarrativeGameContextWidget::OnAddCharacter)
		]
	];

	VBox->AddSlot().AutoHeight().Padding(8.f, 0.f, 8.f, 8.f)
	[
		SNew(STextBlock)
		.Text(FText::FromString(
			"Characters listed here appear in the Speaker autocomplete in the Craft tab "
			"and are included in AI generation prompts automatically."))
		.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
		.ColorAndOpacity(FSlateColor(FLinearColor(0.5f,0.5f,0.5f)))
		.AutoWrapText(true)
	];

	VBox->AddSlot().AutoHeight()[ SNew(SSeparator) ];

	for (int32 i = 0; i < Ctx->Characters.Num(); i++)
		VBox->AddSlot().AutoHeight().Padding(4.f, 2.f)
		[ BuildCharacterRow(i) ];

	if (Ctx->Characters.Num() == 0)
		VBox->AddSlot().AutoHeight().Padding(16.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(
				"No characters yet. Add one above or import from a text file."))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.5f,0.5f,0.5f)))
		];

	return VBox;
}

TSharedRef<SWidget> SNarrativeGameContextWidget::BuildCharacterRow(int32 Index)
{
	auto Ed = EditorPtr.Pin();
	if (!Ed) return SNullWidget::NullWidget;
	UNarrativeGameContext* Ctx = Ed->GetContext();
	if (!Ctx || !Ctx->Characters.IsValidIndex(Index))
		return SNullWidget::NullWidget;

	FNB_CharacterEntry& C = Ctx->Characters[Index];

	auto Field = [&](const FString& Label, FString& Target,
		const FString& Hint, bool bMultiline = false) -> TSharedRef<SWidget>
	{
		TSharedRef<SWidget> Input = SNullWidget::NullWidget;
		if (bMultiline)
		{
			Input = SNew(SMultiLineEditableTextBox)
				.Text(FText::FromString(Target))
				.HintText(FText::FromString(Hint))
				.AutoWrapText(true)
				.OnTextCommitted_Lambda([this, &Target](const FText& T, ETextCommit::Type)
				{
					Target = T.ToString();
					NotifyModified();
				});
		}
		else
		{
			Input = SNew(SEditableTextBox)
				.Text(FText::FromString(Target))
				.HintText(FText::FromString(Hint))
				.OnTextCommitted_Lambda([this, &Target](const FText& T, ETextCommit::Type)
				{
					Target = T.ToString();
					NotifyModified();
				});
		}

		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock)
				.Text(FText::FromString(Label))
				.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.5f,0.5f,0.5f)))
			]
			+ SVerticalBox::Slot().AutoHeight()
			[ Input ];
	};

	FString NameStr = C.Name.ToString();

	return SNew(SBorder)
		.BorderBackgroundColor(FLinearColor(0.08f, 0.08f, 0.10f, 1.f))
		.Padding(FMargin(8.f, 8.f))
		[
			SNew(SVerticalBox)

			// Name + Delete row
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(SEditableTextBox)
					.Text(FText::FromName(C.Name))
					.HintText(FText::FromString("Character Name"))
					.Font(FAppStyle::Get().GetFontStyle("DetailsView.CategoryFontStyle"))
					.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
					{
						auto Ed2 = EditorPtr.Pin();
						if (!Ed2) return;
						UNarrativeGameContext* C2 = Ed2->GetContext();
						if (C2 && C2->Characters.IsValidIndex(Index))
						{
							C2->Characters[Index].Name = FName(*T.ToString());
							NotifyModified();
							Rebuild();
						}
					})
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(8.f, 0.f, 0.f, 0.f)
				[
					SNew(SButton)
					.ButtonStyle(FAppStyle::Get(), "SimpleButton")
					.ToolTipText(FText::FromString("Remove this character"))
					.OnClicked_Lambda([this, Index]() -> FReply
					{
						return OnDeleteCharacter(Index);
					})
					[
						SNew(SImage)
						.Image(FAppStyle::Get().GetBrush("Icons.Delete"))
						.ColorAndOpacity(FSlateColor(FLinearColor(0.7f,0.3f,0.3f)))
					]
				]
			]

			// Fields grid
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(0.5f).Padding(0.f, 0.f, 4.f, 0.f)
				[ Field("Role", C.Role, "e.g. Intelligence Officer") ]
				+ SHorizontalBox::Slot().FillWidth(0.5f).Padding(4.f, 0.f, 0.f, 0.f)
				[ Field("Speaking Style", C.SpeakingStyle,
					"e.g. Dry wit, formal, uses understatement") ]
			]

			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
			[ Field("Personality", C.Personality,
				"e.g. Methodical, quietly sardonic, loyal to the mission above all", true) ]

			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
			[ Field("Relationships", C.Relationships,
				"e.g. Reports to Director Kane. Mentors field agent Fin.", true) ]
		];
}

// ============================================================================
// Factions Tab
// ============================================================================
TSharedRef<SWidget> SNarrativeGameContextWidget::BuildFactions()
{
	auto Ed = EditorPtr.Pin();
	if (!Ed) return SNullWidget::NullWidget;
	UNarrativeGameContext* Ctx = Ed->GetContext();
	if (!Ctx) return SNullWidget::NullWidget;

	TSharedRef<SVerticalBox> VBox = SNew(SVerticalBox);

	VBox->AddSlot().AutoHeight().Padding(8.f, 12.f, 8.f, 8.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[ CTX_HEADER("Factions") ]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SButton)
			.Text(FText::FromString("+ Add Faction"))
			.ButtonStyle(FAppStyle::Get(), "FlatButton.Success")
			.OnClicked(this, &SNarrativeGameContextWidget::OnAddFaction)
		]
	];

	VBox->AddSlot().AutoHeight()[ SNew(SSeparator) ];

	for (int32 i = 0; i < Ctx->Factions.Num(); i++)
		VBox->AddSlot().AutoHeight().Padding(4.f, 2.f)
		[ BuildFactionRow(i) ];

	return VBox;
}

TSharedRef<SWidget> SNarrativeGameContextWidget::BuildFactionRow(int32 Index)
{
	auto Ed = EditorPtr.Pin();
	if (!Ed) return SNullWidget::NullWidget;
	UNarrativeGameContext* Ctx = Ed->GetContext();
	if (!Ctx || !Ctx->Factions.IsValidIndex(Index)) return SNullWidget::NullWidget;

	FNB_FactionEntry& F = Ctx->Factions[Index];

	return SNew(SBorder)
		.BorderBackgroundColor(FLinearColor(0.08f, 0.10f, 0.08f, 1.f))
		.Padding(FMargin(8.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(0.4f).Padding(0.f,0.f,4.f,0.f)
				[
					SNew(SEditableTextBox)
					.Text(FText::FromName(F.Name))
					.HintText(FText::FromString("Faction Name"))
					.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
					{
						auto Ed2 = EditorPtr.Pin();
						if (!Ed2) return;
						UNarrativeGameContext* C = Ed2->GetContext();
						if (C && C->Factions.IsValidIndex(Index))
						{
							C->Factions[Index].Name = FName(*T.ToString());
							NotifyModified();
						}
					})
				]
				+ SHorizontalBox::Slot().FillWidth(0.3f).Padding(4.f,0.f)
				[
					SNew(SEditableTextBox)
					.Text(FText::FromString(F.Alignment))
					.HintText(FText::FromString("Alignment"))
					.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
					{
						auto Ed2 = EditorPtr.Pin();
						if (!Ed2) return;
						UNarrativeGameContext* C = Ed2->GetContext();
						if (C && C->Factions.IsValidIndex(Index))
						{
							C->Factions[Index].Alignment = T.ToString();
							NotifyModified();
						}
					})
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SButton)
					.ButtonStyle(FAppStyle::Get(), "SimpleButton")
					.OnClicked_Lambda([this, Index]() -> FReply
					{ return OnDeleteFaction(Index); })
					[
						SNew(SImage)
						.Image(FAppStyle::Get().GetBrush("Icons.Delete"))
						.ColorAndOpacity(FSlateColor(FLinearColor(0.7f,0.3f,0.3f)))
					]
				]
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SMultiLineEditableTextBox)
				.Text(FText::FromString(F.Description))
				.HintText(FText::FromString("Faction description..."))
				.AutoWrapText(true)
				.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
				{
					auto Ed2 = EditorPtr.Pin();
					if (!Ed2) return;
					UNarrativeGameContext* C = Ed2->GetContext();
					if (C && C->Factions.IsValidIndex(Index))
					{
						C->Factions[Index].Description = T.ToString();
						NotifyModified();
					}
				})
			]
		];
}

// ============================================================================
// Glossary Tab
// ============================================================================
TSharedRef<SWidget> SNarrativeGameContextWidget::BuildGlossary()
{
	auto Ed = EditorPtr.Pin();
	if (!Ed) return SNullWidget::NullWidget;
	UNarrativeGameContext* Ctx = Ed->GetContext();
	if (!Ctx) return SNullWidget::NullWidget;

	TSharedRef<SVerticalBox> VBox = SNew(SVerticalBox);

	VBox->AddSlot().AutoHeight().Padding(8.f, 12.f, 8.f, 4.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[ CTX_HEADER("Glossary") ]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SButton)
			.Text(FText::FromString("+ Add Term"))
			.ButtonStyle(FAppStyle::Get(), "FlatButton.Success")
			.OnClicked(this, &SNarrativeGameContextWidget::OnAddGlossaryEntry)
		]
	];

	VBox->AddSlot().AutoHeight().Padding(8.f, 0.f, 8.f, 8.f)
	[
		SNew(STextBlock)
		.Text(FText::FromString(
			"World-specific terms the AI should use correctly. "
			"e.g. 'Aetherveil: the energy field surrounding Stella that powers clockwork tech.'"))
		.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
		.ColorAndOpacity(FSlateColor(FLinearColor(0.5f,0.5f,0.5f)))
		.AutoWrapText(true)
	];

	VBox->AddSlot().AutoHeight()[ SNew(SSeparator) ];

	for (int32 i = 0; i < Ctx->Glossary.Num(); i++)
		VBox->AddSlot().AutoHeight().Padding(4.f, 2.f)
		[ BuildGlossaryRow(i) ];

	return VBox;
}

TSharedRef<SWidget> SNarrativeGameContextWidget::BuildGlossaryRow(int32 Index)
{
	auto Ed = EditorPtr.Pin();
	if (!Ed) return SNullWidget::NullWidget;
	UNarrativeGameContext* Ctx = Ed->GetContext();
	if (!Ctx || !Ctx->Glossary.IsValidIndex(Index)) return SNullWidget::NullWidget;

	FNB_GlossaryEntry& G = Ctx->Glossary[Index];

	return SNew(SHorizontalBox)
		.Clipping(EWidgetClipping::ClipToBounds)
		+ SHorizontalBox::Slot().FillWidth(0.25f).Padding(4.f, 2.f)
		[
			SNew(SEditableTextBox)
			.Text(FText::FromString(G.Term))
			.HintText(FText::FromString("Term"))
			.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
			{
				auto Ed2 = EditorPtr.Pin();
				if (!Ed2) return;
				UNarrativeGameContext* C = Ed2->GetContext();
				if (C && C->Glossary.IsValidIndex(Index))
				{
					C->Glossary[Index].Term = T.ToString();
					NotifyModified();
				}
			})
		]
		+ SHorizontalBox::Slot().FillWidth(0.70f).Padding(4.f, 2.f)
		[
			SNew(SEditableTextBox)
			.Text(FText::FromString(G.Definition))
			.HintText(FText::FromString("Definition"))
			.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
			{
				auto Ed2 = EditorPtr.Pin();
				if (!Ed2) return;
				UNarrativeGameContext* C = Ed2->GetContext();
				if (C && C->Glossary.IsValidIndex(Index))
				{
					C->Glossary[Index].Definition = T.ToString();
					NotifyModified();
				}
			})
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SButton)
			.ButtonStyle(FAppStyle::Get(), "SimpleButton")
			.OnClicked_Lambda([this, Index]() -> FReply
			{ return OnDeleteGlossaryEntry(Index); })
			[
				SNew(SImage)
				.Image(FAppStyle::Get().GetBrush("Icons.Delete"))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.7f,0.3f,0.3f)))
			]
		];
}

// ============================================================================
// Actions
// ============================================================================
FReply SNarrativeGameContextWidget::OnAddCharacter()
{
	auto Ed = EditorPtr.Pin(); if (!Ed) return FReply::Handled();
	FNB_CharacterEntry C; C.Name = FName("NewCharacter");
	Ed->GetContext()->Characters.Add(C);
	NotifyModified(); Rebuild();
	return FReply::Handled();
}

FReply SNarrativeGameContextWidget::OnDeleteCharacter(int32 Index)
{
	auto Ed = EditorPtr.Pin(); if (!Ed) return FReply::Handled();
	UNarrativeGameContext* Ctx = Ed->GetContext();
	if (Ctx && Ctx->Characters.IsValidIndex(Index))
	{
		Ctx->Characters.RemoveAt(Index);
		NotifyModified(); Rebuild();
	}
	return FReply::Handled();
}

FReply SNarrativeGameContextWidget::OnAddFaction()
{
	auto Ed = EditorPtr.Pin(); if (!Ed) return FReply::Handled();
	FNB_FactionEntry F; F.Name = FName("NewFaction");
	Ed->GetContext()->Factions.Add(F);
	NotifyModified(); Rebuild();
	return FReply::Handled();
}

FReply SNarrativeGameContextWidget::OnDeleteFaction(int32 Index)
{
	auto Ed = EditorPtr.Pin(); if (!Ed) return FReply::Handled();
	UNarrativeGameContext* Ctx = Ed->GetContext();
	if (Ctx && Ctx->Factions.IsValidIndex(Index))
	{
		Ctx->Factions.RemoveAt(Index);
		NotifyModified(); Rebuild();
	}
	return FReply::Handled();
}

FReply SNarrativeGameContextWidget::OnAddGlossaryEntry()
{
	auto Ed = EditorPtr.Pin(); if (!Ed) return FReply::Handled();
	FNB_GlossaryEntry G; G.Term = "NewTerm";
	Ed->GetContext()->Glossary.Add(G);
	NotifyModified(); Rebuild();
	return FReply::Handled();
}

FReply SNarrativeGameContextWidget::OnDeleteGlossaryEntry(int32 Index)
{
	auto Ed = EditorPtr.Pin(); if (!Ed) return FReply::Handled();
	UNarrativeGameContext* Ctx = Ed->GetContext();
	if (Ctx && Ctx->Glossary.IsValidIndex(Index))
	{
		Ctx->Glossary.RemoveAt(Index);
		NotifyModified(); Rebuild();
	}
	return FReply::Handled();
}

void SNarrativeGameContextWidget::NotifyModified()
{
	auto Ed = EditorPtr.Pin();
	if (Ed) Ed->OnContextModified();
}
