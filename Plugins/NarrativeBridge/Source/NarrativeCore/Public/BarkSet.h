 #pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "BarkSet.generated.h"
USTRUCT(BlueprintType)
struct NARRATIVECORE_API FNB_BarkEntry {
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Text;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Priority = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Weight = 1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float CooldownSeconds = 5.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TMap<FName,FString> Tags; // require, voice, sfx...
	mutable double NextAllowedTime = 0.0;
};

UCLASS(BlueprintType)
class NARRATIVECORE_API UBarkSet : public UDataAsset {
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FGameplayTagContainer ContextTags;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<FNB_BarkEntry> Entries;
};
