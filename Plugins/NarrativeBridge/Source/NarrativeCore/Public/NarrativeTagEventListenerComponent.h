// NarrativeTagEventListenerComponent.h
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NarrativeTagEventListenerComponent.generated.h"

class UDialogueRunnerComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FDialogueTagTriggeredSignature, FName, TagKey, const FString&, TagValue);

/**
 * Add this component to any actor that needs to respond to dialogue tag events.
 *
 * Set EventTag to the tag key you want to listen for (e.g. "DropCube").
 * Leave EventTag as None to receive ALL tags from any runner in the world.
 *
 * Bind the OnTagTriggered event in Blueprint to respond.
 *
 * Spawn-order safe: binds immediately to existing runners and re-scans on
 * the next tick so actors in the same frame are always caught regardless of
 * BeginPlay order.
 */
UCLASS(ClassGroup=(Narrative), meta=(BlueprintSpawnableComponent))
class NARRATIVECORE_API UNarrativeTagEventListenerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNarrativeTagEventListenerComponent();

	/**
	 * The tag key this component listens for (e.g. "DropCube", "UnlockGate").
	 * Leave as None to receive every tag from every runner — useful for
	 * debug actors or catch-all event routers.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Narrative|TagEvent")
	FName EventTag;

	/** Fires when a matching tag is received. Bind this in Blueprint. */
	UPROPERTY(BlueprintAssignable, Category="Narrative|TagEvent")
	FDialogueTagTriggeredSignature OnTagTriggered;

	/**
	 * Manually bind this listener to a specific runner.
	 * Useful when a runner is spawned dynamically after BeginPlay.
	 * Safe to call multiple times — will not double-bind.
	 */
	UFUNCTION(BlueprintCallable, Category="Narrative|TagEvent")
	void BindToRunner(UDialogueRunnerComponent* Runner);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Scans the world and binds to every runner found. */
	void BindToAllRunnersInWorld();

	UFUNCTION()
	void HandleDialogueTag(FName Key, const FString& Value);
};
