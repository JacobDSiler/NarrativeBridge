#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NBTestBootstrap.generated.h"

class UConversationMock;

/**
 * Minimal auto-test actor for NarrativeBridge.
 * Simply drop into a level and press Play.
 * 
 * This now uses UDialogueRunnerSubsystem to obtain the global DialogueRunner
 * instead of creating its own component instance.
 */
UCLASS()
class NARRATIVEBRIDGE_API ANBTestBootstrap : public AActor
{
	GENERATED_BODY()

public:
	ANBTestBootstrap();

protected:
	virtual void BeginPlay() override;

private:
	/** Creates an in-memory conversation for testing */
	UConversationMock* CreateTestConversation() const;
};