#pragma once
#include "CoreMinimal.h"
#include "AssetTypeActions_Base.h"
#include "NarrativeGameContext.h"

class FNarrativeGameContextAssetActions : public FAssetTypeActions_Base
{
public:
	virtual FText    GetName()           const override { return FText::FromString("Narrative Game Context"); }
	virtual FColor   GetTypeColor()      const override { return FColor(150, 80, 220); }
	virtual UClass*  GetSupportedClass() const override { return UNarrativeGameContext::StaticClass(); }
	virtual uint32   GetCategories()           override { return EAssetTypeCategories::Misc; }
	virtual void     OpenAssetEditor(const TArray<UObject*>& InObjects,
		TSharedPtr<IToolkitHost> EditWithinLevelEditor) override;
};
