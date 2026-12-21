// Copyright Jacob Siler. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "NarrativeVariableRegistry.h"
#include "NarrativeGameContext.h"

class FNarrativeVariableRegistryEditor;

UENUM()
enum class ENarrativeRegistryMode : uint8
{
	Variables,
	Quests,
	Speakers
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

	// Speakers tab content
	TSharedRef<SWidget> BuildSpeakersContent();
	TSharedRef<SWidget> BuildSpeakerRow(int32 Index);

	// Actions
	FReply OnAddVariable();
	FReply OnAddVariableToCategory(FString Category);
	FReply OnDeleteVariable(int32 Index);
	FReply OnAddQuest();
	FReply OnDeleteQuest(int32 Index);
	/**
	 * Popup editor for a speaker's named expression portraits.
	 *
	 * Built on demand so it always reflects the current map, and kept out of the
	 * speaker row because most speakers have no expressions and a variable-length
	 * list will not fit a fixed-height row.
	 */
	TSharedRef<SWidget> BuildExpressionMenu(int32 SpeakerIndex);

	FReply OnAddSpeaker();
	FReply OnDeleteSpeaker(int32 Index);

	// Helpers
	FString GetDefaultForType(ENB_VarType Type) const;
	TArray<FString> GetCategories() const;
	bool HasDuplicateName(int32 Index) const;

	// Context character helpers (for Speakers tab)
	void RefreshContextCharacters();
	void OnSpeakerNameSelected(int32 SpeakerIndex, const FString& CharacterName);
	FReply OnImportAllFromContext();

	// State
	TWeakPtr<FNarrativeVariableRegistryEditor> EditorPtr;
	ENarrativeRegistryMode Mode = ENarrativeRegistryMode::Variables;
	FString SearchText;

	TSharedPtr<SVerticalBox> ContentBox;
	TMap<FString, bool> CategoryExpanded;

	// Persistent option arrays for combo boxes — must outlive widget rebuilds
	TArray<TSharedPtr<FString>> VarTypeOptions;
	TArray<TSharedPtr<FString>> TTSProviderOptions;

	// Voice ID suggestions per provider (rebuilt when provider changes)
	TArray<TSharedPtr<FString>> VoiceIdOptions;
	void RebuildVoiceIdOptions(ENB_TTSProvider Provider);

	// Context character names for speaker auto-suggest
	TArray<TSharedPtr<FString>> ContextCharacterOptions;
	TArray<UNarrativeGameContext*> LoadedContexts;
};
