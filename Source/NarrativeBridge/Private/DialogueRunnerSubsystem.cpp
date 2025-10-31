// Copyright Epic Games, Inc. All Rights Reserved.

#include "DialogueRunnerSubsystem.h"
#include "DialogueRunnerComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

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

	UE_LOG(LogTemp, Log, TEXT("DialogueRunnerSubsystem: Initialized"));
}

void UDialogueRunnerSubsystem::Deinitialize()
{
	// Cleanup the DialogueRunner component reference
	if (DialogueRunner)
	{
		DialogueRunner->OnConversationStarted.RemoveDynamic(this, &UDialogueRunnerSubsystem::OnConversationStarted);
		DialogueRunner->OnConversationFinished.RemoveDynamic(this, &UDialogueRunnerSubsystem::OnConversationFinished);
		
		// Only unregister if still registered
		if (DialogueRunner->IsRegistered())
		{
			DialogueRunner->UnregisterComponent();
		}
		DialogueRunner = nullptr;
	}

	// Cleanup the actor that owns the component
	if (RunnerActor && IsValid(RunnerActor))
	{
		RunnerActor->Destroy();
		RunnerActor = nullptr;
	}

	Super::Deinitialize();
}

UDialogueRunnerComponent* UDialogueRunnerSubsystem::GetOrCreateDialogueRunner(const UObject* WorldContextObject)
{
	// Thread safety: This should only be called from the game thread
	check(IsInGameThread());
	
	if (DialogueRunner && DialogueRunner->IsValidLowLevel())
	{
		return DialogueRunner;
	}

	// Get world from context object
	UWorld* World = nullptr;
	if (WorldContextObject)
	{
		World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull);
	}
	
	// Fallback to game instance world
	if (!World)
	{
		UGameInstance* GameInstance = GetGameInstance();
		if (GameInstance)
		{
			World = GameInstance->GetWorld();
		}
	}

	if (!World)
	{
		UE_LOG(LogTemp, Error, TEXT("DialogueRunnerSubsystem: Cannot create DialogueRunner - World is null"));
		return nullptr;
	}

	// Create a persistent actor to hold the DialogueRunnerComponent
	FActorSpawnParameters SpawnParams;
	SpawnParams.Name = FName(TEXT("GlobalDialogueRunnerActor"));
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	RunnerActor = World->SpawnActor<AActor>(AActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	
	if (RunnerActor)
	{
		RunnerActor->SetActorLabel(TEXT("GlobalDialogueRunner"));
		
		// Create and attach the DialogueRunnerComponent
		DialogueRunner = NewObject<UDialogueRunnerComponent>(RunnerActor, UDialogueRunnerComponent::StaticClass(), TEXT("DialogueRunnerComponent"));
		
		if (DialogueRunner)
		{
			// Register the component - this should succeed as the component has a valid owner
			DialogueRunner->RegisterComponent();
			
			// Verify the component was registered successfully
			if (DialogueRunner->IsRegistered())
			{
				// Bind to lifecycle events to track state
				DialogueRunner->OnConversationStarted.AddDynamic(this, &UDialogueRunnerSubsystem::OnConversationStarted);
				DialogueRunner->OnConversationFinished.AddDynamic(this, &UDialogueRunnerSubsystem::OnConversationFinished);

				UE_LOG(LogTemp, Log, TEXT("DialogueRunnerSubsystem: Created global DialogueRunner instance"));
			}
			else
			{
				UE_LOG(LogTemp, Error, TEXT("DialogueRunnerSubsystem: Failed to register DialogueRunner component"));
				DialogueRunner = nullptr;
			}
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("DialogueRunnerSubsystem: Failed to create DialogueRunner component"));
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("DialogueRunnerSubsystem: Failed to spawn actor for DialogueRunner"));
	}

	return DialogueRunner;
}

void UDialogueRunnerSubsystem::StartDialogue(UConversationMock* Conversation, FName StartPageId)
{
	// Get world from game instance for proper context
	UGameInstance* GameInstance = GetGameInstance();
	UDialogueRunnerComponent* Runner = GetOrCreateDialogueRunner(GameInstance);
	
	if (!Runner)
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
	Runner->Conversation = Conversation;

	// Start the conversation
	Runner->StartConversation(StartPageId);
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
