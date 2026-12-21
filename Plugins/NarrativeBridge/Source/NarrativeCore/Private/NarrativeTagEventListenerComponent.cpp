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

	// Bind to runners already alive
	BindToAllRunnersInWorld();

	// Re-scan next tick to catch runners that start in the same frame
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick([this]()
		{
			if (IsValid(this))
				BindToAllRunnersInWorld();
		});
	}
}

void UNarrativeTagEventListenerComponent::BindToAllRunnersInWorld()
{
	UWorld* World = GetWorld();
	if (!World) return;

	int32 FoundCount = 0;
	for (TObjectIterator<UDialogueRunnerComponent> It; It; ++It)
	{
		UDialogueRunnerComponent* Runner = *It;
		if (!IsValid(Runner) || Runner->GetWorld() != World)
			continue;

		BindToRunner(Runner);
		++FoundCount;
	}

	UE_LOG(LogTemp, Log,
		TEXT("[TagEventListener] %s — BindToAllRunnersInWorld found %d runner(s). Listening for tag key: \"%s\""),
		*GetNameSafe(GetOwner()), FoundCount, *EventTag.ToString());
}

void UNarrativeTagEventListenerComponent::BindToRunner(UDialogueRunnerComponent* Runner)
{
	if (!IsValid(Runner))
		return;

	// Remove before adding to prevent double-binding across multiple scans
	Runner->OnTagNative.RemoveAll(this);
	Runner->OnTag.RemoveDynamic(this, &UNarrativeTagEventListenerComponent::HandleDialogueTag);

	Runner->OnTagNative.AddUObject(this, &UNarrativeTagEventListenerComponent::HandleDialogueTag);
	Runner->OnTag.AddDynamic(this, &UNarrativeTagEventListenerComponent::HandleDialogueTag);

	UE_LOG(LogTemp, Log,
		TEXT("[TagEventListener] %s bound to DialogueRunnerComponent on \"%s\"."),
		*GetNameSafe(GetOwner()), *GetNameSafe(Runner->GetOwner()));
}

void UNarrativeTagEventListenerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UWorld* World = GetWorld();
	for (TObjectIterator<UDialogueRunnerComponent> It; It; ++It)
	{
		UDialogueRunnerComponent* Runner = *It;
		if (!IsValid(Runner) || (World && Runner->GetWorld() != World))
			continue;

		Runner->OnTagNative.RemoveAll(this);
		Runner->OnTag.RemoveDynamic(this, &UNarrativeTagEventListenerComponent::HandleDialogueTag);
	}
	Super::EndPlay(EndPlayReason);
}

void UNarrativeTagEventListenerComponent::HandleDialogueTag(FName Key, const FString& Value)
{
	// Log EVERY incoming tag so we can see what's actually arriving, regardless
	// of whether it matches EventTag. This is the primary debug tool.
	UE_LOG(LogTemp, Log,
		TEXT("[TagEventListener] %s — tag received: Key=\"%s\" Value=\"%s\" | Listening for: \"%s\" | Match=%s"),
		*GetNameSafe(GetOwner()),
		*Key.ToString(),
		*Value,
		*EventTag.ToString(),
		(!EventTag.IsNone() && Key == EventTag) ? TEXT("YES") : TEXT("NO"));

	if (!EventTag.IsNone() && Key != EventTag)
		return;

	OnTagTriggered.Broadcast(Key, Value);
}
