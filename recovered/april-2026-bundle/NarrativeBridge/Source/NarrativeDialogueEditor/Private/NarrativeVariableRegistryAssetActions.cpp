#include "NarrativeVariableRegistryAssetActions.h"
#include "NarrativeRegistryEditor.h"

void FNarrativeVariableRegistryAssetActions::OpenAssetEditor(
	const TArray<UObject*>& InObjects,
	TSharedPtr<IToolkitHost> EditWithinLevelEditor)
{
	for (UObject* Obj : InObjects)
	{
		if (UNarrativeVariableRegistry* Registry =
			Cast<UNarrativeVariableRegistry>(Obj))
		{
			TSharedRef<FNarrativeVariableRegistryEditor> Editor =
				MakeShared<FNarrativeVariableRegistryEditor>();

			Editor->InitEditor(
				EditWithinLevelEditor.IsValid()
					? EToolkitMode::WorldCentric
					: EToolkitMode::Standalone,
				EditWithinLevelEditor,
				Registry);
		}
	}
}
