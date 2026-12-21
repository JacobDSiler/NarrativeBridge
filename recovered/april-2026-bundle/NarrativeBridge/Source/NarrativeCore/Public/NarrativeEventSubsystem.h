#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NarrativeEventSubsystem.generated.h"

USTRUCT(BlueprintType)
struct NARRATIVECORE_API FNB_EventPayload
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TMap<FName, FString> Data;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnNarrativeEvent, FName, Name, const FNB_EventPayload&, Payload);

UCLASS()
class NARRATIVECORE_API UNarrativeEventSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable)
	void BroadcastEvent(FName Name, const FNB_EventPayload& Payload) { OnEvent.Broadcast(Name, Payload); }

	UPROPERTY(BlueprintAssignable)
	FOnNarrativeEvent OnEvent;
};
