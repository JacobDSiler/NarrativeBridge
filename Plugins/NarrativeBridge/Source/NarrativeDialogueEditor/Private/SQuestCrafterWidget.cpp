// Copyright Jacob Siler. All rights reserved.

#include "SQuestCrafterWidget.h"
#include "QuestEditor.h"
#include "NarrativeGameContext.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/MessageDialog.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

static TSharedRef<SWidget> QLabel(const FString& Text)
{
	return SNew(STextBlock)
		.Text(FText::FromString(Text))
		.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10));
}

// ── Construct ────────────────────────────────────────────────────────────────

void SQuestCrafterWidget::Construct(const FArguments& InArgs)
{
	EditorPtr = InArgs._Editor;

	ChildSlot
	[
		SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[ BuildQuestHeader() ]

		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[ SNew(SSeparator) ]

		+ SVerticalBox::Slot().FillHeight(1.0f)
		[
			SNew(SSplitter).Orientation(Orient_Horizontal)
			+ SSplitter::Slot().Value(0.30f) [ BuildLeftPanel() ]
			+ SSplitter::Slot().Value(0.70f) [ BuildRightPanel() ]
		]
	];

	RebuildLeftPanel();
	RebuildRightPanel();
}

// ── Quest Header ─────────────────────────────────────────────────────────────

TSharedRef<SWidget> SQuestCrafterWidget::BuildQuestHeader()
{
	auto Editor = EditorPtr.Pin();
	UQuestAsset* Q = Editor.IsValid() ? Editor->GetQuest() : nullptr;

	return SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight().Padding(2)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(0.5f).Padding(2)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight() [ QLabel("Quest ID") ]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SEditableTextBox)
					.Text(Q ? FText::FromName(Q->QuestId) : FText::GetEmpty())
					.OnTextCommitted_Lambda([this](const FText& Text, ETextCommit::Type)
					{
						auto Ed = EditorPtr.Pin();
						if (!Ed.IsValid()) return;
						if (UQuestAsset* QA = Ed->GetQuest())
						{
							QA->QuestId = FName(*Text.ToString());
							NotifyModified();
						}
					})
				]
			]
			+ SHorizontalBox::Slot().FillWidth(0.5f).Padding(2)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight() [ QLabel("Quest Giver") ]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SEditableTextBox)
					.Text(Q ? FText::FromName(Q->QuestGiver) : FText::GetEmpty())
					.HintText(FText::FromString("NPC name (e.g. Stanton)"))
					.OnTextCommitted_Lambda([this](const FText& Text, ETextCommit::Type)
					{
						auto Ed = EditorPtr.Pin();
						if (!Ed.IsValid()) return;
						if (UQuestAsset* QA = Ed->GetQuest())
						{
							QA->QuestGiver = FName(*Text.ToString());
							NotifyModified();
						}
					})
				]
			]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(2)
		[ QLabel("Display Name") ]
		+ SVerticalBox::Slot().AutoHeight().Padding(2)
		[
			SNew(SEditableTextBox)
			.Text(Q ? Q->DisplayName : FText::GetEmpty())
			.HintText(FText::FromString("e.g. The Lost Ring"))
			.OnTextCommitted_Lambda([this](const FText& Text, ETextCommit::Type)
			{
				auto Ed = EditorPtr.Pin();
				if (!Ed.IsValid()) return;
				if (UQuestAsset* QA = Ed->GetQuest())
				{
					QA->DisplayName = Text;
					NotifyModified();
				}
			})
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(2)
		[ QLabel("Description") ]
		+ SVerticalBox::Slot().AutoHeight().Padding(2)
		[
			SNew(SBox).MinDesiredHeight(50)
			[
				SNew(SMultiLineEditableTextBox)
				.Text(Q ? Q->Description : FText::GetEmpty())
				.HintText(FText::FromString("Quest journal description..."))
				.OnTextCommitted_Lambda([this](const FText& Text, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed.IsValid()) return;
					if (UQuestAsset* QA = Ed->GetQuest())
					{
						QA->Description = Text;
						NotifyModified();
					}
				})
			]
		];
}

// ── Left Panel ───────────────────────────────────────────────────────────────

TSharedRef<SWidget> SQuestCrafterWidget::BuildLeftPanel()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().FillHeight(1.0f)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()
			[ SAssignNew(ObjectiveListBox, SVerticalBox) ]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[
			SNew(SButton)
			.Text(FText::FromString("+ Add Objective"))
			.HAlign(HAlign_Center)
			.OnClicked_Lambda([this]() { OnAddObjective(); return FReply::Handled(); })
		];
}

TSharedRef<SWidget> SQuestCrafterWidget::BuildObjectiveListItem(int32 Index)
{
	auto Editor = EditorPtr.Pin();
	UQuestAsset* Q = Editor.IsValid() ? Editor->GetQuest() : nullptr;
	if (!Q || !Q->Objectives.IsValidIndex(Index))
		return SNew(SBox);

	const FNB_QuestObjective& Obj = Q->Objectives[Index];
	const bool bSelected = (Index == SelectedObjectiveIndex);
	const FString Preview = Obj.DisplayName.IsEmpty()
		? Obj.Id.ToString() : Obj.DisplayName.ToString().Left(35);
	const bool bHasCondition = Obj.Conditions.Contains(FName("require"));

	return SNew(SBorder)
		.BorderBackgroundColor(bSelected
			? FLinearColor(0.1f, 0.4f, 0.4f, 1.f) : FLinearColor(0.04f, 0.04f, 0.04f, 1.f))
		.Padding(6)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 6, 0)
			[
				SNew(STextBlock)
				.Text(FText::FromString(bHasCondition ? TEXT("*") : TEXT("o")))
				.ColorAndOpacity(FSlateColor(bHasCondition
					? FLinearColor(0.2f, 0.8f, 0.4f) : FLinearColor(0.4f, 0.4f, 0.4f)))
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f)
			[
				SNew(SButton)
				.ButtonStyle(FCoreStyle::Get(), "NoBorder")
				.OnClicked_Lambda([this, Index]() { OnSelectObjective(Index); return FReply::Handled(); })
				[
					SNew(STextBlock)
					.Text(FText::FromString(Preview.IsEmpty() ? TEXT("(empty)") : *Preview))
				]
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton).Text(FText::FromString(TEXT("^")))
				.IsEnabled(Index > 0)
				.OnClicked_Lambda([this, Index]() { OnMoveObjective(Index, -1); return FReply::Handled(); })
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton).Text(FText::FromString(TEXT("v")))
				.OnClicked_Lambda([this, Index]() { OnMoveObjective(Index, 1); return FReply::Handled(); })
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton).Text(FText::FromString("X"))
				.OnClicked_Lambda([this, Index]() { OnDeleteObjective(Index); return FReply::Handled(); })
			]
		];
}

// ── Right Panel ──────────────────────────────────────────────────────────────

TSharedRef<SWidget> SQuestCrafterWidget::BuildRightPanel()
{
	return SNew(SScrollBox)
		+ SScrollBox::Slot()
		[ SAssignNew(RightPanelBox, SVerticalBox) ];
}

TSharedRef<SWidget> SQuestCrafterWidget::BuildObjectiveDetail(int32 Index)
{
	auto Editor = EditorPtr.Pin();
	UQuestAsset* Q = Editor.IsValid() ? Editor->GetQuest() : nullptr;
	if (!Q || !Q->Objectives.IsValidIndex(Index))
		return SNew(STextBlock).Text(FText::FromString("Select an objective to edit."));

	const FNB_QuestObjective& Obj = Q->Objectives[Index];
	const int32 ObjIdx = Index; // capture-safe

	return SNew(SVerticalBox)

		// ID
		+ SVerticalBox::Slot().AutoHeight().Padding(4) [ QLabel("Objective ID") ]
		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[
			SNew(SEditableTextBox)
			.Text(FText::FromName(Obj.Id))
			.OnTextCommitted_Lambda([this, ObjIdx](const FText& Text, ETextCommit::Type)
			{
				auto Ed = EditorPtr.Pin();
				if (!Ed.IsValid()) return;
				UQuestAsset* QA = Ed->GetQuest();
				if (QA && QA->Objectives.IsValidIndex(ObjIdx))
				{
					QA->Objectives[ObjIdx].Id = FName(*Text.ToString());
					NotifyModified();
					RebuildLeftPanel();
				}
			})
		]

		// Display Name
		+ SVerticalBox::Slot().AutoHeight().Padding(4) [ QLabel("Display Name") ]
		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[
			SNew(SEditableTextBox)
			.Text(Obj.DisplayName)
			.HintText(FText::FromString("e.g. Find the ring near the well"))
			.OnTextCommitted_Lambda([this, ObjIdx](const FText& Text, ETextCommit::Type)
			{
				auto Ed = EditorPtr.Pin();
				if (!Ed.IsValid()) return;
				UQuestAsset* QA = Ed->GetQuest();
				if (QA && QA->Objectives.IsValidIndex(ObjIdx))
				{
					QA->Objectives[ObjIdx].DisplayName = Text;
					NotifyModified();
					RebuildLeftPanel();
				}
			})
		]

		// Description
		+ SVerticalBox::Slot().AutoHeight().Padding(4) [ QLabel("Description") ]
		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[
			SNew(SBox).MinDesiredHeight(50)
			[
				SNew(SMultiLineEditableTextBox)
				.Text(Obj.Description)
				.OnTextCommitted_Lambda([this, ObjIdx](const FText& Text, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed.IsValid()) return;
					UQuestAsset* QA = Ed->GetQuest();
					if (QA && QA->Objectives.IsValidIndex(ObjIdx))
					{
						QA->Objectives[ObjIdx].Description = Text;
						NotifyModified();
					}
				})
			]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(4) [ SNew(SSeparator) ]

		// Optional + Required Count
		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(0.5f).Padding(2)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)
				[ QLabel("Optional") ]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SCheckBox)
					.IsChecked(Obj.bOptional ? ECheckBoxState::Checked : ECheckBoxState::Unchecked)
					.OnCheckStateChanged_Lambda([this, ObjIdx](ECheckBoxState State)
					{
						auto Ed = EditorPtr.Pin();
						if (!Ed.IsValid()) return;
						UQuestAsset* QA = Ed->GetQuest();
						if (QA && QA->Objectives.IsValidIndex(ObjIdx))
						{
							QA->Objectives[ObjIdx].bOptional = (State == ECheckBoxState::Checked);
							NotifyModified();
						}
					})
				]
			]
			+ SHorizontalBox::Slot().FillWidth(0.5f).Padding(2)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight() [ QLabel("Required Count (0=single)") ]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SSpinBox<int32>)
					.Value(Obj.RequiredCount)
					.MinValue(0).MaxValue(999)
					.OnValueCommitted_Lambda([this, ObjIdx](int32 Val, ETextCommit::Type)
					{
						auto Ed = EditorPtr.Pin();
						if (!Ed.IsValid()) return;
						UQuestAsset* QA = Ed->GetQuest();
						if (QA && QA->Objectives.IsValidIndex(ObjIdx))
						{
							QA->Objectives[ObjIdx].RequiredCount = Val;
							NotifyModified();
						}
					})
				]
			]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(4) [ SNew(SSeparator) ]

		// Condition
		+ SVerticalBox::Slot().AutoHeight().Padding(4) [ QLabel("Condition (require)") ]
		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[
			SNew(SEditableTextBox)
			.Text(FText::FromString(
				Obj.Conditions.Contains(FName("require")) ? Obj.Conditions[FName("require")] : TEXT("")))
			.HintText(FText::FromString("e.g. HasTalkedToStanton==true"))
			.OnTextCommitted_Lambda([this, ObjIdx](const FText& Text, ETextCommit::Type)
			{
				auto Ed = EditorPtr.Pin();
				if (!Ed.IsValid()) return;
				UQuestAsset* QA = Ed->GetQuest();
				if (!QA || !QA->Objectives.IsValidIndex(ObjIdx)) return;

				const FString Val = Text.ToString().TrimStartAndEnd();
				if (Val.IsEmpty())
					QA->Objectives[ObjIdx].Conditions.Remove(FName("require"));
				else
					QA->Objectives[ObjIdx].Conditions.Add(FName("require"), Val);
				NotifyModified();
				RebuildLeftPanel();
			})
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(4) [ SNew(SSeparator) ]

		// On Complete actions
		+ SVerticalBox::Slot().AutoHeight().Padding(4) [ QLabel("On Complete Actions") ]
		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[ BuildTagEditor(ObjIdx, true) ];
}

TSharedRef<SWidget> SQuestCrafterWidget::BuildTagEditor(int32 ObjIndex, bool bIsOnComplete)
{
	auto Editor = EditorPtr.Pin();
	UQuestAsset* Q = Editor.IsValid() ? Editor->GetQuest() : nullptr;
	if (!Q || !Q->Objectives.IsValidIndex(ObjIndex))
		return SNew(SBox);

	const TMap<FName, FString>& Tags = bIsOnComplete
		? Q->Objectives[ObjIndex].OnComplete
		: Q->Objectives[ObjIndex].Conditions;

	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);

	// Snapshot the keys before building rows. Rows mutate the map from their callbacks,
	// and iterating the live map while a callback erases from it is not safe.
	TArray<FName> Keys;
	Tags.GetKeys(Keys);
	Keys.Sort(FNameLexicalLess());

	for (const FName& Key : Keys)
	{
		if (Key == FName("require") && !bIsOnComplete) continue;

		const FString CurrentValue = Tags[Key];

		Box->AddSlot().AutoHeight().Padding(2)
		[
			SNew(SHorizontalBox)

			// ---- Action key (editable) ----
			// Was an STextBlock, so the key could never be changed and "+ Add Action"
			// could only ever produce one action, always called "set".
			+ SHorizontalBox::Slot().FillWidth(0.3f).Padding(2)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromName(Key))
				.ToolTipText(FText::FromString(
					TEXT("Action key: set, setdefault, event, addtag, removetag, "
						 "QuestStart, QuestComplete, QuestFail, QuestAbandon")))
				.OnTextCommitted_Lambda([this, ObjIndex, bIsOnComplete, Key]
					(const FText& NewText, ETextCommit::Type)
				{
					const FName NewKey = FName(*NewText.ToString().TrimStartAndEnd());
					if (NewKey == Key) return;

					auto Ed = EditorPtr.Pin();
					if (!Ed.IsValid()) return;
					UQuestAsset* QA = Ed->GetQuest();
					if (!QA || !QA->Objectives.IsValidIndex(ObjIndex)) return;

					TMap<FName, FString>& Map = bIsOnComplete
						? QA->Objectives[ObjIndex].OnComplete
						: QA->Objectives[ObjIndex].Conditions;

					const FString* Existing = Map.Find(Key);
					if (!Existing) return;

					// Blank key means "delete this action".
					if (NewKey.IsNone())
					{
						Map.Remove(Key);
					}
					else if (Map.Contains(NewKey))
					{
						// Keys are unique in a TMap, so renaming onto an existing one
						// would silently destroy that action. Refuse instead.
						// Two-arg form: the titled overload is UE 5.3+.
						FMessageDialog::Open(EAppMsgType::Ok,
							FText::FromString(FString::Printf(
								TEXT("Narrative Bridge - Duplicate Action\n\n")
								TEXT("This objective already has an action called '%s'.\n\n")
								TEXT("Each action key can only appear once. Rename or remove ")
								TEXT("the existing one first."),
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

			// ---- Action value (editable, and now actually saved) ----
			// This box previously had no OnTextCommitted at all: the user typed, pressed
			// Enter, saw their text until the next rebuild, and nothing was written.
			+ SHorizontalBox::Slot().FillWidth(0.6f).Padding(2)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromString(CurrentValue))
				.ToolTipText(FText::FromString(
					TEXT("Value for this action, e.g. 'HasRing=true' for set, or a quest id.")))
				.OnTextCommitted_Lambda([this, ObjIndex, bIsOnComplete, Key]
					(const FText& NewText, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed.IsValid()) return;
					UQuestAsset* QA = Ed->GetQuest();
					if (!QA || !QA->Objectives.IsValidIndex(ObjIndex)) return;

					TMap<FName, FString>& Map = bIsOnComplete
						? QA->Objectives[ObjIndex].OnComplete
						: QA->Objectives[ObjIndex].Conditions;

					if (FString* Value = Map.Find(Key))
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
				.ToolTipText(FText::FromString(TEXT("Remove this action")))
				.OnClicked_Lambda([this, ObjIndex, bIsOnComplete, Key]() -> FReply
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed.IsValid()) return FReply::Handled();
					UQuestAsset* QA = Ed->GetQuest();
					if (QA && QA->Objectives.IsValidIndex(ObjIndex))
					{
						TMap<FName, FString>& Map = bIsOnComplete
							? QA->Objectives[ObjIndex].OnComplete
							: QA->Objectives[ObjIndex].Conditions;
						Map.Remove(Key);
						NotifyModified();
						RebuildRightPanel();
					}
					return FReply::Handled();
				})
			]
		];
	}

	// Add new tag button
	Box->AddSlot().AutoHeight().Padding(2)
	[
		SNew(SButton)
		.Text(FText::FromString("+ Add Action"))
		.ButtonStyle(FCoreStyle::Get(), "NoBorder")
		.OnClicked_Lambda([this, ObjIndex, bIsOnComplete]() -> FReply
		{
			auto Ed = EditorPtr.Pin();
			if (!Ed.IsValid()) return FReply::Handled();
			UQuestAsset* QA = Ed->GetQuest();
			if (QA && QA->Objectives.IsValidIndex(ObjIndex))
			{
				TMap<FName, FString>& Map = bIsOnComplete
					? QA->Objectives[ObjIndex].OnComplete
					: QA->Objectives[ObjIndex].Conditions;

				// Pick a key that is not taken yet. Adding a fixed "set" every time meant
				// the second click overwrote the first instead of adding a second action.
				FName NewKey(TEXT("set"));
				int32 Suffix = 2;
				while (Map.Contains(NewKey))
				{
					NewKey = FName(*FString::Printf(TEXT("NewAction%d"), Suffix++));
				}

				Map.Add(NewKey, TEXT("VarName=Value"));
				NotifyModified();
				RebuildRightPanel();
			}
			return FReply::Handled();
		})
	];

	return Box;
}

// ── Actions ──────────────────────────────────────────────────────────────────

void SQuestCrafterWidget::OnAddObjective()
{
	auto Editor = EditorPtr.Pin();
	if (!Editor.IsValid()) return;
	UQuestAsset* Q = Editor->GetQuest();
	if (!Q) return;

	FNB_QuestObjective New;
	New.Id = FName(*FString::Printf(TEXT("Objective_%d"), Q->Objectives.Num()));
	New.DisplayName = FText::FromString("New Objective");
	Q->Objectives.Add(New);
	SelectedObjectiveIndex = Q->Objectives.Num() - 1;
	NotifyModified();
	RebuildLeftPanel();
	RebuildRightPanel();
}

void SQuestCrafterWidget::OnDeleteObjective(int32 Index)
{
	auto Editor = EditorPtr.Pin();
	if (!Editor.IsValid()) return;
	UQuestAsset* Q = Editor->GetQuest();
	if (!Q || !Q->Objectives.IsValidIndex(Index)) return;

	Q->Objectives.RemoveAt(Index);
	if (SelectedObjectiveIndex >= Q->Objectives.Num())
		SelectedObjectiveIndex = FMath::Max(0, Q->Objectives.Num() - 1);
	NotifyModified();
	RebuildLeftPanel();
	RebuildRightPanel();
}

void SQuestCrafterWidget::OnSelectObjective(int32 Index)
{
	SelectedObjectiveIndex = Index;
	RebuildLeftPanel();
	RebuildRightPanel();
}

void SQuestCrafterWidget::OnMoveObjective(int32 Index, int32 Direction)
{
	auto Editor = EditorPtr.Pin();
	if (!Editor.IsValid()) return;
	UQuestAsset* Q = Editor->GetQuest();
	if (!Q) return;

	const int32 NewIndex = Index + Direction;
	if (!Q->Objectives.IsValidIndex(Index) || !Q->Objectives.IsValidIndex(NewIndex)) return;

	Q->Objectives.Swap(Index, NewIndex);
	SelectedObjectiveIndex = NewIndex;
	NotifyModified();
	RebuildLeftPanel();
	RebuildRightPanel();
}

void SQuestCrafterWidget::NotifyModified()
{
	auto Editor = EditorPtr.Pin();
	if (!Editor.IsValid()) return;
	if (UQuestAsset* Q = Editor->GetQuest())
		Q->MarkPackageDirty();
}

void SQuestCrafterWidget::RebuildLeftPanel()
{
	if (!ObjectiveListBox.IsValid()) return;
	ObjectiveListBox->ClearChildren();

	auto Editor = EditorPtr.Pin();
	UQuestAsset* Q = Editor.IsValid() ? Editor->GetQuest() : nullptr;
	if (!Q) return;

	for (int32 i = 0; i < Q->Objectives.Num(); ++i)
	{
		ObjectiveListBox->AddSlot().AutoHeight().Padding(2)
		[ BuildObjectiveListItem(i) ];
	}
}

void SQuestCrafterWidget::RebuildRightPanel()
{
	if (!RightPanelBox.IsValid()) return;
	RightPanelBox->ClearChildren();
	RightPanelBox->AddSlot().AutoHeight()
	[ BuildObjectiveDetail(SelectedObjectiveIndex) ];
}

void SQuestCrafterWidget::RefreshFromAsset()
{
	SelectedObjectiveIndex = 0;
	RebuildLeftPanel();
	RebuildRightPanel();
}
