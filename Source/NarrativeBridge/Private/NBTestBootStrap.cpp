#include "NBTestBootstrap.h"
#include "DialoguePlayerController.h"
#include "DialogueRunnerComponent.h"
#include "DialogueRunnerSubsystem.h"
#include "DialogueUIManager.h"
#include "Kismet/GameplayStatics.h"

ANBTestBootstrap::ANBTestBootstrap()
{
	PrimaryActorTick.bCanEverTick = false;
}

// This builds a simple test conversation entirely in C++
UConversationMock* ANBTestBootstrap::CreateTestConversation() const
{
	// Create conversation with this actor as outer (will be cleaned up when actor is destroyed)
	UConversationMock* NewConversation = NewObject<UConversationMock>(const_cast<ANBTestBootstrap*>(this));

	// Page
	FNB_DialoguePage Page;
	Page.PageId = FName("Start");

	// Single line of text
	FNB_DialogueLine Line;
	Line.Speaker = FName("Guide");
	Line.Text = FText::FromString(TEXT("Welcome to NarrativeBridge — if you can read this, your dialogue system works!"));
	Page.Lines.Add(Line);

	// You could add a second line/choice if desired:
	FNB_DialogueLine Line2;
	Line2.Speaker = FName("Guide");
	Line2.Text = FText::FromString(TEXT("This conversation will now end."));
	Page.Lines.Add(Line2);

	// Tag to tell runner to stop
	Page.Tags.Add("end", "true");

	NewConversation->StartPageId = FName("Start");
	NewConversation->Pages.Add(Page);
	return NewConversation;
}

void ANBTestBootstrap::BeginPlay()
{
	Super::BeginPlay();

	// Get the global DialogueRunner from the subsystem
	UDialogueRunnerSubsystem* DialogueSubsystem = UDialogueRunnerSubsystem::Get(this);
	if (!DialogueSubsystem)
	{
		UE_LOG(LogTemp, Error, TEXT("NBTestBootstrap: Could not get DialogueRunnerSubsystem"));
		return;
	}

	// Get or create the DialogueRunner component
	UDialogueRunnerComponent* RunnerComponent = DialogueSubsystem->GetOrCreateDialogueRunner(this);
	if (!RunnerComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("NBTestBootstrap: DialogueRunner component is null"));
		return;
	}

	// Create our mock conversation for testing
	UConversationMock* TestConversation = CreateTestConversation();

	// Hook Runner events into the player's controller
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (ADialoguePlayerController* MPC = Cast<ADialoguePlayerController>(PC))
		{
			RunnerComponent->OnConversationStarted.AddDynamic(MPC, &ADialoguePlayerController::HandleDialogueStarted);
			RunnerComponent->OnConversationFinished.AddDynamic(MPC, &ADialoguePlayerController::HandleDialogueFinished);
		}
	}

	// Start the conversation via the subsystem (which will set the conversation internally)
	DialogueSubsystem->StartDialogue(TestConversation, NAME_None);
}