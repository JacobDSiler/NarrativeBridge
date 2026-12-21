#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "DialogueUIManager.generated.h"

class SDialogueMenu;
class UDialogueRunnerComponent;
class APlayerController;

/**
 * Blueprint-accessible wrapper around the Slate Dialogue UI.
 * Handles showing/hiding and temporarily locking player input.
 */
UCLASS(BlueprintType)
class NARRATIVECORE_API UDialogueUIManager : public UObject
{
	GENERATED_BODY()

public:
	/** Initialize the UI manager with an owning PlayerController */
	UFUNCTION(BlueprintCallable, Category="Dialogue")
	void Initialize(APlayerController* InPlayerController);

	/** Show the dialogue panel and bind it to a Dialogue Runner component */
	UFUNCTION(BlueprintCallable, Category="Dialogue")
	void ShowDialogue(UDialogueRunnerComponent* Runner);

	/** Hide the dialogue panel and clean up */
	UFUNCTION(BlueprintCallable, Category="Dialogue")
	void HideDialogue();

protected:
	UPROPERTY()
	TObjectPtr<APlayerController> OwningController;

	TSharedPtr<class SDialogueMenu> DialogueWidget;
};