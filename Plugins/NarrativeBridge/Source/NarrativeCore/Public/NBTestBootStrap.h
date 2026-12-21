// Copyright Jacob Siler. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
// NOTE: this must match the header's filename exactly, including case. UHT derives the
// generated header name from the file, and on case-sensitive filesystems (Mac, Linux,
// and Epic's own build machines) a mismatched capital fails the build outright.
#include "NBTestBootStrap.generated.h"

class UDialogueRunnerComponent;
class UConversationAsset;

/**
 * Quick Start actor for NarrativeBridge.
 *
 * Drop this into any level and press Play to verify your dialogue system works.
 * - If a Conversation Asset is assigned, it plays that.
 * - If no asset is assigned, it creates a built-in demo conversation.
 * - Automatically starts the conversation on BeginPlay.
 *
 * Find it in the Place Actors panel under "Narrative".
 */
UCLASS(Blueprintable, meta=(DisplayName="Narrative Quick Start"))
class NARRATIVECORE_API ANarrativeBridgeQuickStart : public AActor
{
	GENERATED_BODY()

public:
	ANarrativeBridgeQuickStart();

	/** The conversation to play. Leave empty to use the built-in demo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Narrative",
		meta=(ToolTip="Assign a Conversation Asset to play. Leave empty for a built-in demo conversation."))
	UConversationAsset* Conversation;

	/** If true, the conversation starts automatically when the level begins. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Narrative")
	bool bAutoStart = true;

	/** Start (or restart) the conversation. Call from Blueprint or C++. */
	UFUNCTION(BlueprintCallable, Category="Narrative")
	void StartConversation();

	/** The dialogue runner component on this actor. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Narrative")
	UDialogueRunnerComponent* DialogueRunner;

protected:
	virtual void BeginPlay() override;

private:
	UConversationAsset* CreateDemoConversation() const;
};

