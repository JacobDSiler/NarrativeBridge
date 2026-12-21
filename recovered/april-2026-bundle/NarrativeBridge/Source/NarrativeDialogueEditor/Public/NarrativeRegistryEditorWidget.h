#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "NarrativeVariableRegistry.h"

class FNarrativeVariableRegistryEditor;

UENUM()
enum class ENarrativeRegistryMode : uint8
{
	Variables,
	Quests
};

// ============================================================================
// SNarrativeRegistryEditorWidget
// The main content widget for both the Variables and Quests tabs.
// ============================================================================
class SNarrativeRegistryEditorWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SNarrativeRegistryEditorWidget) {}
		SLATE_ARGUMENT(TSharedPtr<FNarrativeVariableRegistryEditor>, Editor)
		SLATE_ARGUMENT(ENarrativeRegistryMode, Mode)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void Rebuild();

private:

	// Toolbar
	TSharedRef<SWidget> BuildToolbar();

	// Variables tab content
	TSharedRef<SWidget> BuildVariablesContent();
	TSharedRef<SWidget> BuildVariableRow(int32 Index);
	TSharedRef<SWidget> BuildCategorySection(const FString& Category,
		const TArray<int32>& Indices);

	// Quests tab content
	TSharedRef<SWidget> BuildQuestsContent();
	TSharedRef<SWidget> BuildQuestRow(int32 Index);

	// Actions
	FReply OnAddVariable();
	FReply OnAddVariableToCategory(FString Category);
	FReply OnDeleteVariable(int32 Index);
	FReply OnAddQuest();
	FReply OnDeleteQuest(int32 Index);

	// Helpers
	FString GetDefaultForType(ENB_VarType Type) const;
	TArray<FString> GetCategories() const;
	bool HasDuplicateName(int32 Index) const;

	// State
	TWeakPtr<FNarrativeVariableRegistryEditor> EditorPtr;
	ENarrativeRegistryMode Mode = ENarrativeRegistryMode::Variables;
	FString SearchText;

	TSharedPtr<SVerticalBox> ContentBox;
	TMap<FString, bool> CategoryExpanded;
};
