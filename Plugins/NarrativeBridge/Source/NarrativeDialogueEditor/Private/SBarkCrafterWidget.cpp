// Copyright Jacob Siler. All rights reserved.

#include "SBarkCrafterWidget.h"
#include "BarkSetEditor.h"
#include "NarrativeTTSManager.h"
#include "ISettingsModule.h"
#include "Misc/MessageDialog.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include "PropertyCustomizationHelpers.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Sound/SoundBase.h"
#include "Components/AudioComponent.h"
#include "Editor.h"

// ── Registry Helpers ─────────────────────────────────────────────────────────

TArray<UNarrativeVariableRegistry*> SBarkCrafterWidget::GetAllRegistries() const
{
	TArray<UNarrativeVariableRegistry*> Result;
	FAssetRegistryModule& ARM = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	TArray<FAssetData> Assets;
	ARM.Get().GetAssetsByClass(UNarrativeVariableRegistry::StaticClass()->GetClassPathName(), Assets, true);
	for (const FAssetData& AD : Assets)
	{
		if (UNarrativeVariableRegistry* R = Cast<UNarrativeVariableRegistry>(AD.GetAsset()))
			Result.Add(R);
	}
	return Result;
}

TArray<FName> SBarkCrafterWidget::GetAllVariableNames() const
{
	TArray<FName> Names;
	for (const UNarrativeVariableRegistry* R : GetAllRegistries())
		for (const FNB_VariableEntry& V : R->Variables)
			Names.AddUnique(V.Name);
	return Names;
}

TArray<FName> SBarkCrafterWidget::GetAllQuestIds() const
{
	TArray<FName> Ids;
	for (const UNarrativeVariableRegistry* R : GetAllRegistries())
		for (const FNB_QuestEntry& Q : R->Quests)
			Ids.AddUnique(Q.QuestId);
	return Ids;
}

// ── Construction ─────────────────────────────────────────────────────────────

void SBarkCrafterWidget::Construct(const FArguments& InArgs)
{
	EditorPtr = InArgs._Editor;

	ChildSlot
	[
		SAssignNew(RootBox, SVerticalBox)

		// Set-level header
		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[
			BuildSetHeader()
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[
			SNew(SSeparator)
		]

		// Split view
		+ SVerticalBox::Slot().FillHeight(1.0f)
		[
			SNew(SSplitter)
			.Orientation(Orient_Horizontal)

			+ SSplitter::Slot().Value(0.30f)
			[
				BuildLeftPanel()
			]

			+ SSplitter::Slot().Value(0.70f)
			[
				BuildRightPanel()
			]
		]
	];

	RebuildRightPanel();
}

// ── Set-Level Header ─────────────────────────────────────────────────────────

TSharedRef<SWidget> SBarkCrafterWidget::BuildSetHeader()
{
	auto Editor = EditorPtr.Pin();
	UBarkSet* Set = Editor.IsValid() ? Editor->GetBarkSet() : nullptr;

	return SNew(SVerticalBox)
		// Speaker
		+ SVerticalBox::Slot().AutoHeight().Padding(2)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)
			[
				SNew(STextBlock)
				.Text(FText::FromString("Speaker:"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f)
			[
				SNew(SEditableTextBox)
				.Text(Set ? FText::FromName(Set->Speaker) : FText::GetEmpty())
				.HintText(FText::FromString("Character name (must match NVR speaker for TTS)"))
				.ToolTipText(FText::FromString(
					"The speaker/character who delivers these barks.\n"
					"Must match a Speaker entry in your NVR to use TTS voice generation."))
				.OnTextCommitted_Lambda([this](const FText& Text, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed.IsValid()) return;
					UBarkSet* S = Ed->GetBarkSet();
					if (!S) return;
					S->Speaker = FName(*Text.ToString());
					NotifyModified();
				})
			]
		]

		// Trigger Event
		+ SVerticalBox::Slot().AutoHeight().Padding(2)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)
			[
				SNew(STextBlock)
				.Text(FText::FromString("Trigger Event:"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f)
			[
				SNew(SEditableTextBox)
				.Text(Set ? FText::FromName(Set->TriggerEventKey) : FText::GetEmpty())
				.HintText(FText::FromString("(None — manual trigger only)"))
				.OnTextCommitted_Lambda([this](const FText& Text, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed.IsValid()) return;
					UBarkSet* S = Ed->GetBarkSet();
					if (!S) return;
					S->TriggerEventKey = FName(*Text.ToString());
					NotifyModified();
				})
			]
		];
}

// ── Left Panel: Entry List ───────────────────────────────────────────────────

TSharedRef<SWidget> SBarkCrafterWidget::BuildLeftPanel()
{
	TSharedRef<SVerticalBox> Panel = SNew(SVerticalBox)

		+ SVerticalBox::Slot().FillHeight(1.0f)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()
			[
				SAssignNew(EntryListBox, SVerticalBox)
			]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[
			SNew(SButton)
			.Text(FText::FromString("+ Add Entry"))
			.HAlign(HAlign_Center)
			.OnClicked_Lambda([this]()
			{
				OnAddEntry();
				return FReply::Handled();
			})
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[
			SNew(SButton)
			.Text(FText::FromString("Generate Voice Audio"))
			.HAlign(HAlign_Center)
			.ToolTipText(FText::FromString(
				"Generate TTS audio for all bark entries.\n"
				"The BarkSet must have a Speaker set, and that speaker\n"
				"must have a TTS provider and VoiceId configured in the NVR."))
			.OnClicked_Lambda([this]() -> FReply
			{
				auto Ed = EditorPtr.Pin();
				if (!Ed) return FReply::Handled();
				UBarkSet* Set = Ed->GetBarkSet();
				if (!Set) return FReply::Handled();

				FNarrativeTTSManager::GenerateAudioForBarkSet(Set,
					[this](int32 NumGenerated)
					{
						FString Msg = NumGenerated > 0
							? FString::Printf(TEXT("TTS complete: %d bark(s) generated."), NumGenerated)
							: TEXT("TTS: 0 barks generated. Check Output Log (Window > Developer Tools > Output Log) for details.");
						FNotificationInfo Info(FText::FromString(Msg));
						Info.ExpireDuration = NumGenerated > 0 ? 5.f : 8.f;
						Info.bFireAndForget = true;
						FSlateNotificationManager::Get().AddNotification(Info);

						// Refresh the craft tab so sound pickers show the new assets
						RebuildLeftPanel();
						RebuildRightPanel();
					});

				return FReply::Handled();
			})
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(4.f, 0.f)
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

	RebuildLeftPanel();
	return Panel;
}

TSharedRef<SWidget> SBarkCrafterWidget::BuildEntryListItem(int32 Index)
{
	auto Editor = EditorPtr.Pin();
	UBarkSet* Set = Editor.IsValid() ? Editor->GetBarkSet() : nullptr;
	if (!Set || !Set->Entries.IsValidIndex(Index))
		return SNew(SBox);

	const FNB_BarkEntry& E = Set->Entries[Index];
	const bool bSelected = (Index == SelectedEntryIndex);
	const FString Preview = E.Text.ToString().Left(40);
	const FString Condition = E.Tags.Contains(FName("require"))
		? E.Tags[FName("require")].Left(30)
		: TEXT("(always)");

	return SNew(SBorder)
		.BorderBackgroundColor(bSelected ? FLinearColor(0.15f, 0.35f, 0.55f, 1.f) : FLinearColor(0.04f, 0.04f, 0.04f, 1.f))
		.Padding(6)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("P%d W%d"), E.Priority, E.Weight)))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 8))
					.ColorAndOpacity(FSlateColor(FLinearColor(0.9f, 0.6f, 0.2f)))
				]
				+ SHorizontalBox::Slot().FillWidth(1.0f)
				[
					SNew(SButton)
					.ButtonStyle(FCoreStyle::Get(), "NoBorder")
					.OnClicked_Lambda([this, Index]()
					{
						OnSelectEntry(Index);
						return FReply::Handled();
					})
					[
						SNew(STextBlock)
						.Text(FText::FromString(Preview.IsEmpty() ? TEXT("(empty)") : *Preview))
					]
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SButton)
					.Text(FText::FromString(TEXT("^")))
					.IsEnabled(Index > 0)
					.OnClicked_Lambda([this, Index]()
					{
						OnMoveEntry(Index, -1);
						return FReply::Handled();
					})
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SButton)
					.Text(FText::FromString(TEXT("v")))
					.OnClicked_Lambda([this, Index]()
					{
						OnMoveEntry(Index, 1);
						return FReply::Handled();
					})
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SButton)
					.Text(FText::FromString("X"))
					.OnClicked_Lambda([this, Index]()
					{
						OnDeleteEntry(Index);
						return FReply::Handled();
					})
				]
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock)
				.Text(FText::FromString(Condition))
				.Font(FCoreStyle::GetDefaultFontStyle("Italic", 8))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.5f, 0.5f, 0.5f)))
			]
		];
}

// ── Right Panel: Entry Detail ────────────────────────────────────────────────

TSharedRef<SWidget> SBarkCrafterWidget::BuildRightPanel()
{
	return SNew(SScrollBox)
		+ SScrollBox::Slot()
		[
			SAssignNew(RightPanelBox, SVerticalBox)
		];
}

TSharedRef<SWidget> SBarkCrafterWidget::BuildEntryDetail(int32 Index)
{
	auto Editor = EditorPtr.Pin();
	UBarkSet* Set = Editor.IsValid() ? Editor->GetBarkSet() : nullptr;
	if (!Set || !Set->Entries.IsValidIndex(Index))
		return SNew(STextBlock).Text(FText::FromString("Select an entry to edit."));

	FNB_BarkEntry& E = Set->Entries[Index];

	auto MakeLabel = [](const FString& Label) -> TSharedRef<SWidget>
	{
		return SNew(STextBlock)
			.Text(FText::FromString(Label))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10));
	};

	return SNew(SVerticalBox)

		// ── Text ──
		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[ MakeLabel("Text") ]
		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[
			SNew(SBox).MinDesiredHeight(60)
			[
				SNew(SMultiLineEditableTextBox)
				.Text(E.Text)
				.OnTextCommitted_Lambda([this, Index](const FText& Text, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed.IsValid()) return;
					UBarkSet* S = Ed->GetBarkSet();
					if (S && S->Entries.IsValidIndex(Index))
					{
						S->Entries[Index].Text = Text;
						NotifyModified();
					}
				})
			]
		]

		// ── Localization Key ──
		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[ MakeLabel("Loc Key") ]
		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[
			SNew(SEditableTextBox)
			.Text(FText::FromString(E.LocalizationKey))
			.HintText(FText::FromString("e.g. BARK_Guard_007 (optional)"))
			.ToolTipText(FText::FromString(
				"String table key for localization.\n"
				"If set, the runtime looks up this key in the 'NarrativeBridge' string table.\n"
				"Leave empty to use the authored Text directly."))
			.OnTextCommitted_Lambda([this, Index](const FText& Text, ETextCommit::Type)
			{
				auto Ed = EditorPtr.Pin();
				if (!Ed.IsValid()) return;
				UBarkSet* S = Ed->GetBarkSet();
				if (S && S->Entries.IsValidIndex(Index))
				{
					S->Entries[Index].LocalizationKey = Text.ToString().TrimStartAndEnd();
					NotifyModified();
				}
			})
		]

		// ── Sound ──
		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[ MakeLabel("Sound") ]
		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f)
			[
				SNew(SObjectPropertyEntryBox)
				.AllowedClass(USoundBase::StaticClass())
				.AllowClear(true)
				.ObjectPath_Lambda([this, Index]() -> FString
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed.IsValid()) return FString();
					UBarkSet* S = Ed->GetBarkSet();
					if (S && S->Entries.IsValidIndex(Index) && S->Entries[Index].Sound)
						return S->Entries[Index].Sound->GetPathName();
					return FString();
				})
				.OnObjectChanged_Lambda([this, Index](const FAssetData& AssetData)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed.IsValid()) return;
					UBarkSet* S = Ed->GetBarkSet();
					if (S && S->Entries.IsValidIndex(Index))
					{
						if (AssetData.IsValid())
							S->Entries[Index].Sound = Cast<USoundBase>(
								StaticLoadObject(USoundBase::StaticClass(), nullptr,
									*AssetData.GetObjectPathString()));
						else
							S->Entries[Index].Sound = nullptr;
						NotifyModified();
					}
				})
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(4.f, 0.f, 0.f, 0.f)
			[
				SNew(SButton)
				.ButtonStyle(FCoreStyle::Get(), "NoBorder")
				.ToolTipText(FText::FromString("Preview this bark's audio"))
				.OnClicked_Lambda([this, Index]() -> FReply
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed.IsValid() || !GEditor) return FReply::Handled();
					UBarkSet* S = Ed->GetBarkSet();
					if (S && S->Entries.IsValidIndex(Index) && S->Entries[Index].Sound)
					{
						UAudioComponent* Comp = GEditor->ResetPreviewAudioComponent(S->Entries[Index].Sound);
						if (Comp)
							Comp->Play();
					}
					return FReply::Handled();
				})
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString(TEXT("\u25B6"))))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
					.ColorAndOpacity(FSlateColor(FLinearColor(0.3f, 0.8f, 0.3f)))
				]
			]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[ SNew(SSeparator) ]

		// ── Priority / Weight / Cooldown / MaxPlays in a row ──
		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(2)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight() [ MakeLabel("Priority") ]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SSpinBox<int32>)
					.Value(E.Priority)
					.MinValue(-100).MaxValue(100)
					.OnValueCommitted_Lambda([this, Index](int32 Val, ETextCommit::Type)
					{
						auto Ed = EditorPtr.Pin();
						if (!Ed.IsValid()) return;
						UBarkSet* S = Ed->GetBarkSet();
						if (S && S->Entries.IsValidIndex(Index))
						{
							S->Entries[Index].Priority = Val;
							NotifyModified();
							RebuildLeftPanel();
						}
					})
				]
			]

			+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(2)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight() [ MakeLabel("Weight") ]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SSpinBox<int32>)
					.Value(E.Weight)
					.MinValue(1).MaxValue(100)
					.OnValueCommitted_Lambda([this, Index](int32 Val, ETextCommit::Type)
					{
						auto Ed = EditorPtr.Pin();
						if (!Ed.IsValid()) return;
						UBarkSet* S = Ed->GetBarkSet();
						if (S && S->Entries.IsValidIndex(Index))
						{
							S->Entries[Index].Weight = Val;
							NotifyModified();
							RebuildLeftPanel();
						}
					})
				]
			]

			+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(2)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight() [ MakeLabel("Cooldown (s)") ]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SSpinBox<float>)
					.Value(E.CooldownSeconds)
					.MinValue(0.f).MaxValue(3600.f)
					.OnValueCommitted_Lambda([this, Index](float Val, ETextCommit::Type)
					{
						auto Ed = EditorPtr.Pin();
						if (!Ed.IsValid()) return;
						UBarkSet* S = Ed->GetBarkSet();
						if (S && S->Entries.IsValidIndex(Index))
						{
							S->Entries[Index].CooldownSeconds = Val;
							NotifyModified();
						}
					})
				]
			]

			+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(2)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight() [ MakeLabel("Max Plays (0=Inf)") ]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SSpinBox<int32>)
					.Value(E.MaxPlays)
					.MinValue(0).MaxValue(9999)
					.OnValueCommitted_Lambda([this, Index](int32 Val, ETextCommit::Type)
					{
						auto Ed = EditorPtr.Pin();
						if (!Ed.IsValid()) return;
						UBarkSet* S = Ed->GetBarkSet();
						if (S && S->Entries.IsValidIndex(Index))
						{
							S->Entries[Index].MaxPlays = Val;
							NotifyModified();
						}
					})
				]
			]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[ SNew(SSeparator) ]

		// ── Condition (require tag) ──
		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[ MakeLabel("Condition (require)") ]
		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[
			SNew(SEditableTextBox)
			.Text(FText::FromString(E.Tags.Contains(FName("require")) ? E.Tags[FName("require")] : TEXT("")))
			.HintText(FText::FromString("e.g. QuestState_FindRing==Started && HasMet==true"))
			.OnTextCommitted_Lambda([this, Index](const FText& Text, ETextCommit::Type)
			{
				auto Ed = EditorPtr.Pin();
				if (!Ed.IsValid()) return;
				UBarkSet* S = Ed->GetBarkSet();
				if (!S || !S->Entries.IsValidIndex(Index)) return;

				const FString Val = Text.ToString().TrimStartAndEnd();
				if (Val.IsEmpty())
					S->Entries[Index].Tags.Remove(FName("require"));
				else
					S->Entries[Index].Tags.Add(FName("require"), Val);
				NotifyModified();
				RebuildLeftPanel();
			})
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[ SNew(SSeparator) ]

		// ── Extra Tags ──
		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[ MakeLabel("Extra Tags") ]
		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[
			BuildTagEditor(Index)
		];
}

TSharedRef<SWidget> SBarkCrafterWidget::BuildTagEditor(int32 EntryIndex)
{
	auto Editor = EditorPtr.Pin();
	UBarkSet* Set = Editor.IsValid() ? Editor->GetBarkSet() : nullptr;
	if (!Set || !Set->Entries.IsValidIndex(EntryIndex))
	{
		return SNew(SBox);
	}

	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);

	// Snapshot the keys: the row callbacks mutate the map, and iterating it live while
	// a callback erases from it is not safe.
	TArray<FName> Keys;
	Set->Entries[EntryIndex].Tags.GetKeys(Keys);
	Keys.Sort(FNameLexicalLess());

	for (const FName& Key : Keys)
	{
		if (Key == FName("require")) continue;

		const FString CurrentValue = Set->Entries[EntryIndex].Tags[Key];

		Box->AddSlot().AutoHeight().Padding(2)
		[
			SNew(SHorizontalBox)

			// ---- Tag key (was a read-only STextBlock) ----
			+ SHorizontalBox::Slot().FillWidth(0.3f).Padding(2)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromName(Key))
				.ToolTipText(FText::FromString(TEXT("Tag key. Clear it to remove this tag.")))
				.OnTextCommitted_Lambda([this, EntryIndex, Key]
					(const FText& NewText, ETextCommit::Type)
				{
					const FName NewKey = FName(*NewText.ToString().TrimStartAndEnd());
					if (NewKey == Key) return;

					auto Ed = EditorPtr.Pin();
					if (!Ed.IsValid()) return;
					UBarkSet* S = Ed->GetBarkSet();
					if (!S || !S->Entries.IsValidIndex(EntryIndex)) return;

					TMap<FName, FString>& Map = S->Entries[EntryIndex].Tags;
					const FString* Existing = Map.Find(Key);
					if (!Existing) return;

					if (NewKey.IsNone())
					{
						Map.Remove(Key);
					}
					else if (Map.Contains(NewKey))
					{
						// Two-arg form: the titled overload is UE 5.3+.
						FMessageDialog::Open(EAppMsgType::Ok,
							FText::FromString(FString::Printf(
								TEXT("Narrative Bridge - Duplicate Tag\n\n")
								TEXT("This bark already has a tag called '%s'.\n\n")
								TEXT("Each tag key can only appear once."),
								*NewKey.ToString())));
					}
					else
					{
						const FString Value = *Existing;
						Map.Remove(Key);
						Map.Add(NewKey, Value);
					}

					NotifyModified();
					RebuildRightPanel();
				})
			]

			// ---- Tag value: previously had no commit handler, so edits were discarded ----
			+ SHorizontalBox::Slot().FillWidth(0.6f).Padding(2)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromString(CurrentValue))
				.OnTextCommitted_Lambda([this, EntryIndex, Key]
					(const FText& NewText, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed.IsValid()) return;
					UBarkSet* S = Ed->GetBarkSet();
					if (!S || !S->Entries.IsValidIndex(EntryIndex)) return;

					if (FString* Value = S->Entries[EntryIndex].Tags.Find(Key))
					{
						*Value = NewText.ToString();
						NotifyModified();
					}
				})
			]

			// ---- Remove ----
			+ SHorizontalBox::Slot().AutoWidth().Padding(2).VAlign(VAlign_Center)
			[
				SNew(SButton)
				.Text(FText::FromString(TEXT("X")))
				.ToolTipText(FText::FromString(TEXT("Remove this tag")))
				.OnClicked_Lambda([this, EntryIndex, Key]() -> FReply
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed.IsValid()) return FReply::Handled();
					UBarkSet* S = Ed->GetBarkSet();
					if (S && S->Entries.IsValidIndex(EntryIndex))
					{
						S->Entries[EntryIndex].Tags.Remove(Key);
						NotifyModified();
						RebuildRightPanel();
					}
					return FReply::Handled();
				})
			]
		];
	}

	// There was no add button at all, so any tag beyond "require" was unreachable
	// unless AI generation happened to create it.
	Box->AddSlot().AutoHeight().Padding(2)
	[
		SNew(SButton)
		.Text(FText::FromString(TEXT("+ Add Tag")))
		.ButtonStyle(FCoreStyle::Get(), "NoBorder")
		.OnClicked_Lambda([this, EntryIndex]() -> FReply
		{
			auto Ed = EditorPtr.Pin();
			if (!Ed.IsValid()) return FReply::Handled();
			UBarkSet* S = Ed->GetBarkSet();
			if (S && S->Entries.IsValidIndex(EntryIndex))
			{
				TMap<FName, FString>& Map = S->Entries[EntryIndex].Tags;

				FName NewKey(TEXT("NewTag"));
				int32 Suffix = 2;
				while (Map.Contains(NewKey))
				{
					NewKey = FName(*FString::Printf(TEXT("NewTag%d"), Suffix++));
				}

				Map.Add(NewKey, FString());
				NotifyModified();
				RebuildRightPanel();
			}
			return FReply::Handled();
		})
	];

	return Box;
}

// ── Actions ──────────────────────────────────────────────────────────────────

void SBarkCrafterWidget::OnAddEntry()
{
	auto Editor = EditorPtr.Pin();
	if (!Editor.IsValid()) return;
	UBarkSet* Set = Editor->GetBarkSet();
	if (!Set) return;

	FNB_BarkEntry NewEntry;
	NewEntry.Text = FText::FromString("New bark line...");
	Set->Entries.Add(NewEntry);
	SelectedEntryIndex = Set->Entries.Num() - 1;
	NotifyModified();
	RebuildLeftPanel();
	RebuildRightPanel();
}

void SBarkCrafterWidget::OnDeleteEntry(int32 Index)
{
	auto Editor = EditorPtr.Pin();
	if (!Editor.IsValid()) return;
	UBarkSet* Set = Editor->GetBarkSet();
	if (!Set || !Set->Entries.IsValidIndex(Index)) return;

	Set->Entries.RemoveAt(Index);
	if (SelectedEntryIndex >= Set->Entries.Num())
		SelectedEntryIndex = FMath::Max(0, Set->Entries.Num() - 1);
	NotifyModified();
	RebuildLeftPanel();
	RebuildRightPanel();
}

void SBarkCrafterWidget::OnSelectEntry(int32 Index)
{
	SelectedEntryIndex = Index;
	RebuildLeftPanel();
	RebuildRightPanel();
}

void SBarkCrafterWidget::OnMoveEntry(int32 Index, int32 Direction)
{
	auto Editor = EditorPtr.Pin();
	if (!Editor.IsValid()) return;
	UBarkSet* Set = Editor->GetBarkSet();
	if (!Set) return;

	const int32 NewIndex = Index + Direction;
	if (!Set->Entries.IsValidIndex(Index) || !Set->Entries.IsValidIndex(NewIndex)) return;

	Set->Entries.Swap(Index, NewIndex);
	SelectedEntryIndex = NewIndex;
	NotifyModified();
	RebuildLeftPanel();
	RebuildRightPanel();
}

void SBarkCrafterWidget::NotifyModified()
{
	auto Editor = EditorPtr.Pin();
	if (!Editor.IsValid()) return;
	UBarkSet* Set = Editor->GetBarkSet();
	if (Set) Set->MarkPackageDirty();
}

void SBarkCrafterWidget::RebuildLeftPanel()
{
	if (!EntryListBox.IsValid()) return;
	EntryListBox->ClearChildren();

	auto Editor = EditorPtr.Pin();
	UBarkSet* Set = Editor.IsValid() ? Editor->GetBarkSet() : nullptr;
	if (!Set) return;

	for (int32 i = 0; i < Set->Entries.Num(); ++i)
	{
		EntryListBox->AddSlot().AutoHeight().Padding(2)
		[
			BuildEntryListItem(i)
		];
	}
}

void SBarkCrafterWidget::RebuildRightPanel()
{
	if (!RightPanelBox.IsValid()) return;
	RightPanelBox->ClearChildren();

	RightPanelBox->AddSlot().AutoHeight()
	[
		BuildEntryDetail(SelectedEntryIndex)
	];
}

void SBarkCrafterWidget::RefreshFromAsset()
{
	SelectedEntryIndex = 0;
	RebuildLeftPanel();
	RebuildRightPanel();
}
