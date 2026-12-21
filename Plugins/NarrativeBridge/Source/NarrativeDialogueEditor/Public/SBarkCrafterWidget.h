// Copyright Jacob Siler. All rights reserved.

#pragma once
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "BarkSet.h"
#include "NarrativeVariableRegistry.h"

class FBarkSetEditor;

class SBarkCrafterWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SBarkCrafterWidget) {}
		SLATE_ARGUMENT(TSharedPtr<FBarkSetEditor>, Editor)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void RefreshFromAsset();

private:
	TSharedRef<SWidget> BuildSetHeader();
	TSharedRef<SWidget> BuildLeftPanel();
	TSharedRef<SWidget> BuildRightPanel();
	TSharedRef<SWidget> BuildEntryListItem(int32 Index);
	TSharedRef<SWidget> BuildEntryDetail(int32 Index);
	/**
	 * Takes an entry index rather than a TMap reference on purpose.
	 *
	 * A reference into Entries[i].Tags dangles the moment the array reallocates (adding
	 * or removing a bark), and the row callbacks outlive the call that built them. The
	 * index lets each callback re-resolve from the asset instead.
	 */
	TSharedRef<SWidget> BuildTagEditor(int32 EntryIndex);

	// Registry helpers
	TArray<UNarrativeVariableRegistry*> GetAllRegistries() const;
	TArray<FName> GetAllVariableNames() const;
	TArray<FName> GetAllQuestIds() const;

	void OnAddEntry();
	void OnDeleteEntry(int32 Index);
	void OnSelectEntry(int32 Index);
	void OnMoveEntry(int32 Index, int32 Direction);
	void NotifyModified();
	void RebuildLeftPanel();
	void RebuildRightPanel();

	TWeakPtr<FBarkSetEditor> EditorPtr;
	int32 SelectedEntryIndex = 0;

	TSharedPtr<SVerticalBox> EntryListBox;
	TSharedPtr<SVerticalBox> RightPanelBox;
	TSharedPtr<SVerticalBox> RootBox;
};
