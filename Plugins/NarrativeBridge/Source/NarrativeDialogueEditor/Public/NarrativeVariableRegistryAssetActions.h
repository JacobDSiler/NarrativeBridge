#pragma once
#include "CoreMinimal.h"
#include "AssetTypeActions_Base.h"
#include "NarrativeVariableRegistry.h"

class FNarrativeVariableRegistryAssetActions : public FAssetTypeActions_Base
{
public:
	virtual FText GetName() const override
	{
		return FText::FromString("Narrative Variable Registry");
	}
	virtual FColor GetTypeColor() const override
	{
		return FColor(80, 200, 120); // Green — matches the plugin branding
	}
	virtual UClass* GetSupportedClass() const override
	{
		return UNarrativeVariableRegistry::StaticClass();
	}
	virtual uint32 GetCategories() override
	{
		return EAssetTypeCategories::Misc;
	}
	virtual void OpenAssetEditor(const TArray<UObject*>& InObjects,
		TSharedPtr<IToolkitHost> EditWithinLevelEditor) override;
};
