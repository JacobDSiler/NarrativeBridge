// Copyright Jacob Siler. All rights reserved.

#include "QuestEditor.h"
#include "NarrativePreviewQuestStore.h"
#include "NarrativeSidecarUtils.h"
#include "SQuestCrafterWidget.h"
#include "SQuestAIWidget.h"
#include "SQuestPreviewWidget.h"
#include "Widgets/Docking/SDockTab.h"

const FName FQuestEditor::CraftTabId(TEXT("QuestEditor_Craft"));
const FName FQuestEditor::AITabId(TEXT("QuestEditor_AI"));
const FName FQuestEditor::PreviewTabId(TEXT("QuestEditor_Preview"));

void FQuestEditor::InitQuestEditor(UQuestAsset* InQuest, const EToolkitMode::Type Mode,
	const TSharedPtr<IToolkitHost>& InitToolkitHost)
{
	Quest = InQuest;
	PreviewStateStore = NewObject<UNarrativePreviewQuestStore>(GetTransientPackage());

	const auto Layout = FTabManager::NewLayout("QuestEditor_Layout_v1")
		->AddArea(
			FTabManager::NewPrimaryArea()
			->SetOrientation(Orient_Vertical)
			->Split(
				FTabManager::NewStack()
				->AddTab(CraftTabId, ETabState::OpenedTab)
				->AddTab(AITabId, ETabState::OpenedTab)
				->SetForegroundTab(CraftTabId)
				->SetSizeCoefficient(0.65f)
			)
			->Split(
				FTabManager::NewStack()
				->AddTab(PreviewTabId, ETabState::OpenedTab)
				->SetSizeCoefficient(0.35f)
			)
		);

	InitAssetEditor(Mode, InitToolkitHost, FName("QuestEditorApp"), Layout, true, true, Quest);

	TSharedPtr<FExtender> ToolbarExtender = MakeShared<FExtender>();
	ToolbarExtender->AddToolBarExtension("Asset", EExtensionHook::After, nullptr,
		FToolBarExtensionDelegate::CreateLambda([this](FToolBarBuilder& Builder)
		{
			Builder.AddToolBarButton(
				FUIAction(FExecuteAction::CreateSP(this, &FQuestEditor::SyncFromJson)),
				NAME_None,
				FText::FromString("Sync JSON"),
				FText::FromString("Reload from .json sidecar file"),
				FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Refresh"));
		}));
	AddToolbarExtender(ToolbarExtender);
	RegenerateMenusAndToolbars();
}

void FQuestEditor::RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
	WorkspaceMenuCategory = InTabManager->AddLocalWorkspaceMenuCategory(
		FText::FromString("Quest Editor"));

	FAssetEditorToolkit::RegisterTabSpawners(InTabManager);

	InTabManager->RegisterTabSpawner(CraftTabId,
		FOnSpawnTab::CreateSP(this, &FQuestEditor::SpawnCraftTab))
		.SetDisplayName(FText::FromString("Craft"))
		.SetGroup(WorkspaceMenuCategory.ToSharedRef());

	InTabManager->RegisterTabSpawner(AITabId,
		FOnSpawnTab::CreateSP(this, &FQuestEditor::SpawnAITab))
		.SetDisplayName(FText::FromString("AI Generate"))
		.SetGroup(WorkspaceMenuCategory.ToSharedRef());

	InTabManager->RegisterTabSpawner(PreviewTabId,
		FOnSpawnTab::CreateSP(this, &FQuestEditor::SpawnPreviewTab))
		.SetDisplayName(FText::FromString("Preview"))
		.SetGroup(WorkspaceMenuCategory.ToSharedRef());
}

void FQuestEditor::UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
	FAssetEditorToolkit::UnregisterTabSpawners(InTabManager);
	InTabManager->UnregisterTabSpawner(CraftTabId);
	InTabManager->UnregisterTabSpawner(AITabId);
	InTabManager->UnregisterTabSpawner(PreviewTabId);
}

void FQuestEditor::AddReferencedObjects(FReferenceCollector& Collector)
{
	Collector.AddReferencedObject(Quest);
	Collector.AddReferencedObject(PreviewStateStore);
}

TSharedRef<SDockTab> FQuestEditor::SpawnCraftTab(const FSpawnTabArgs& Args)
{
	SAssignNew(CrafterWidget, SQuestCrafterWidget).Editor(SharedThis(this));
	return SNew(SDockTab).Label(FText::FromString("Craft"))[ CrafterWidget.ToSharedRef() ];
}

TSharedRef<SDockTab> FQuestEditor::SpawnAITab(const FSpawnTabArgs& Args)
{
	SAssignNew(AIWidget, SQuestAIWidget).Editor(SharedThis(this));
	return SNew(SDockTab).Label(FText::FromString("AI Generate"))[ AIWidget.ToSharedRef() ];
}

TSharedRef<SDockTab> FQuestEditor::SpawnPreviewTab(const FSpawnTabArgs& Args)
{
	SAssignNew(PreviewWidget, SQuestPreviewWidget).Editor(SharedThis(this));
	return SNew(SDockTab).Label(FText::FromString("Preview"))[ PreviewWidget.ToSharedRef() ];
}

void FQuestEditor::RefreshAllViews()
{
	if (CrafterWidget.IsValid()) CrafterWidget->RefreshFromAsset();
	if (PreviewWidget.IsValid()) PreviewWidget->RefreshFromAsset();
}

void FQuestEditor::SaveAsset_Execute()
{
	FAssetEditorToolkit::SaveAsset_Execute();
	NarrativeSidecarUtils::SaveSidecar(Quest);
}

void FQuestEditor::SyncFromJson()
{
	// Confirms, wraps in an undo transaction, and leaves the asset untouched if the
	// sidecar is unreadable. MarkPackageDirty is handled inside.
	if (NarrativeSidecarUtils::ConfirmAndLoadSidecar(Quest, FText::FromString(TEXT("quest"))))
	{
		RefreshAllViews();
	}
}
