#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "DialoguePlayerController.generated.h"

class UDialogueUIManager;
class UDialogueRunnerComponent;

/**
 * Custom PlayerController that owns a DialogueUIManager,
 * allowing Blueprint & C++ access to the dialogue interface.
 */
UCLASS()
class NARRATIVEBRIDGE_API ADialoguePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ADialoguePlayerController();

	/** Show the dialogue UI via the manager */
	UFUNCTION(BlueprintCallable, Category="Dialogue")
	void ShowDialogue(UDialogueRunnerComponent* NewRunner);

	/** Hide the dialogue UI */
	UFUNCTION(BlueprintCallable, Category="Dialogue")
	void HideDialogue();
	UFUNCTION(BlueprintCallable, Category="Dialogue")
	void HandleDialogueStarted();
	UFUNCTION(BlueprintCallable, Category="Dialogue")
	void HandleDialogueFinished();

protected:
	// Pointer to the manager UObject we create at runtime
	UPROPERTY()
	TObjectPtr<UDialogueUIManager> DialogueUIManager;

	UPROPERTY()
	UDialogueRunnerComponent* Runner;

public:
	[[nodiscard]] UDialogueRunnerComponent* GetDialogueRunner() const
	{
		return Runner;
	}
};