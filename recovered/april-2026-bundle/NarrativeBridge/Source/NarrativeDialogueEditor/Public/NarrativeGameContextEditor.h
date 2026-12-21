#pragma once

#include "CoreMinimal.h"
#include "Toolkits/AssetEditorToolkit.h"
#include "NarrativeGameContext.h"

class SNarrativeGameContextWidget;

class FNarrativeGameContextEditor : public FAssetEditorToolkit
{
public:
	void InitEditor(const EToolkitMode::Type Mode,
		const TSharedPtr<IToolkitHost>& InitToolkitHost,
		UNarrativeGameContext* InContext);

	virtual FName    GetToolkitFName()        const override { return FName("NarrativeGameContextEditor"); }
	virtual FText    GetBaseToolkitName()     const override { return FText::FromString("Game Context Editor"); }
	virtual FString  GetWorldCentricTabPrefix() const override { return "NarrativeContext"; }
	virtual FLinearColor GetWorldCentricTabColorScale() const override { return FLinearColor(0.5f, 0.3f, 0.8f); }

	UNarrativeGameContext* GetContext() const { return Context; }
	void OnContextModified();

	// PDF import — called by the widget
	void ImportFromPDF();

private:
	void RegisterTabSpawners(const TSharedRef<FTabManager>&) override;
	void UnregisterTabSpawners(const TSharedRef<FTabManager>&) override;

	TSharedRef<SDockTab> SpawnOverviewTab(const FSpawnTabArgs&);
	TSharedRef<SDockTab> SpawnCharactersTab(const FSpawnTabArgs&);
	TSharedRef<SDockTab> SpawnFactionsTab(const FSpawnTabArgs&);
	TSharedRef<SDockTab> SpawnGlossaryTab(const FSpawnTabArgs&);

	UNarrativeGameContext* Context = nullptr;

	static const FName OverviewTabId;
	static const FName CharactersTabId;
	static const FName FactionsTabId;
	static const FName GlossaryTabId;
};
