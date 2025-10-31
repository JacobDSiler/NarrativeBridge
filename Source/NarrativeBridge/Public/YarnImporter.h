// #pragma once
// #include "CoreMinimal.h"
// #include "JsonObjectConverter.h"
// #include "DialogueConversation.h" // whatever defines FNB_DialoguePage etc.
// #include "YarnImporter.generated.h"
//
// USTRUCT()
// struct FYarnNode
// {
// 	GENERATED_BODY()
// 	UPROPERTY() FString title;
// 	UPROPERTY() FString body;
// 	UPROPERTY() TArray<FString> tags;
// };
//
// UCLASS()
// class NARRATIVEBRIDGEEDITOR_API UYarnImporter : public UObject
// {
// 	GENERATED_BODY()
//
// public:
// 	UFUNCTION(BlueprintCallable, Category="Narrative|Import")
// 	static UDialogueConversation* ImportYarnJSON(const FString& FilePath);
// };