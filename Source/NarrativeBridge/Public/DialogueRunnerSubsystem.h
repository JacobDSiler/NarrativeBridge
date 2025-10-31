// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DialogueRunnerSubsystem.generated.h"

class UDialogueRunnerComponent;
class UConversationMock;

/**
 * DialogueRunnerSubsystem
 * 
 * A global subsystem that manages a single DialogueRunnerComponent instance.
 * This provides a reliable way to access the dialogue runner from anywhere in
 * Blueprints or C++ without manual setup.
 * 
 * Usage in C++:
 *   if (UDialogueRunnerSubsystem* DRS = UDialogueRunnerSubsystem::Get(this))
 *   {
 *       DRS->StartDialogue(MyConversation);
 *   }
 * 
 * Usage in Blueprints:
 *   Get DialogueRunner Subsystem (WorldContext: self) -> Start Dialogue
 */
UCLASS()
class NARRATIVEBRIDGE_API UDialogueRunnerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * Get the DialogueRunnerSubsystem instance for the given world context.
	 * 
	 * @param WorldContextObject Any UObject in the world (e.g., Actor, ActorComponent)
	 * @return The DialogueRunnerSubsystem instance, or nullptr if not available
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dialogue", meta = (WorldContext = "WorldContextObject"))
	static UDialogueRunnerSubsystem* Get(const UObject* WorldContextObject);

	/**
	 * Get or create the DialogueRunnerComponent managed by this subsystem.
	 * Creates it lazily on first access if it doesn't exist.
	 * 
	 * @param WorldContextObject Any UObject to get world context from (e.g., Actor, ActorComponent)
	 * @return The DialogueRunnerComponent instance
	 */
	UFUNCTION(BlueprintCallable, Category = "Dialogue", meta = (WorldContext = "WorldContextObject"))
	UDialogueRunnerComponent* GetOrCreateDialogueRunner(const UObject* WorldContextObject);

	/**
	 * Get the DialogueRunnerComponent if it already exists.
	 * Does not create it if it doesn't exist - returns nullptr in that case.
	 * Use GetOrCreateDialogueRunner if you want to ensure it exists.
	 * 
	 * @return The DialogueRunnerComponent instance, or nullptr if not yet created
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dialogue")
	UDialogueRunnerComponent* GetDialogueRunner() const { return DialogueRunner; }

	/**
	 * Start a dialogue conversation.
	 * 
	 * @param Conversation The conversation asset to run
	 * @param StartPageId Optional starting page ID (uses conversation's default if NAME_None)
	 */
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void StartDialogue(UConversationMock* Conversation, FName StartPageId = NAME_None);

	/**
	 * Check if a dialogue is currently running.
	 * 
	 * @return True if a dialogue is active, false otherwise
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dialogue")
	bool IsDialogueActive() const;

	/**
	 * Get the current conversation being run (if any).
	 * 
	 * @return The current conversation, or nullptr if no dialogue is active
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dialogue")
	UConversationMock* GetCurrentConversation() const;

protected:
	// USubsystem interface
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	/** The managed DialogueRunnerComponent instance */
	UPROPERTY()
	TObjectPtr<UDialogueRunnerComponent> DialogueRunner;

	/** The actor that owns the DialogueRunnerComponent */
	UPROPERTY()
	TObjectPtr<AActor> RunnerActor;

	/** Track if a conversation is currently active */
	bool bIsDialogueActive = false;

	/** Callbacks for dialogue lifecycle */
	UFUNCTION()
	void OnConversationStarted();

	UFUNCTION()
	void OnConversationFinished();
};
