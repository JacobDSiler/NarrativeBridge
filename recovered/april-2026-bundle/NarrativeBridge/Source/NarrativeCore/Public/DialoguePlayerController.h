#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "DialoguePlayerController.generated.h"

class UDialogueUIManager;
class UDialogueRunnerComponent;

UCLASS()
class NARRATIVECORE_API ADialoguePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable) void ShowDialogue(UDialogueRunnerComponent* Runner);
	UFUNCTION(BlueprintCallable) void HideDialogue();

	UFUNCTION() void HandleDialogueStarted(UDialogueRunnerComponent* Runner);
	UFUNCTION() void HandleDialogueFinished(UDialogueRunnerComponent* Runner);

private:
	UPROPERTY() UDialogueUIManager* DialogueUIManager = nullptr;
};