#include "NarrativeTriggerComponent.h"

#include "NarrativeQuestSubsystem.h"
#include "DialogueRunnerComponent.h"

#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Engine/GameInstance.h"

UNarrativeTriggerComponent::UNarrativeTriggerComponent() : DialogueToStart(nullptr)
{
	PrimaryComponentTick.bCanEverTick = false;

	ShapeColor  = FColor(0, 255, 255, 255); // Cyan in editor
	bHiddenInGame = true;
}

void UNarrativeTriggerComponent::BeginPlay()
{
	Super::BeginPlay();
	OnComponentBeginOverlap.AddDynamic(this, &UNarrativeTriggerComponent::OnOverlapBegin);
}

void UNarrativeTriggerComponent::OnOverlapBegin(
	UPrimitiveComponent* /*OverlappedComp*/,
	AActor*              OtherActor,
	UPrimitiveComponent* /*OtherComp*/,
	int32                /*OtherBodyIndex*/,
	bool                 /*bFromSweep*/,
	const FHitResult&    /*SweepResult*/)
{
	if (!OtherActor)
		return;

	// Player-only filter
	if (bPlayerOnly)
	{
		APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
		if (OtherActor != PlayerPawn)
			return;
	}

	Fire(OtherActor);
}

void UNarrativeTriggerComponent::Fire(AActor* /*Instigator*/)
{
	// Already fired and configured to fire once
	if (bHasTriggered && bTriggerOnce)
		return;

	bool bDidSomething = false;
	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;

	// ---------------------------------------------------------
	// QUEST LOGIC
	// ---------------------------------------------------------
	if (!QuestID.IsNone() && GI)
	{
		if (UNarrativeQuestSubsystem* QuestSys = GI->GetSubsystem<UNarrativeQuestSubsystem>())
		{
			const FString StateStr = QuestState.ToString().ToLower();

			if      (StateStr == "start")    QuestSys->StartQuest(QuestID);
			else if (StateStr == "complete") QuestSys->CompleteQuest(QuestID);
			else if (StateStr == "fail")     QuestSys->FailQuest(QuestID);
			else if (StateStr == "abandon")  QuestSys->AbandonQuest(QuestID);
			else
			{
				UE_LOG(LogTemp, Warning,
					TEXT("[NarrativeTrigger] Unknown QuestState command '%s'. Expected: Start, Complete, Fail, Abandon."),
					*QuestState.ToString());
			}

			bDidSomething = true;
		}
	}

	// ---------------------------------------------------------
	// DIALOGUE LOGIC
	// Fixed: previously found the runner but never called StartConversation.
	// Now uses StartConversationWithAsset so the runner properly transitions.
	// ---------------------------------------------------------
	if (DialogueToStart)
	{
		APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
		if (PC)
		{
			UDialogueRunnerComponent* Runner = PC->FindComponentByClass<UDialogueRunnerComponent>();
			if (!Runner)
			{
				// Also check the player pawn — some setups put the runner there
				if (APawn* Pawn = PC->GetPawn())
					Runner = Pawn->FindComponentByClass<UDialogueRunnerComponent>();
			}

			if (Runner)
			{
				Runner->StartConversationWithAsset(DialogueToStart);
				bDidSomething = true;
			}
			else
			{
				UE_LOG(LogTemp, Warning,
					TEXT("[NarrativeTrigger] No UDialogueRunnerComponent found on PlayerController or Pawn. "
					     "Add one to use dialogue triggers."));
			}
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[NarrativeTrigger] No PlayerController found."));
		}
	}

	// ---------------------------------------------------------
	// Consume the trigger if configured to fire once
	// ---------------------------------------------------------
	if (bDidSomething && bTriggerOnce)
	{
		bHasTriggered = true;
		SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}
