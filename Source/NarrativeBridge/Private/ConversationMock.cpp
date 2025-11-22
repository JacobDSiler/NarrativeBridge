#include "ConversationMock.h"

#include "DialogueJsonHelpers.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"

void UConversationMock::PreviewConversation()
{
}

#if WITH_EDITOR
void UConversationMock::ExportToSidecar()
{
        FString OutputJson;
        if (!UDialogueJsonHelpers::ExportConversationToJson(this, OutputJson, GWarn))
        {
                return;
        }

        FString SidecarPath = SourceJsonPath;
        if (SidecarPath.IsEmpty())
        {
                SidecarPath = FPackageName::LongPackageNameToFilename(GetOutermost()->GetName(), TEXT(".json"));
        }

        if (FFileHelper::SaveStringToFile(OutputJson, *SidecarPath))
        {
                SourceJsonPath = SidecarPath;
        }
}

void UConversationMock::ImportFromSidecar()
{
        FString SidecarPath = SourceJsonPath;
        if (SidecarPath.IsEmpty())
        {
                SidecarPath = FPackageName::LongPackageNameToFilename(GetOutermost()->GetName(), TEXT(".json"));
        }

        FString JsonText;
        if (!FFileHelper::LoadFileToString(JsonText, *SidecarPath))
        {
                if (GWarn)
                {
                        GWarn->Logf(ELogVerbosity::Error, TEXT("Cannot read sidecar JSON: %s"), *SidecarPath);
                }
                return;
        }

        if (UDialogueJsonHelpers::ImportConversationFromJson(this, JsonText, GWarn))
        {
                SourceJsonPath = SidecarPath;
                MarkPackageDirty();
        }
}

void UConversationMock::PostSaveRoot(FObjectPostSaveRootContext Context)
{
        Super::PostSaveRoot(Context);
        ExportToSidecar();
}
#endif
