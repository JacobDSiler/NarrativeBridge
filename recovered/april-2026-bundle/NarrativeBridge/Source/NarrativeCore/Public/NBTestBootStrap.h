#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NBTestBootstrap.generated.h"

class UDialogueRunnerComponent;
class UConversationMock;

/**
 * Minimal auto-test actor for NarrativeCore.
 * Simply drop into a level and press Play.
 */
UCLASS()
class NARRATIVECORE_API ANBTestBootstrap : public AActor
{
	GENERATED_BODY()

public:
	ANBTestBootstrap();

protected:
	virtual void BeginPlay() override;

private:
	/** Runner component executes the conversation logic */
	UPROPERTY(VisibleAnywhere, Category="Dialogue")
	UDialogueRunnerComponent* RunnerComponent;

	/** Creates an in-memory conversation for testing */
	UConversationMock* CreateTestConversation() const;
};