#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "NarrativeGameContext.h"

class FNarrativeGameContextEditor;

UENUM()
enum class ENarrativeContextTab : uint8
{
	Overview,
	Characters,
	Factions,
	Glossary
};

class SNarrativeGameContextWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SNarrativeGameContextWidget) {}
		SLATE_ARGUMENT(TSharedPtr<FNarrativeGameContextEditor>, Editor)
		SLATE_ARGUMENT(ENarrativeContextTab, Tab)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void Rebuild();

private:
	TSharedRef<SWidget> BuildOverview();
	TSharedRef<SWidget> BuildCharacters();
	TSharedRef<SWidget> BuildCharacterRow(int32 Index);
	TSharedRef<SWidget> BuildFactions();
	TSharedRef<SWidget> BuildFactionRow(int32 Index);
	TSharedRef<SWidget> BuildGlossary();
	TSharedRef<SWidget> BuildGlossaryRow(int32 Index);

	// PDF import result review
	TSharedRef<SWidget> BuildImportReviewPanel(const FString& ExtractedJson);
	void ApplyImportResult(const FString& Json);

	FReply OnAddCharacter();
	FReply OnDeleteCharacter(int32 Index);
	FReply OnAddFaction();
	FReply OnDeleteFaction(int32 Index);
	FReply OnAddGlossaryEntry();
	FReply OnDeleteGlossaryEntry(int32 Index);

	void NotifyModified();

	TWeakPtr<FNarrativeGameContextEditor> EditorPtr;
	ENarrativeContextTab Tab = ENarrativeContextTab::Overview;

	TSharedPtr<SVerticalBox> ContentBox;
};
