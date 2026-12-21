#pragma once

#include "CoreMinimal.h"
#include "Toolkits/AssetEditorToolkit.h"
#include "NarrativeGameContext.h"

class FNarrativeGameContextEditor : public FAssetEditorToolkit
{
public:

	void InitEditor(const EToolkitMode::Type Mode,
		const TSharedPtr<IToolkitHost>& InitToolkitHost,
		UNarrativeGameContext* InContext);

	virtual FName GetToolkitFName() const override { return FName("NarrativeGameContextEditor"); }
	virtual FText GetBaseToolkitName() const override { return FText::FromString("Game Context Editor"); }
	virtual FString GetWorldCentricTabPrefix() const override { return TEXT("NarrativeContext"); }
	virtual FLinearColor GetWorldCentricTabColorScale() const override { return FLinearColor(0.5f, 0.3f, 0.8f); }

	void GenerateSceneFromContext();
	
	void ImportFromPDF();

	UNarrativeGameContext* GetContext() const { return Context; }

	void ImportChunked();
	void MergeFromAsset();
	void OnContextModified();

	virtual void RegisterTabSpawners(const TSharedRef<FTabManager>& TabManager) override;
	void GenerateSceneFromSelectedEvent();
	virtual void UnregisterTabSpawners(const TSharedRef<FTabManager>& TabManager) override;

	/**
	 * Game-level fields: title, genre, setting, tone, key lore, and the global flag.
	 *
	 * These had no editing surface at all before. The only UI that covered them lived in
	 * SNarrativeGameContextWidget, which nothing ever instantiated -- so a customer could
	 * not name their game, describe its world, or mark a context global. bIsGlobal in
	 * particular is how all three AI widgets auto-select a context, so with no way to set
	 * it the AI features had no world to write in.
	 */
	TSharedRef<SDockTab> SpawnOverviewTab(const FSpawnTabArgs& Args);

	/** Options backing the World Tone dropdown. Built once in the ctor. */
	TArray<TSharedPtr<ENB_WorldTone>> WorldToneOptions;

	// NOTE: the "has this tab's backing array moved" bookkeeping deliberately lives on
	// FNB_TabState (see NeedsRefresh there), not here. Those tab states are shared
	// statics across all open Game Context editors, so a member on this toolkit would be
	// compared against another asset's array as soon as a second editor is opened.

	/** DisplayName text for a world tone, taken from the enum's UMETA. */
	static FText GetWorldToneDisplayName(ENB_WorldTone Tone);

	TSharedRef<SDockTab> SpawnCharactersTab(const FSpawnTabArgs& Args);
	TSharedRef<SDockTab> SpawnLocationsTab(const FSpawnTabArgs& Args);
	TSharedRef<SDockTab> SpawnEventsTab(const FSpawnTabArgs& Args);
	TSharedRef<SDockTab> SpawnScenesTab(const FSpawnTabArgs& Args);
	TSharedRef<SDockTab> SpawnFactionsTab(const FSpawnTabArgs&);
	TSharedRef<SDockTab> SpawnGlossaryTab(const FSpawnTabArgs&);



private:

	///////////////////////////////////////////////////////////////
	// AI PIPELINE
	///////////////////////////////////////////////////////////////

	void RunSkeletonPass(
		const FString& FullText,
		TFunction<void(TSharedPtr<FJsonObject>)> OnComplete);

	void RunChunkExtraction(
		const FString& FullText,
		TSharedPtr<FJsonObject> Skeleton,
		TFunction<void(TArray<TSharedPtr<FJsonObject>>)> OnComplete);

	void RunConsolidation(
		const TArray<TSharedPtr<FJsonObject>>& ChunkResults,
		TFunction<void(TSharedPtr<FJsonObject>)> OnComplete);

	void SendAIRequest(
		const FString& Prompt,
		const FString& SystemPrompt,
		TFunction<void(bool, const FString&)> Callback);

	FString BuildContextSummary() const;

	///////////////////////////////////////////////////////////////
	// CONTEXT APPLICATION
	/**
	 * Applies the extracted data from the JSON object to the current narrative game context.
	 *
	 * This method is responsible for integrating the structured data into the game's context,
	 * ensuring that the context is updated and marked as modified if necessary. It serves as
	 * a high-level wrapper, delegating the actual application logic to a more detailed internal method.
	 *
	 * @param Data A shared pointer to a FJsonObject containing the extracted narrative data
	 * to be applied to the context. If the data is invalid or null, the method will return immediately.
	 */

	void ApplyExtractionToContext(TSharedPtr<FJsonObject> Data);
	void ApplyExtractionToContext_Internal(
		UNarrativeGameContext* Target,
		TSharedPtr<FJsonObject> Data);

	///////////////////////////////////////////////////////////////

	UNarrativeGameContext* Context = nullptr;

	static constexpr int32 MaxChunkSize = 4000;
	static constexpr int32 MaxChunks = 10;
};