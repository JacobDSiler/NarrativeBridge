#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NarrativeEventSubsystem.generated.h"

USTRUCT(BlueprintType)
struct FNB_EventPayload
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Narrative|Events")
	TMap<FName, FString> Data;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnNarrativeEvent, FName, Name, const FNB_EventPayload&, Payload);

/**
 * Game-instance subsystem that fans out named narrative events to any
 * listener (Blueprint OnEvent binding, C++ AddDynamic, or a Python
 * script that hooks the delegate via `unreal.NarrativeEventSubsystem`).
 *
 * Payload is a free-form `TMap<FName, FString>` so authors can attach
 * whatever context each event needs without requiring a new USTRUCT.
 */
UCLASS()
class NARRATIVECORE_API UNarrativeEventSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category="Narrative|Events")
	void BroadcastEvent(FName Name, const FNB_EventPayload& Payload) { OnEvent.Broadcast(Name, Payload); }

	/**
	 * Fires every time `BroadcastEvent` is called. Bind in Blueprint
	 * (Event Graph → Assign On Event) or in C++ via AddDynamic.
	 */
	UPROPERTY(BlueprintAssignable, Category="Narrative|Events")
	FOnNarrativeEvent OnEvent;
};
