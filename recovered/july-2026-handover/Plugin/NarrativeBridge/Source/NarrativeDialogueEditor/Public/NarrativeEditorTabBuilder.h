#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"

///////////////////////////////////////////////////////////////
// GENERIC TAB ITEM WRAPPER
///////////////////////////////////////////////////////////////

template<typename T>
struct FNB_TabItem
{
	T* Data = nullptr;
};

///////////////////////////////////////////////////////////////
// GENERIC TAB STATE
///////////////////////////////////////////////////////////////

template<typename T>
struct FNB_TabState
{
	TArray<T>* Source = nullptr;
	TArray<TSharedPtr<FNB_TabItem<T>>> Items;

	TSharedPtr<SListView<TSharedPtr<FNB_TabItem<T>>>> ListView;
	TSharedPtr<SVerticalBox> DetailsBox;

	TSharedPtr<FNB_TabItem<T>> Selected;

	FString SearchText;

	TFunction<FString(T*)> GetName;
	TFunction<TSharedRef<SWidget>(T*)> BuildDetails;

	/**
	 * Allocation identity of Source at the last Refresh().
	 *
	 * Items holds raw T* pointers into Source, so they are only valid while the array
	 * keeps the same buffer and length. Refresh() is what re-derives them -- but it also
	 * clears the list selection and tears down the details panel, so calling it on every
	 * field commit makes the tab unusable (see NeedsRefresh).
	 *
	 * Tracking the buffer address AND the count lets callers refresh exactly when the
	 * pointers could have moved. The address alone is not enough: TArray can shrink
	 * without reallocating, which leaves stale pointers past the new end.
	 *
	 * Lives on the state rather than on the toolkit deliberately -- these tab states are
	 * shared statics, so a per-toolkit counter would be compared against another asset's
	 * array as soon as two editors are open.
	 */
	const T* LastKnownData = nullptr;
	int32 LastKnownNum = INDEX_NONE;

	/** True if Source's storage may have moved since the last Refresh(). */
	bool NeedsRefresh() const
	{
		if (!Source) return false;
		return Source->GetData() != LastKnownData || Source->Num() != LastKnownNum;
	}
};

///////////////////////////////////////////////////////////////
// TAB BUILDER
///////////////////////////////////////////////////////////////

template<typename T>
class FNarrativeEditorTabBuilder
{
public:

	static void Refresh(FNB_TabState<T>& Tab)
	{
		if (!Tab.Source) return;

		// Record the allocation we are about to build pointers into, so NeedsRefresh()
		// can tell later whether they are still valid.
		Tab.LastKnownData = Tab.Source->GetData();
		Tab.LastKnownNum  = Tab.Source->Num();

		// Clear selection since pointers may be stale after array reallocation
		Tab.Selected.Reset();
		if (Tab.DetailsBox.IsValid()) Tab.DetailsBox->ClearChildren();

		Tab.Items.Empty();

		for (T& Item : *Tab.Source)
		{
			if (!Tab.SearchText.IsEmpty())
			{
				FString Name = Tab.GetName(&Item);
				if (!Name.Contains(Tab.SearchText, ESearchCase::IgnoreCase))
				{
					continue;
				}
			}

			auto Ptr = MakeShared<FNB_TabItem<T>>();
			Ptr->Data = &Item;
			Tab.Items.Add(Ptr);
		}

		if (Tab.ListView.IsValid())
		{
			Tab.ListView->RequestListRefresh();
		}
	}

	static TSharedRef<SWidget> Build(FNB_TabState<T>& Tab)
	{
		return SNew(SVerticalBox)

		// Toolbar
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(SSearchBox)
				.OnTextChanged_Lambda([&Tab](const FText& Txt)
				{
					Tab.SearchText = Txt.ToString();
					Refresh(Tab);
				})
			]

			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton)
				.Text(FText::FromString("+"))
				.OnClicked_Lambda([&Tab]()
				{
					if (!Tab.Source) return FReply::Handled();

					Tab.Source->AddDefaulted();
					Refresh(Tab);
					return FReply::Handled();
				})
			]

			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton)
				.Text(FText::FromString("-"))
				.IsEnabled_Lambda([&Tab]() { return Tab.Selected.IsValid() && Tab.Selected->Data != nullptr; })
				.OnClicked_Lambda([&Tab]()
				{
					if (!Tab.Source || !Tab.Selected.IsValid() || !Tab.Selected->Data) return FReply::Handled();

					// Find and remove the selected item from the source array
					T* DataToRemove = Tab.Selected->Data;
					for (int32 i = 0; i < Tab.Source->Num(); ++i)
					{
						if (&(*Tab.Source)[i] == DataToRemove)
						{
							Tab.Source->RemoveAt(i);
							break;
						}
					}

					Tab.Selected.Reset();
					if (Tab.DetailsBox.IsValid()) Tab.DetailsBox->ClearChildren();
					Refresh(Tab);
					return FReply::Handled();
				})
			]
		]

		// Content
		+ SVerticalBox::Slot().FillHeight(1.f)
		[
			SNew(SSplitter)

			// LEFT LIST
			+ SSplitter::Slot()
			.Value(0.35f)
			[
				SAssignNew(Tab.ListView, SListView<TSharedPtr<FNB_TabItem<T>>>)
				.ListItemsSource(&Tab.Items)

				.OnGenerateRow_Lambda([&Tab](TSharedPtr<FNB_TabItem<T>> Item, const TSharedRef<STableViewBase>& Owner)
				{
					return SNew(STableRow<TSharedPtr<FNB_TabItem<T>>>, Owner)
					[
						SNew(STextBlock)
						.Text_Lambda([&Tab, Item]()
						{
							return FText::FromString(Tab.GetName(Item->Data));
						})
					];
				})

				.OnSelectionChanged_Lambda([&Tab](TSharedPtr<FNB_TabItem<T>> Item, ESelectInfo::Type)
				{
					Tab.Selected = Item;

					if (!Tab.DetailsBox.IsValid()) return;

					Tab.DetailsBox->ClearChildren();

					if (Item.IsValid() && Item->Data)
					{
						Tab.DetailsBox->AddSlot()
						[
							Tab.BuildDetails(Item->Data)
						];
					}
				})
			]

			// RIGHT DETAILS
			+ SSplitter::Slot()
			.Value(0.65f)
			[
				SAssignNew(Tab.DetailsBox, SVerticalBox)
			]
		];
	}
};