#include "ConversationAssetTypeActions.h"

#include "ConversationAssetEditor.h"
#include "DialogueRunnerComponent.h"
#include "Toolkits/IToolkitHost.h"
#include "Editor.h"
#include "Subsystems/AssetEditorSubsystem.h"

FText FConversationAssetTypeActions::GetName() const
{
        return FText::FromString(TEXT("Conversation Editor"));
}

UClass* FConversationAssetTypeActions::GetSupportedClass() const
{
        return UConversationMock::StaticClass();
}

uint32 FConversationAssetTypeActions::GetCategories()
{
        return EAssetTypeCategories::Misc;
}

void FConversationAssetTypeActions::OpenAssetEditor(const TArray<UObject*>& InObjects, TSharedPtr<IToolkitHost> EditWithinLevelEditor)
{
        const EToolkitMode::Type Mode = EditWithinLevelEditor.IsValid() ? EToolkitMode::WorldCentric : EToolkitMode::Standalone;

        for (UObject* Obj : InObjects)
        {
                if (UConversationMock* Conversation = Cast<UConversationMock>(Obj))
                {
                        TSharedRef<FConversationAssetEditor> Editor = MakeShared<FConversationAssetEditor>();
                        Editor->InitConversationEditor(Conversation, Mode, EditWithinLevelEditor);
                }
        }
}

