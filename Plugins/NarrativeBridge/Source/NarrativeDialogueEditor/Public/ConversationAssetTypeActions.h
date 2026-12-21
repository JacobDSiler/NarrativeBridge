#pragma once

#include "CoreMinimal.h"
#include "AssetTypeActions_Base.h"

class FConversationAssetEditor;
class UConversationMock;

/** Asset type actions to open the custom conversation editor. */
class FConversationAssetTypeActions : public FAssetTypeActions_Base
{
public:
        virtual FText GetName() const override;
        virtual FColor GetTypeColor() const override { return FColor::Cyan; }
        virtual UClass* GetSupportedClass() const override;
        virtual uint32 GetCategories() override;
        virtual void OpenAssetEditor(const TArray<UObject*>& InObjects, TSharedPtr<class IToolkitHost> EditWithinLevelEditor = TSharedPtr<IToolkitHost>()) override;
};

