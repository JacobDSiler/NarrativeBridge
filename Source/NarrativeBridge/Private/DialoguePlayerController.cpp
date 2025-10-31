#include "DialoguePlayerController.h"
#include "DialogueUIManager.h"
#include "DialogueRunnerComponent.h"

ADialoguePlayerController::ADialoguePlayerController()
{
	// optional setup here
}

void ADialoguePlayerController::ShowDialogue(UDialogueRunnerComponent* NewRunner)
{
	if (!DialogueUIManager)
	{
		DialogueUIManager = NewObject<UDialogueUIManager>(this);
		DialogueUIManager->Initialize(this); // pass ourselves so manager can handle input
	}

	if (DialogueUIManager)
	{
		DialogueUIManager->ShowDialogue(GetDialogueRunner());
	}
}

void ADialoguePlayerController::HideDialogue()
{
	if (DialogueUIManager)
	{
		DialogueUIManager->HideDialogue();
	}
}

void ADialoguePlayerController::HandleDialogueStarted()
{
	UE_LOG(LogTemp, Warning, TEXT("PlayerController: DialogueStarted from %s"), *GetNameSafe(Runner));

	if (!DialogueUIManager)
	{
		DialogueUIManager = NewObject<UDialogueUIManager>(this);
		DialogueUIManager->Initialize(this);
	}
	
	ShowDialogue(GetDialogueRunner());
}

void ADialoguePlayerController::HandleDialogueFinished()
{
	UE_LOG(LogTemp, Warning, TEXT("PlayerController: DialogueFinished from %s"), *GetNameSafe(Runner));
	
	HideDialogue();
}
