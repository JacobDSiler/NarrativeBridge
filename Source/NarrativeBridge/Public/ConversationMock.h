#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#if WITH_EDITOR
#include "UObject/ObjectSaveContext.h"
#endif
#include "ConversationMock.generated.h"

USTRUCT(BlueprintType)
struct NARRATIVEBRIDGE_API FNB_DialogueLine
{
        GENERATED_BODY()

        UPROPERTY(EditAnywhere, BlueprintReadOnly)
        FName Speaker;

        UPROPERTY(EditAnywhere, BlueprintReadOnly)
        FText Text;

        UPROPERTY(EditAnywhere, BlueprintReadOnly)
        TMap<FName, FString> Tags;
};

USTRUCT(BlueprintType)
struct NARRATIVEBRIDGE_API FNB_DialogueChoice
{
        GENERATED_BODY()

        UPROPERTY(EditAnywhere, BlueprintReadOnly)
        FText Text;

        UPROPERTY(EditAnywhere, BlueprintReadOnly)
        TMap<FName, FString> Tags;
};

USTRUCT(BlueprintType)
struct NARRATIVEBRIDGE_API FNB_DialoguePage
{
        GENERATED_BODY()

        UPROPERTY(EditAnywhere, BlueprintReadOnly)
        FName PageId;

        UPROPERTY(EditAnywhere, BlueprintReadOnly)
        TArray<FNB_DialogueLine> Lines;

        UPROPERTY(EditAnywhere, BlueprintReadOnly)
        TArray<FNB_DialogueChoice> Choices;

        UPROPERTY(EditAnywhere, BlueprintReadOnly)
        TMap<FName, FString> Tags;
};

UCLASS(BlueprintType)
class NARRATIVEBRIDGE_API UConversationMock : public UDataAsset
{
        GENERATED_BODY()
public:
        UPROPERTY(EditAnywhere, BlueprintReadOnly)
        FName StartPageId;

        UPROPERTY(EditAnywhere, BlueprintReadOnly)
        TArray<FNB_DialoguePage> Pages;

#if WITH_EDITORONLY_DATA
        UPROPERTY(EditAnywhere, Category="Import")
        FString SourceJsonPath;
#endif

        const FNB_DialoguePage* FindPage(FName Id) const
        {
                for (const auto& P : Pages)
                        if (P.PageId == Id)
                                return &P;
                return nullptr;
        }

        void PreviewConversation();

#if WITH_EDITOR
        UFUNCTION(CallInEditor)
        void ExportToSidecar();

        UFUNCTION(CallInEditor)
        void ImportFromSidecar();

        virtual void PostSaveRoot(FObjectPostSaveRootContext Context) override;
#endif
};
