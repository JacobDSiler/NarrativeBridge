#include "DialoguePlayerController.h"
#include "DialogueUIManager.h"
#include "UObject/NameTypes.h"
#include "Engine/World.h"

void ADialoguePlayerController::HandleDialogueStarted(UDialogueRunnerComponent* Runner)
{
	UE_LOG(LogTemp, Warning, TEXT("DialoguePlayerController: DialogueStarted from %s"), *GetNameSafe(Runner));
	if (!DialogueUIManager)
	{
		DialogueUIManager = NewObject<UDialogueUIManager>(this);
		if (DialogueUIManager)
		{
			DialogueUIManager->Initialize(this);
		}
	}
	if (DialogueUIManager && Runner)
	{
		DialogueUIManager->ShowDialogue(Runner);
	}
}

void ADialoguePlayerController::HandleDialogueFinished(UDialogueRunnerComponent* Runner)
{
	UE_LOG(LogTemp, Warning, TEXT("DialoguePlayerController: DialogueFinished from %s"), *GetNameSafe(Runner));
	if (DialogueUIManager)
	{
		DialogueUIManager->HideDialogue();
		// optionally keep DialogueUIManager for reuse or null it out if desired
	}
}

void ADialoguePlayerController::ShowDialogue(UDialogueRunnerComponent* Runner)
{
	// If you already have ShowDialogue implementation, ensure it accepts the Runner pointer
	HandleDialogueStarted(Runner);
}

void ADialoguePlayerController::HideDialogue()
{
	if (DialogueUIManager)
	{
		DialogueUIManager->HideDialogue();
	}
}