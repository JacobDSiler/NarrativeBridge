#include "NarrativeRegistryEditor.h"
#include "NarrativeRegistryEditorWidget.h"
#include "Widgets/Docking/SDockTab.h"
#include "Framework/Docking/TabManager.h"

const FName FNarrativeVariableRegistryEditor::VariablesTabId("NarrativeRegistry_Variables");
const FName FNarrativeVariableRegistryEditor::QuestsTabId("NarrativeRegistry_Quests");

void FNarrativeVariableRegistryEditor::InitEditor(
	const EToolkitMode::Type Mode,
	const TSharedPtr<IToolkitHost>& InitToolkitHost,
	UNarrativeVariableRegistry* InRegistry)
{
	Registry = InRegistry;

	const TSharedRef<FTabManager::FLayout> Layout =
		FTabManager::NewLayout("NarrativeVariableRegistryEditor_v1")
		->AddArea
		(
			FTabManager::NewPrimaryArea()
			->SetOrientation(Orient_Horizontal)
			->Split
			(
				FTabManager::NewStack()
				->AddTab(VariablesTabId, ETabState::OpenedTab)
				->AddTab(QuestsTabId,   ETabState::OpenedTab)
				->SetForegroundTab(VariablesTabId)
			)
		);

	InitAssetEditor(Mode, InitToolkitHost,
		FName("NarrativeVariableRegistryEditorApp"),
		Layout, /*bCreateDefaultStandaloneMenu=*/true,
		/*bCreateDefaultToolbar=*/true, InRegistry);
}

void FNarrativeVariableRegistryEditor::RegisterTabSpawners(
	const TSharedRef<FTabManager>& InTabManager)
{
	FAssetEditorToolkit::RegisterTabSpawners(InTabManager);

	InTabManager->RegisterTabSpawner(VariablesTabId,
		FOnSpawnTab::CreateSP(this, &FNarrativeVariableRegistryEditor::SpawnVariablesTab))
		.SetDisplayName(FText::FromString("Variables"))
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "ClassIcon.UserDefinedStruct"));

	InTabManager->RegisterTabSpawner(QuestsTabId,
		FOnSpawnTab::CreateSP(this, &FNarrativeVariableRegistryEditor::SpawnQuestsTab))
		.SetDisplayName(FText::FromString("Quests"))
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "ClassIcon.DataTable"));
}

void FNarrativeVariableRegistryEditor::UnregisterTabSpawners(
	const TSharedRef<FTabManager>& InTabManager)
{
	FAssetEditorToolkit::UnregisterTabSpawners(InTabManager);
	InTabManager->UnregisterTabSpawner(VariablesTabId);
	InTabManager->UnregisterTabSpawner(QuestsTabId);
}

TSharedRef<SDockTab> FNarrativeVariableRegistryEditor::SpawnVariablesTab(
	const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::PanelTab)
		[
			SAssignNew(VariablesWidget, SNarrativeRegistryEditorWidget)
			.Editor(SharedThis(this))
			.Mode(ENarrativeRegistryMode::Variables)
		];
}

TSharedRef<SDockTab> FNarrativeVariableRegistryEditor::SpawnQuestsTab(
	const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::PanelTab)
		[
			SAssignNew(QuestsWidget, SNarrativeRegistryEditorWidget)
			.Editor(SharedThis(this))
			.Mode(ENarrativeRegistryMode::Quests)
		];
}

void FNarrativeVariableRegistryEditor::OnRegistryModified()
{
	if (Registry)
	{
		Registry->MarkPackageDirty();
	}
}
