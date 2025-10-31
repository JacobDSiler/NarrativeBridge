# NarrativeBridge - DialogueRunner Subsystem

## Overview

The `UDialogueRunnerSubsystem` provides a globally accessible, singleton DialogueRunner instance that is automatically initialized when the game starts. This eliminates the need to manually create and manage DialogueRunner components, making it easy to start and control dialogues from anywhere in your game.

## Features

- **Automatic Initialization**: The subsystem automatically creates a DialogueRunner instance when the game starts
- **Global Access**: Access the DialogueRunner from anywhere using a simple static getter
- **Blueprint & C++ Support**: Full support for both Blueprint and C++ workflows
- **Thread-Safe**: Implemented as a UGameInstanceSubsystem for reliable lifetime management
- **Event Tracking**: Built-in tracking of conversation state (started/finished)

## Usage

### C++ Usage

#### Basic Example

```cpp
#include "DialogueRunnerSubsystem.h"

void AMyActor::StartMyDialogue()
{
    // Get the DialogueRunner subsystem
    UDialogueRunnerSubsystem* DialogueSubsystem = UDialogueRunnerSubsystem::Get(this);
    if (!DialogueSubsystem)
    {
        UE_LOG(LogTemp, Error, TEXT("Could not get DialogueRunnerSubsystem"));
        return;
    }

    // Start a dialogue
    DialogueSubsystem->StartDialogue(MyConversationAsset);
}
```

#### Advanced Example with Event Binding

```cpp
void AMyActor::SetupDialogue()
{
    UDialogueRunnerSubsystem* DialogueSubsystem = UDialogueRunnerSubsystem::Get(this);
    if (!DialogueSubsystem)
    {
        return;
    }

    // Get or create the DialogueRunner component to bind to its events
    // Use GetOrCreateDialogueRunner to ensure it exists
    UDialogueRunnerComponent* Runner = DialogueSubsystem->GetOrCreateDialogueRunner(this);
    if (Runner)
    {
        // Bind to dialogue events
        Runner->OnLine.AddDynamic(this, &AMyActor::OnDialogueLine);
        Runner->OnChoices.AddDynamic(this, &AMyActor::OnDialogueChoices);
        Runner->OnConversationStarted.AddDynamic(this, &AMyActor::OnConversationStarted);
        Runner->OnConversationFinished.AddDynamic(this, &AMyActor::OnConversationFinished);
    }

    // Start the dialogue
    DialogueSubsystem->StartDialogue(MyConversationAsset, FName("CustomStartPage"));
}
```

#### Checking Dialogue State

```cpp
void AMyActor::CheckDialogueState()
{
    UDialogueRunnerSubsystem* DialogueSubsystem = UDialogueRunnerSubsystem::Get(this);
    if (!DialogueSubsystem)
    {
        return;
    }

    if (DialogueSubsystem->IsDialogueActive())
    {
        UE_LOG(LogTemp, Log, TEXT("Dialogue is currently running"));
        
        UConversationMock* CurrentConversation = DialogueSubsystem->GetCurrentConversation();
        if (CurrentConversation)
        {
            UE_LOG(LogTemp, Log, TEXT("Current conversation: %s"), *CurrentConversation->GetName());
        }
    }
}
```

### Blueprint Usage

#### Getting the Subsystem

1. Right-click in the Blueprint graph
2. Search for "Get DialogueRunner Subsystem"
3. Connect a WorldContext object (e.g., Self)
4. Use the returned subsystem reference

#### Starting a Dialogue

![Blueprint Example](docs/blueprint_start_dialogue.png)

```
[Self] -> Get DialogueRunner Subsystem -> Start Dialogue
                                          [Conversation Asset]
                                          [Start Page ID (optional)]
```

#### Binding to Events

```
[Self] -> Get DialogueRunner Subsystem -> Get Or Create Dialogue Runner -> [Bind Event to On Line]
                                          [WorldContext: Self]              [Bind Event to On Choices]
                                                                            [Bind Event to On Conversation Started]
                                                                            [Bind Event to On Conversation Finished]
```

Note: Use "Get Or Create Dialogue Runner" instead of "Get Dialogue Runner" when binding events to ensure the component exists.

#### Checking If Dialogue Is Active

```
[Self] -> Get DialogueRunner Subsystem -> Is Dialogue Active -> [Branch]
```

## API Reference

### Static Functions

#### `Get(WorldContextObject)`
Returns the DialogueRunnerSubsystem instance for the current game instance.

**Parameters:**
- `WorldContextObject` (const UObject*): Any object with world context (Actor, Component, etc.)

**Returns:** UDialogueRunnerSubsystem* - The subsystem instance, or nullptr if unavailable

**Blueprint:** Yes (Pure function)

### Instance Functions

#### `GetDialogueRunner()`
Returns the managed DialogueRunnerComponent instance.

**Returns:** UDialogueRunnerComponent* - The DialogueRunner component

**Blueprint:** Yes (Pure function)

#### `StartDialogue(Conversation, StartPageId)`
Starts a dialogue conversation.

**Parameters:**
- `Conversation` (UConversationMock*): The conversation asset to run
- `StartPageId` (FName): Optional starting page ID (uses conversation's default if NAME_None)

**Blueprint:** Yes

#### `IsDialogueActive()`
Checks if a dialogue is currently running.

**Returns:** bool - True if dialogue is active, false otherwise

**Blueprint:** Yes (Pure function)

#### `GetCurrentConversation()`
Gets the current conversation being run.

**Returns:** UConversationMock* - The current conversation, or nullptr if none is active

**Blueprint:** Yes (Pure function)

## Migration Guide

If you have existing code that creates DialogueRunner components manually, here's how to migrate:

### Before (Manual Component Creation)

```cpp
// Old approach - creating component in actor
class AMyActor : public AActor
{
    UPROPERTY(VisibleAnywhere)
    UDialogueRunnerComponent* RunnerComponent;
};

AMyActor::AMyActor()
{
    RunnerComponent = CreateDefaultSubobject<UDialogueRunnerComponent>(TEXT("DialogueRunner"));
}

void AMyActor::BeginPlay()
{
    RunnerComponent->Conversation = MyConversation;
    RunnerComponent->StartConversation(NAME_None);
}
```

### After (Using Subsystem)

```cpp
// New approach - using subsystem
class AMyActor : public AActor
{
    // No component needed!
};

void AMyActor::BeginPlay()
{
    UDialogueRunnerSubsystem* DialogueSubsystem = UDialogueRunnerSubsystem::Get(this);
    if (DialogueSubsystem)
    {
        DialogueSubsystem->StartDialogue(MyConversation);
    }
}
```

## Technical Details

- **Implementation**: UGameInstanceSubsystem
- **Lifetime**: Tied to the game instance (persists across level changes)
- **Thread Safety**: Safe to access from game thread
- **Replication**: Not replicated (handle dialogue replication separately if needed)

## Examples

The `ANBTestBootstrap` actor demonstrates the subsystem usage pattern. You can find it at:
- Header: `Source/NarrativeBridge/Public/NBTestBootStrap.h`
- Implementation: `Source/NarrativeBridge/Private/NBTestBootStrap.cpp`

## Support

For questions or issues, please refer to the NarrativeBridge documentation or create an issue in the repository.
