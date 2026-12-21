#include "NarrativeGameContextAssetActions.h"
#include "NarrativeGameContextEditor.h"

void FNarrativeGameContextAssetActions::OpenAssetEditor(
	const TArray<UObject*>& InObjects,
	TSharedPtr<IToolkitHost> EditWithinLevelEditor)
{
	for (UObject* Obj : InObjects)
		if (UNarrativeGameContext* Asset = Cast<UNarrativeGameContext>(Obj))
		{
			TSharedRef<FNarrativeGameContextEditor> Editor =
				MakeShared<FNarrativeGameContextEditor>();
			Editor->InitEditor(
				EditWithinLevelEditor.IsValid()
					? EToolkitMode::WorldCentric : EToolkitMode::Standalone,
				EditWithinLevelEditor, Asset);
		}
}
