#include "DialogueUIManager.h"
#include "SDialogueMenu.h"
#include "DialogueRunnerComponent.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"

void UDialogueUIManager::Initialize(APlayerController* InPlayerController)
{
	OwningController = InPlayerController;
}

void UDialogueUIManager::ShowDialogue(UDialogueRunnerComponent* Runner)
{

	UE_LOG(LogTemp, Warning, TEXT("[DialogueUIManager] ShowDialogue called with runner %s"),
		   *GetNameSafe(Runner));
	
	if (!Runner)
	{
		UE_LOG(LogTemp, Error, TEXT("UDialogueUIManager::ShowDialogue received nullptr Runner."));
		return;
	}

	if (GEngine && GEngine->GameViewport)
	{
		// Create Slate dialogue UI
		SAssignNew(DialogueWidget, SDialogueMenu);

		DialogueWidget->BindToRunner(Runner);
		DialogueWidget->SetMenuVisible(true);

		GEngine->GameViewport->AddViewportWidgetContent(DialogueWidget.ToSharedRef(), 10);

		// Lock input and show cursor through the controller
		if (OwningController)
		{
			OwningController->SetInputMode(FInputModeUIOnly());
			OwningController->bShowMouseCursor = true;
		}
	}
}

void UDialogueUIManager::HideDialogue()
{
	if (GEngine && GEngine->GameViewport && DialogueWidget.IsValid())
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(DialogueWidget.ToSharedRef());
		DialogueWidget.Reset();
	}

	// Restore normal game input
	if (OwningController)
	{
		OwningController->SetInputMode(FInputModeGameOnly());
		OwningController->bShowMouseCursor = false;
	}
}