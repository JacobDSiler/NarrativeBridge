// NarrativeTagEventListenerComponent.cpp
#include "NarrativeTagEventListenerComponent.h"
#include "DialogueRunnerComponent.h"
#include "Kismet/GameplayStatics.h"

UNarrativeTagEventListenerComponent::UNarrativeTagEventListenerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UNarrativeTagEventListenerComponent::BeginPlay()
{
	Super::BeginPlay();

	// Iterate through all DialogueRunnerComponents in this world/session.
	for (TObjectIterator<UDialogueRunnerComponent> It; It; ++It)
	{
		if (It->GetWorld() != GetWorld())
			continue;

		UDialogueRunnerComponent* Runner = *It;
		if (!Runner)
			continue;

		// --- Native delegate binding (AddUObject) ---
		Runner->OnTagNative.AddUObject(
			this, &UNarrativeTagEventListenerComponent::HandleDialogueTag
		);

		// --- Blueprint-friendly delegate binding (AddDynamic) ---
		Runner->OnTag.AddDynamic(
			this, &UNarrativeTagEventListenerComponent::HandleDialogueTag
		);
	}
}

void UNarrativeTagEventListenerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (TObjectIterator<UDialogueRunnerComponent> It; It; ++It)
	{
		if (It->GetWorld() != GetWorld())
			continue;

		UDialogueRunnerComponent* Runner = *It;
		if (!Runner)
			continue;

		// Remove all native bindings to this object
		Runner->OnTagNative.RemoveAll(this);

		// Remove dynamic bindings properly
		Runner->OnTag.RemoveDynamic(
			this, &UNarrativeTagEventListenerComponent::HandleDialogueTag
		);
	}

	Super::EndPlay(EndPlayReason);
}

void UNarrativeTagEventListenerComponent::HandleDialogueTag(FName Key, const FString& Value)
{
	if (!EventTag.IsNone() && Key == EventTag)
	{
		UE_LOG(LogTemp, Log, TEXT("[%s] TagTriggered: %s = %s"),
			*GetOwner()->GetName(), *Key.ToString(), *Value);

		// Fire this component’s own Blueprint event
		OnTagTriggered.Broadcast(Key, Value);
	}
}