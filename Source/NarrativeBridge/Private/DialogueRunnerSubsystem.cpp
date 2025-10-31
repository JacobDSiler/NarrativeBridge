// Copyright Epic Games, Inc. All Rights Reserved.

#include "DialogueRunnerSubsystem.h"
#include "DialogueRunnerComponent.h"
#include "Kismet/GameplayStatics.h"

UDialogueRunnerSubsystem* UDialogueRunnerSubsystem::Get(const UObject* WorldContextObject)
{
	if (!WorldContextObject)
	{
		return nullptr;
	}

	if (const UGameInstance* GameInstance = UGameplayStatics::GetGameInstance(WorldContextObject))
	{
		return GameInstance->GetSubsystem<UDialogueRunnerSubsystem>();
	}

	return nullptr;
}

void UDialogueRunnerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// Create the DialogueRunnerComponent instance
	DialogueRunner = NewObject<UDialogueRunnerComponent>(this, TEXT("GlobalDialogueRunner"));
	
	if (DialogueRunner)
	{
		// Register the component (required for proper initialization)
		DialogueRunner->RegisterComponent();

		// Bind to lifecycle events to track state
		DialogueRunner->OnConversationStarted.AddDynamic(this, &UDialogueRunnerSubsystem::OnConversationStarted);
		DialogueRunner->OnConversationFinished.AddDynamic(this, &UDialogueRunnerSubsystem::OnConversationFinished);

		UE_LOG(LogTemp, Log, TEXT("DialogueRunnerSubsystem: Initialized with global DialogueRunner instance"));
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("DialogueRunnerSubsystem: Failed to create DialogueRunner component"));
	}
}

void UDialogueRunnerSubsystem::Deinitialize()
{
	// Cleanup the DialogueRunner component
	if (DialogueRunner)
	{
		DialogueRunner->OnConversationStarted.RemoveDynamic(this, &UDialogueRunnerSubsystem::OnConversationStarted);
		DialogueRunner->OnConversationFinished.RemoveDynamic(this, &UDialogueRunnerSubsystem::OnConversationFinished);
		
		DialogueRunner->UnregisterComponent();
		DialogueRunner = nullptr;
	}

	Super::Deinitialize();
}

void UDialogueRunnerSubsystem::StartDialogue(UConversationMock* Conversation, FName StartPageId)
{
	if (!DialogueRunner)
	{
		UE_LOG(LogTemp, Warning, TEXT("DialogueRunnerSubsystem: Cannot start dialogue - DialogueRunner is null"));
		return;
	}

	if (!Conversation)
	{
		UE_LOG(LogTemp, Warning, TEXT("DialogueRunnerSubsystem: Cannot start dialogue - Conversation is null"));
		return;
	}

	// Set the conversation on the runner
	DialogueRunner->Conversation = Conversation;

	// Start the conversation
	DialogueRunner->StartConversation(StartPageId);
}

bool UDialogueRunnerSubsystem::IsDialogueActive() const
{
	return bIsDialogueActive;
}

UConversationMock* UDialogueRunnerSubsystem::GetCurrentConversation() const
{
	if (DialogueRunner)
	{
		return DialogueRunner->Conversation;
	}
	return nullptr;
}

void UDialogueRunnerSubsystem::OnConversationStarted()
{
	bIsDialogueActive = true;
	UE_LOG(LogTemp, Log, TEXT("DialogueRunnerSubsystem: Conversation started"));
}

void UDialogueRunnerSubsystem::OnConversationFinished()
{
	bIsDialogueActive = false;
	UE_LOG(LogTemp, Log, TEXT("DialogueRunnerSubsystem: Conversation finished"));
}
