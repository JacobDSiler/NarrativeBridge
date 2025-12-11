#include "NarrativeTriggerComponent.h"

#include "NarrativeQuestSubsystem.h"
#include "DialogueRunnerComponent.h"

#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "Engine/GameInstance.h"

UNarrativeTriggerComponent::UNarrativeTriggerComponent(): DialogueToStart(nullptr)
{
	PrimaryComponentTick.bCanEverTick = false;

	// Default Setup
	//UPrimitiveComponent::SetCollisionProfileName(TEXT("Trigger"));
	//SetBoxExtent(FVector(50.f, 50.f, 50.f));

	// Editor Visuals
	ShapeColor = FColor(0, 255, 255, 255); // Cyan
	bHiddenInGame = true;
}

void UNarrativeTriggerComponent::BeginPlay()
{
	Super::BeginPlay();

	// Bind the overlap event
	OnComponentBeginOverlap.AddDynamic(this, &UNarrativeTriggerComponent::OnOverlapBegin);
}

void UNarrativeTriggerComponent::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// 1. Safety Checks
	if (bHasTriggered && bTriggerOnce) 
	{
		return;
	}

	if (!OtherActor) 
	{
		return;
	}

	// 2. Player Filter
	if (bPlayerOnly)
	{
		APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
		if (OtherActor != PlayerPawn)
		{
			return;
		}
	}

	bool bDidSomething = false;
	UGameInstance* GI = GetWorld()->GetGameInstance();

	// ---------------------------------------------------------
	// QUEST LOGIC
	// ---------------------------------------------------------
	if (!QuestID.IsNone() && GI)
	{
		if (UNarrativeQuestSubsystem* QuestSys = GI->GetSubsystem<UNarrativeQuestSubsystem>())
		{
			const FString StateStr = QuestState.ToString().ToLower();

			if (StateStr == "start")         QuestSys->StartQuest(QuestID);
			else if (StateStr == "complete") QuestSys->CompleteQuest(QuestID);
			else if (StateStr == "fail")     QuestSys->FailQuest(QuestID);
			else if (StateStr == "abandon")  QuestSys->AbandonQuest(QuestID);
			else
			{
				// If it's not a keyword, maybe it's a generic stage update?
				// Implement specific logic here if your subsystem supports "SetStage(ID, Name)"
				UE_LOG(LogTemp, Warning, TEXT("NarrativeTrigger: Unknown Quest State command '%s'"), *QuestState.ToString());
			}
			
			bDidSomething = true;
		}
	}

	// ---------------------------------------------------------
	// DIALOGUE LOGIC
	// ---------------------------------------------------------
	if (DialogueToStart)
	{
		// Try to find the runner on the Player Controller first
		APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
		if (PC)
		{
			if (UDialogueRunnerComponent* Runner = PC->FindComponentByClass<UDialogueRunnerComponent>())
			{
				//Runner->StartConversation(DialogueToStart);
				bDidSomething = true;
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("NarrativeTrigger: PlayerController missing DialogueRunnerComponent!"));
			}
		}
	}

	// 3. Cleanup
	if (bDidSomething && bTriggerOnce)
	{
		bHasTriggered = true;
		
		// Optional: Disable collision to save physics cost
		SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}