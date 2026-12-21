#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "QuestAsset.generated.h"
UENUM(BlueprintType)
enum class ENB_QuestState : uint8 { NotStarted, Started, Completed, Failed };
USTRUCT(BlueprintType)
struct NARRATIVECORE_API FNB_QuestObjective {
	GENERATED_BODY()
	UPROPERTY(EditAnywhere) FName Id;
	UPROPERTY(EditAnywhere) FText Description;
	UPROPERTY(EditAnywhere) TMap<FName,FString> Conditions; // require="expr", event="some.name"
	UPROPERTY(EditAnywhere) TMap<FName,FString> OnComplete; // set, event, addtag
};
UCLASS(BlueprintType)
class NARRATIVECORE_API UQuestAsset : public UDataAsset {
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere) FName QuestId;
	UPROPERTY(EditAnywhere) TArray<FNB_QuestObjective> Objectives;
};
