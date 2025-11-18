// NarrativeTagEventListenerComponent.h
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NarrativeTagEventListenerComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FDialogueTagTriggeredSignature, FName, TagKey, const FString&, TagValue);

/**
 * Component that listens for NarrativeBridge tag events broadcast
 * from dialogue runner components in the same world or game instance.
 */
UCLASS(ClassGroup=(Narrative), meta=(BlueprintSpawnableComponent))
class NARRATIVEBRIDGE_API UNarrativeTagEventListenerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNarrativeTagEventListenerComponent();

	/** Tag key this component listens for (e.g. "Unlock_Gate"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Narrative|TagEvent")
	FName EventTag;

	/** Called when the event fires for this tag. */
	UPROPERTY(BlueprintAssignable, Category = "Narrative|TagEvent")
	FDialogueTagTriggeredSignature OnTagTriggered;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleDialogueTag(FName Key, const FString& Value);
};