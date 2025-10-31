#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "DialogueRunnerComponent.h"
#include "DialoguePlayerController.generated.h"

class UDialogueUIManager;

UCLASS()
class NARRATIVEBRIDGE_API ADialoguePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	// Called by UI manager or other code to show/hide dialogue (keep these public if already present)
	UFUNCTION(BlueprintCallable)
	void ShowDialogue(UDialogueRunnerComponent* Runner);

	UFUNCTION(BlueprintCallable)
	void HideDialogue();

	// Handlers to bind to runner events
	UFUNCTION()
	void HandleDialogueStarted(UDialogueRunnerComponent* Runner);

	UFUNCTION()
	void HandleDialogueFinished(UDialogueRunnerComponent* Runner);

private:
	// keep the UI manager around between conversations
	UPROPERTY()
	UDialogueUIManager* DialogueUIManager;
};