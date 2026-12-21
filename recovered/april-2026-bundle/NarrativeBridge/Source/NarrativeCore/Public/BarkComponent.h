 #pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BarkSet.h"
#include "BarkComponent.generated.h"
UCLASS(ClassGroup=(Narrative), meta=(BlueprintSpawnableComponent))
class NARRATIVECORE_API UBarkComponent : public UActorComponent {
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere) UBarkSet* BarkSet = nullptr;
	UFUNCTION(BlueprintCallable)
	bool TryPlayBark(const FGameplayTagContainer& WorldContextTags, FText& OutText);
};
