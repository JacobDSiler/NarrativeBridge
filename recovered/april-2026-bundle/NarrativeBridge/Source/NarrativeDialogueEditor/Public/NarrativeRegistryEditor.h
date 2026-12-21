#pragma once

#include "CoreMinimal.h"
#include "Toolkits/AssetEditorToolkit.h"
#include "NarrativeVariableRegistry.h"

class SNarrativeRegistryEditorWidget;

// ============================================================================
// FNarrativeVariableRegistryEditor
// Custom asset editor for UNarrativeVariableRegistry.
// Opens when user double-clicks a registry asset in the content browser.
// ============================================================================
class FNarrativeVariableRegistryEditor
	: public FAssetEditorToolkit
	, public FNotifyHook
{
public:

	void InitEditor(const EToolkitMode::Type Mode,
		const TSharedPtr<IToolkitHost>& InitToolkitHost,
		UNarrativeVariableRegistry* InRegistry);

	// FAssetEditorToolkit interface
	virtual FName GetToolkitFName() const override { return FName("NarrativeVariableRegistryEditor"); }
	virtual FText GetBaseToolkitName() const override { return FText::FromString("Narrative Variable Registry Editor"); }
	virtual FString GetWorldCentricTabPrefix() const override { return "NarrativeRegistry"; }
	virtual FLinearColor GetWorldCentricTabColorScale() const override { return FLinearColor(0.3f, 0.7f, 0.4f); }

	UNarrativeVariableRegistry* GetRegistry() const { return Registry; }

	/** Called by row widgets when any data changes — marks asset dirty. */
	void OnRegistryModified();

private:

	void RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager) override;
	void UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager) override;

	TSharedRef<SDockTab> SpawnVariablesTab(const FSpawnTabArgs& Args);
	TSharedRef<SDockTab> SpawnQuestsTab(const FSpawnTabArgs& Args);

	UNarrativeVariableRegistry* Registry = nullptr;

	TSharedPtr<SNarrativeRegistryEditorWidget> VariablesWidget;
	TSharedPtr<SNarrativeRegistryEditorWidget> QuestsWidget;

	static const FName VariablesTabId;
	static const FName QuestsTabId;
};
