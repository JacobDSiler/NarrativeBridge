#include "DialoguePlayerController.h"
#include "DialogueUIManager.h"
#include "DialogueRunnerComponent.h"

void ADialoguePlayerController::HandleDialogueStarted(UDialogueRunnerComponent* Runner)
{
	UE_LOG(LogTemp, Warning, TEXT("DialoguePlayerController: DialogueStarted from %s"), *GetNameSafe(Runner));

	if (!DialogueUIManager)
	{
		DialogueUIManager = NewObject<UDialogueUIManager>(this);
		if (DialogueUIManager)
			DialogueUIManager->Initialize(this);
	}

	if (DialogueUIManager && Runner)
	{
		DialogueUIManager->ShowDialogue(Runner);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("DialoguePlayerController: Missing UI Manager or invalid Runner."));
	}
}

void ADialoguePlayerController::HandleDialogueFinished(UDialogueRunnerComponent* Runner)
{
	UE_LOG(LogTemp, Warning, TEXT("DialoguePlayerController: DialogueFinished from %s"), *GetNameSafe(Runner));

	if (DialogueUIManager)
	{
		DialogueUIManager->HideDialogue();
	}
}

void ADialoguePlayerController::ShowDialogue(UDialogueRunnerComponent* Runner)
{
	HandleDialogueStarted(Runner);
}

void ADialoguePlayerController::HideDialogue()
{
	if (DialogueUIManager)
	{
		DialogueUIManager->HideDialogue();
	}
}