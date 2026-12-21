// Copyright Jacob Siler. All rights reserved.

#include "SConversationCrafterWidget.h"
#include "ConversationAssetEditor.h"
#include "NarrativeTTSManager.h"
#include "ISettingsModule.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Editor.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SComboButton.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"   // FMenuBuilder
#include "Styling/AppStyle.h"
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
#include "PropertyCustomizationHelpers.h"
#include "Sound/SoundBase.h"
#include "Components/AudioComponent.h"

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
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(4.f)
		[
			SNew(SButton)
			.Text(FText::FromString("Generate Voice Audio"))
			.HAlign(HAlign_Center)
			.ToolTipText(FText::FromString(
				"Generate TTS audio for all lines. "
				"Speakers must have a TTS provider and VoiceId set in the NVR."))
			.OnClicked_Lambda([this]() -> FReply
			{
				auto Ed = EditorPtr.Pin();
				if (!Ed.IsValid()) return FReply::Handled();
				UConversationAsset* Conv = Ed->GetConversation();
				if (!Conv) return FReply::Handled();

				FNarrativeTTSManager::GenerateAudioForConversation(Conv,
					[this](int32 NumGenerated)
					{
						FString Msg = NumGenerated > 0
							? FString::Printf(TEXT("TTS complete: %d line(s) generated."), NumGenerated)
							: TEXT("TTS: 0 lines generated. Check Output Log (Window > Developer Tools > Output Log) for details.");
						FNotificationInfo Info(FText::FromString(Msg));
						Info.ExpireDuration = NumGenerated > 0 ? 5.f : 8.f;
						Info.bFireAndForget = true;
						FSlateNotificationManager::Get().AddNotification(Info);

						// Refresh the craft tab so sound pickers show the new assets
						RebuildRightPanel();
					});

				return FReply::Handled();
			})
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(4.f, 2.f)
		[
			SNew(SButton)
			.ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.HAlign(HAlign_Center)
			.ToolTipText(FText::FromString("Open TTS API key settings"))
			.OnClicked_Lambda([]() -> FReply
			{
				if (ISettingsModule* S = FModuleManager::GetModulePtr<ISettingsModule>("Settings"))
					S->ShowViewer("Project", "Plugins", "NarrativeBridgeTTS");
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Text(FText::FromString("TTS Settings..."))
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.5f, 0.5f, 0.5f)))
			]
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
	UConversationAsset* Conv = Editor->GetConversation();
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
						UConversationAsset* C = Ed->GetConversation();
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
				UConversationAsset* C = Ed->GetConversation();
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
	const TArray<FName> SpeakerNames = GetAllSpeakerNames();

	// Reuse persistent speaker options array
	if (!SpeakerOptions.IsValid())
		SpeakerOptions = MakeShared<TArray<TSharedPtr<FString>>>();
	SpeakerOptions->Empty();
	for (const FName& N : SpeakerNames)
		SpeakerOptions->Add(MakeShared<FString>(N.ToString()));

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
					// Editable combo — free type + dropdown suggestions
					SNew(SEditableTextBox)
					.Text(FText::FromName(Line.Speaker))
					.HintText(FText::FromString("Speaker name"))
					.OnTextCommitted_Lambda([this, &Page, LineIndex](
						const FText& T, ETextCommit::Type)
					{
						auto Ed = EditorPtr.Pin();
						if (!Ed) return;
						UConversationAsset* C = Ed->GetConversation();
						if (C && C->Pages.IsValidIndex(SelectedPageIndex)
							&& C->Pages[SelectedPageIndex].Lines.IsValidIndex(LineIndex))
						{
							C->Pages[SelectedPageIndex].Lines[LineIndex].Speaker =
								FName(*T.ToString());
							NotifyModified();
						}
					})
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
							UConversationAsset* C = Ed->GetConversation();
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
					UConversationAsset* C = Ed->GetConversation();
					if (C && C->Pages.IsValidIndex(SelectedPageIndex)
						&& C->Pages[SelectedPageIndex].Lines.IsValidIndex(LineIndex))
					{
						C->Pages[SelectedPageIndex].Lines[LineIndex].Text = T;
						NotifyModified();
					}
				})
			]

			// Sound asset picker + play button
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f,0.f,6.f,0.f)
				[ NB_Label("Sound") ]
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(SObjectPropertyEntryBox)
					.AllowedClass(USoundBase::StaticClass())
					.AllowClear(true)
					.ObjectPath_Lambda([this, LineIndex]() -> FString
					{
						auto Ed = EditorPtr.Pin();
						if (!Ed) return FString();
						UConversationAsset* C = Ed->GetConversation();
						if (C && C->Pages.IsValidIndex(SelectedPageIndex)
							&& C->Pages[SelectedPageIndex].Lines.IsValidIndex(LineIndex))
						{
							USoundBase* S = C->Pages[SelectedPageIndex].Lines[LineIndex].Sound;
							return S ? S->GetPathName() : FString();
						}
						return FString();
					})
					.OnObjectChanged_Lambda([this, LineIndex](const FAssetData& AssetData)
					{
						auto Ed = EditorPtr.Pin();
						if (!Ed) return;
						UConversationAsset* C = Ed->GetConversation();
						if (C && C->Pages.IsValidIndex(SelectedPageIndex)
							&& C->Pages[SelectedPageIndex].Lines.IsValidIndex(LineIndex))
						{
							if (AssetData.IsValid())
								C->Pages[SelectedPageIndex].Lines[LineIndex].Sound =
									Cast<USoundBase>(StaticLoadObject(
										USoundBase::StaticClass(), nullptr,
										*AssetData.GetObjectPathString()));
							else
								C->Pages[SelectedPageIndex].Lines[LineIndex].Sound = nullptr;
							NotifyModified();
						}
					})
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(4.f, 0.f, 0.f, 0.f)
				[
					SNew(SButton)
					.ButtonStyle(FAppStyle::Get(), "SimpleButton")
					.ToolTipText(FText::FromString("Preview this line's audio"))
					.OnClicked_Lambda([this, LineIndex]() -> FReply
					{
						auto Ed = EditorPtr.Pin();
						if (!Ed || !GEditor) return FReply::Handled();
						UConversationAsset* C = Ed->GetConversation();
						if (C && C->Pages.IsValidIndex(SelectedPageIndex)
							&& C->Pages[SelectedPageIndex].Lines.IsValidIndex(LineIndex))
						{
							USoundBase* Sound = C->Pages[SelectedPageIndex].Lines[LineIndex].Sound;
							if (Sound)
							{
								UAudioComponent* Comp = GEditor->ResetPreviewAudioComponent(Sound);
								if (Comp)
									Comp->Play();
							}
						}
						return FReply::Handled();
					})
					[
						SNew(SImage)
						.Image(FAppStyle::Get().GetBrush("Icons.Toolbar.Play"))
						.ColorAndOpacity(FSlateColor(FLinearColor(0.3f, 0.8f, 0.3f)))
					]
				]
			]

			// Expression -- which of the speaker's portraits this line shows.
			// Offered as a dropdown of the names that speaker actually declares, so
			// a writer never has to remember or guess one, plus free typing for a
			// name that has not been added to the registry yet.
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f,0.f,6.f,0.f)
				[ NB_Label("Face") ]
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(SEditableTextBox)
					.Text(FText::FromName(Line.Expression))
					.HintText(FText::FromString("(default portrait)"))
					.ToolTipText(FText::FromString(
						"Expression portrait for this line, e.g. Angry or Happy.\n"
						"Must match an expression name on this speaker in the Variable Registry.\n"
						"Leave empty for the speaker's default portrait."))
					.OnTextCommitted_Lambda([this, LineIndex](
						const FText& T, ETextCommit::Type)
					{
						auto Ed = EditorPtr.Pin();
						if (!Ed) return;
						UConversationAsset* C = Ed->GetConversation();
						if (C && C->Pages.IsValidIndex(SelectedPageIndex)
							&& C->Pages[SelectedPageIndex].Lines.IsValidIndex(LineIndex))
						{
							C->Pages[SelectedPageIndex].Lines[LineIndex].Expression =
								FName(*T.ToString().TrimStartAndEnd());
							NotifyModified();
						}
					})
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(4.f, 0.f, 0.f, 0.f)
				[
					SNew(SComboButton)
					.ToolTipText(FText::FromString("Pick from this speaker's expressions"))
					.ButtonContent()
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("\u25BE")))
						.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
					]
					.OnGetMenuContent_Lambda([this, LineIndex]()
					{
						FMenuBuilder Menu(true, nullptr);

						auto Ed = EditorPtr.Pin();
						UConversationAsset* C = Ed ? Ed->GetConversation() : nullptr;
						if (!C || !C->Pages.IsValidIndex(SelectedPageIndex)
							|| !C->Pages[SelectedPageIndex].Lines.IsValidIndex(LineIndex))
						{
							return Menu.MakeWidget();
						}

						const FName Speaker =
							C->Pages[SelectedPageIndex].Lines[LineIndex].Speaker;

						auto Apply = [this, LineIndex](FName NewExpression)
						{
							auto E = EditorPtr.Pin();
							if (!E) return;
							UConversationAsset* Conv = E->GetConversation();
							if (Conv && Conv->Pages.IsValidIndex(SelectedPageIndex)
								&& Conv->Pages[SelectedPageIndex].Lines.IsValidIndex(LineIndex))
							{
								Conv->Pages[SelectedPageIndex].Lines[LineIndex].Expression = NewExpression;
								NotifyModified();
								RebuildRightPanel();
							}
						};

						Menu.AddMenuEntry(
							FText::FromString(TEXT("(default portrait)")),
							FText::FromString(TEXT("Clear the expression and use the speaker's default.")),
							FSlateIcon(),
							FUIAction(FExecuteAction::CreateLambda([Apply]() { Apply(NAME_None); })));

						// Only the expressions this speaker actually declares.
						TArray<FName> Available;
						for (UNarrativeVariableRegistry* R : GetAllRegistries())
						{
							for (const FNB_SpeakerEntry& S : R->Speakers)
							{
								if (S.Name == Speaker)
								{
									TArray<FName> Keys;
									S.Expressions.GetKeys(Keys);
									for (const FName& K : Keys) { Available.AddUnique(K); }
								}
							}
						}
						Available.Sort(FNameLexicalLess());

						if (Available.Num() == 0)
						{
							Menu.AddMenuEntry(
								FText::FromString(FString::Printf(
									TEXT("'%s' has no expressions yet"),
									Speaker.IsNone() ? TEXT("(no speaker)") : *Speaker.ToString())),
								FText::FromString(TEXT("Add them on the speaker in the Variable Registry.")),
								FSlateIcon(),
								FUIAction());
						}
						else
						{
							Menu.BeginSection(NAME_None, FText::FromName(Speaker));
							for (const FName& Name : Available)
							{
								Menu.AddMenuEntry(
									FText::FromName(Name),
									FText::GetEmpty(),
									FSlateIcon(),
									FUIAction(FExecuteAction::CreateLambda([Apply, Name]() { Apply(Name); })));
							}
							Menu.EndSection();
						}

						return Menu.MakeWidget();
					})
				]
			]

			// Localization key
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f,0.f,6.f,0.f)
				[ NB_Label("Loc Key") ]
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(SEditableTextBox)
					.Text(FText::FromString(Line.LocalizationKey))
					.HintText(FText::FromString("e.g. CONV_Merchant_003 (optional)"))
					.ToolTipText(FText::FromString(
						"String table key for localization.\n"
						"If set, the runtime looks up this key in the 'NarrativeBridge' string table.\n"
						"Leave empty to use the authored Text directly."))
					.OnTextCommitted_Lambda([this, LineIndex](
						const FText& T, ETextCommit::Type)
					{
						auto Ed = EditorPtr.Pin();
						if (!Ed) return;
						UConversationAsset* C = Ed->GetConversation();
						if (C && C->Pages.IsValidIndex(SelectedPageIndex)
							&& C->Pages[SelectedPageIndex].Lines.IsValidIndex(LineIndex))
						{
							C->Pages[SelectedPageIndex].Lines[LineIndex].LocalizationKey =
								T.ToString().TrimStartAndEnd();
							NotifyModified();
						}
					})
				]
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
				UConversationAsset* C = Ed->GetConversation();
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
						UConversationAsset* C = Ed->GetConversation();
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
							UConversationAsset* C = Ed->GetConversation();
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
			.OnTextCommitted_Lambda([this](const FText& T, ETextCommit::Type)
			{
				auto Ed = EditorPtr.Pin();
				if (!Ed.IsValid()) return;
				UConversationAsset* Conv = Ed->GetConversation();
				if (!Conv || !Conv->Pages.IsValidIndex(SelectedPageIndex)) return;

				if (T.IsEmpty())
					Conv->Pages[SelectedPageIndex].Tags.Remove("require");
				else
					Conv->Pages[SelectedPageIndex].Tags.FindOrAdd("require") = T.ToString();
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

		// Reuse existing array so combo boxes holding a raw pointer don't dangle
		if (!VarOptions.IsValid())
			VarOptions = MakeShared<TArray<TSharedPtr<FString>>>();
		VarOptions->Empty();
		VarOptions->Add(MakeShared<FString>("(none)"));
		for (const FName& N : GetAllVariableNames())
			VarOptions->Add(MakeShared<FString>(N.ToString()));
		for (const FName& Q : GetAllQuestIds())
			VarOptions->Add(MakeShared<FString>(
				FString::Printf(TEXT("QuestState_%s"), *Q.ToString())));

		// Helper to find a matching option pointer by value
		auto FindOpt = [](const TArray<TSharedPtr<FString>>& Opts, const FString& Val) -> TSharedPtr<FString>
		{
			for (const auto& O : Opts)
				if (O.IsValid() && *O == Val) return O;
			return Opts.Num() > 0 ? Opts[0] : nullptr;
		};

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
				.InitiallySelectedItem(FindOpt(*VarOptions,
					Term.Variable.IsEmpty() ? TEXT("(none)") : Term.Variable))
				.OnGenerateWidget_Lambda([](TSharedPtr<FString> S)
				{
					return SNew(STextBlock)
						.Text(FText::FromString(*S))
						.Font(FAppStyle::Get().GetFontStyle("SmallFont"));
				})
				.OnSelectionChanged_Lambda([this, TermIdx](
					TSharedPtr<FString> Val, ESelectInfo::Type)
				{
					if (!Val) return;
					auto Ed = EditorPtr.Pin();
					if (!Ed.IsValid()) return;
					UConversationAsset* Conv = Ed->GetConversation();
					if (!Conv || !Conv->Pages.IsValidIndex(SelectedPageIndex)) return;
					TMap<FName, FString>& PageTags = Conv->Pages[SelectedPageIndex].Tags;

					// Re-parse fresh to avoid stale state
					const FString Current = PageTags.Contains("require")
						? PageTags["require"] : TEXT("");
					TArray<FConditionTerm> T = ParseCondition(Current);
					if (T.IsValidIndex(TermIdx))
						T[TermIdx].Variable = (*Val == "(none)") ? TEXT("") : *Val;
					const FString NewExpr = SerializeCondition(T);
					if (NewExpr.IsEmpty()) PageTags.Remove("require");
					else PageTags.FindOrAdd("require") = NewExpr;
					NotifyModified();
					// Defer rebuild to avoid destroying widgets mid-callback
					if (UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr)
						World->GetTimerManager().SetTimerForNextTick([this]() { RebuildRightPanel(); });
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
				.InitiallySelectedItem(FindOpt(OperatorOptions,
					Term.Operator.IsEmpty() ? TEXT("==") : Term.Operator))
				.OnGenerateWidget_Lambda([](TSharedPtr<FString> S)
				{
					return SNew(STextBlock)
						.Text(FText::FromString(*S))
						.Font(FAppStyle::Get().GetFontStyle("SmallFont"));
				})
				.OnSelectionChanged_Lambda([this, TermIdx](
					TSharedPtr<FString> Val, ESelectInfo::Type)
				{
					if (!Val) return;
					auto Ed = EditorPtr.Pin();
					if (!Ed.IsValid()) return;
					UConversationAsset* Conv = Ed->GetConversation();
					if (!Conv || !Conv->Pages.IsValidIndex(SelectedPageIndex)) return;

					// Re-parse fresh to avoid stale state
					TMap<FName, FString>& PageTags = Conv->Pages[SelectedPageIndex].Tags;
					const FString Current = PageTags.Contains("require")
						? PageTags["require"] : TEXT("");
					TArray<FConditionTerm> T = ParseCondition(Current);
					if (T.IsValidIndex(TermIdx))
						T[TermIdx].Operator = *Val;
					PageTags.FindOrAdd("require") = SerializeCondition(T);
					NotifyModified();
					if (UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr)
						World->GetTimerManager().SetTimerForNextTick([this]() { RebuildRightPanel(); });
				})
				[
					SNew(STextBlock)
					.Text(FText::FromString(Term.Operator.IsEmpty() ? TEXT("==") : Term.Operator))
					.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
				]
			];

			// Value
			TermRow->AddSlot().FillWidth(0.3f).Padding(2.f, 0.f)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromString(Term.Value))
				.HintText(FText::FromString("value"))
				.OnTextCommitted_Lambda([this, TermIdx](
					const FText& T, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed.IsValid()) return;
					UConversationAsset* Conv = Ed->GetConversation();
					if (!Conv || !Conv->Pages.IsValidIndex(SelectedPageIndex)) return;

					// Re-parse fresh to avoid stale state
					TMap<FName, FString>& PageTags = Conv->Pages[SelectedPageIndex].Tags;
					const FString Current = PageTags.Contains("require")
						? PageTags["require"] : TEXT("");
					TArray<FConditionTerm> Ts = ParseCondition(Current);
					if (Ts.IsValidIndex(TermIdx))
						Ts[TermIdx].Value = T.ToString();
					PageTags.FindOrAdd("require") = SerializeCondition(Ts);
					NotifyModified();
				})
			];

			// Remove term
			TermRow->AddSlot().AutoWidth().Padding(2.f, 0.f)
			[
				SNew(SButton)
				.ButtonStyle(FAppStyle::Get(), "SimpleButton")
				.OnClicked_Lambda([this, TermIdx]() -> FReply
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed.IsValid()) return FReply::Handled();
					UConversationAsset* Conv = Ed->GetConversation();
					if (!Conv || !Conv->Pages.IsValidIndex(SelectedPageIndex)) return FReply::Handled();

					// Re-parse fresh to avoid stale captured state
					TMap<FName, FString>& PageTags = Conv->Pages[SelectedPageIndex].Tags;
					const FString Current = PageTags.Contains("require")
						? PageTags["require"] : TEXT("");
					TArray<FConditionTerm> T = ParseCondition(Current);
					if (T.IsValidIndex(TermIdx))
						T.RemoveAt(TermIdx);
					const FString NewExpr = SerializeCondition(T);
					if (NewExpr.IsEmpty()) PageTags.Remove("require");
					else PageTags.FindOrAdd("require") = NewExpr;
					NotifyModified();
					if (UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr)
						World->GetTimerManager().SetTimerForNextTick([this]() { RebuildRightPanel(); });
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
				.OnClicked_Lambda([this]() -> FReply
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed.IsValid()) return FReply::Handled();
					UConversationAsset* Conv = Ed->GetConversation();
					if (!Conv || !Conv->Pages.IsValidIndex(SelectedPageIndex)) return FReply::Handled();

					// Re-parse current expression fresh (not stale captured copy)
					const FString Current = Conv->Pages[SelectedPageIndex].Tags.Contains("require")
						? Conv->Pages[SelectedPageIndex].Tags["require"] : TEXT("");
					TArray<FConditionTerm> T = ParseCondition(Current);
					FConditionTerm New; New.bIsOr = false;
					T.Add(New);
					Conv->Pages[SelectedPageIndex].Tags.FindOrAdd("require") = SerializeCondition(T);
					NotifyModified();
					if (UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr)
						World->GetTimerManager().SetTimerForNextTick([this]() { RebuildRightPanel(); });
					return FReply::Handled();
				})
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton)
				.Text(FText::FromString("+ OR"))
				.ButtonStyle(FAppStyle::Get(), "SimpleButton")
				.OnClicked_Lambda([this]() -> FReply
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed.IsValid()) return FReply::Handled();
					UConversationAsset* Conv = Ed->GetConversation();
					if (!Conv || !Conv->Pages.IsValidIndex(SelectedPageIndex)) return FReply::Handled();

					const FString Current = Conv->Pages[SelectedPageIndex].Tags.Contains("require")
						? Conv->Pages[SelectedPageIndex].Tags["require"] : TEXT("");
					TArray<FConditionTerm> T = ParseCondition(Current);
					FConditionTerm New; New.bIsOr = true;
					T.Add(New);
					Conv->Pages[SelectedPageIndex].Tags.FindOrAdd("require") = SerializeCondition(T);
					NotifyModified();
					if (UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr)
						World->GetTimerManager().SetTimerForNextTick([this]() { RebuildRightPanel(); });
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

	// Go To — rebuild page options (stored as member so combo box pointer stays valid)
	const FString CurrentGoto = Tags.Contains("goto") ? *Tags.Find("goto") : TEXT("");
	if (!PageOptions.IsValid())
		PageOptions = MakeShared<TArray<TSharedPtr<FString>>>();
	PageOptions->Empty();
	PageOptions->Add(MakeShared<FString>(TEXT("(none)")));
	for (const FString& P : GetAllPageIds())
		PageOptions->Add(MakeShared<FString>(P));

	auto FindPageOpt = [](const TArray<TSharedPtr<FString>>& Opts, const FString& Val) -> TSharedPtr<FString>
	{
		for (const auto& O : Opts)
			if (O.IsValid() && *O == Val) return O;
		return Opts.Num() > 0 ? Opts[0] : nullptr;
	};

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
			.OptionsSource(PageOptions.Get())
			.InitiallySelectedItem(FindPageOpt(*PageOptions,
				CurrentGoto.IsEmpty() ? TEXT("(none)") : CurrentGoto))
			.OnGenerateWidget_Lambda([](TSharedPtr<FString> S)
			{
				return SNew(STextBlock)
					.Text(FText::FromString(*S))
					.Font(FAppStyle::Get().GetFontStyle("SmallFont"));
			})
			.OnSelectionChanged_Lambda([this, &Tags](
				TSharedPtr<FString> Val, ESelectInfo::Type)
			{
				if (!Val || *Val == TEXT("(none)")) Tags.Remove("goto");
				else Tags.FindOrAdd("goto") = *Val;
				NotifyModified();
				if (UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr)
					World->GetTimerManager().SetTimerForNextTick([this]() { RebuildRightPanel(); });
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
		// Preserve placeholder terms so the UI can display and edit them
		const FString Var = T.Variable.IsEmpty() ? TEXT("_") : T.Variable;
		if (!Result.IsEmpty())
			Result += T.bIsOr ? TEXT(" || ") : TEXT(" && ");
		Result += Var + T.Operator + T.Value;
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
	for (UNarrativeVariableRegistry* R : GetAllRegistries())
		for (const FNB_SpeakerEntry& E : R->Speakers)
			if (E.IsValid()) Names.AddUnique(E.Name);
	return Names;
}

TArray<FString> SConversationCrafterWidget::GetAllPageIds() const
{
	TArray<FString> Ids;
	auto Ed = EditorPtr.Pin();
	if (!Ed) return Ids;
	UConversationAsset* C = Ed->GetConversation();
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
	UConversationAsset* C = Ed->GetConversation();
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
	UConversationAsset* C = Ed->GetConversation();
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
		UConversationAsset* C = Ed->GetConversation();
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
	UConversationAsset* C = Ed->GetConversation();
	if (C) C->MarkPackageDirty();
}

void SConversationCrafterWidget::RefreshFromAsset()
{
	// Rebuild page list
	if (!PageListBox.IsValid()) return;
	auto Ed = EditorPtr.Pin();
	if (!Ed) return;
	UConversationAsset* C = Ed->GetConversation();
	if (!C) return;

	PageListBox->ClearChildren();
	for (int32 i = 0; i < C->Pages.Num(); i++)
		PageListBox->AddSlot().AutoHeight()
		[ BuildPageListItem(C->Pages[i], i) ];

	RebuildRightPanel();
}