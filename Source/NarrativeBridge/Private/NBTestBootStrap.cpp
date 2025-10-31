#include "NBTestBootstrap.h"
#include "DialoguePlayerController.h"
#include "DialogueRunnerComponent.h"
#include "DialoguePlayerController.h"
#include "DialogueUIManager.h"
#include "Kismet/GameplayStatics.h"

ANBTestBootstrap::ANBTestBootstrap()
{
	PrimaryActorTick.bCanEverTick = false;

	RunnerComponent = CreateDefaultSubobject<UDialogueRunnerComponent>(TEXT("DialogueRunner"));
}

// This builds a simple test conversation entirely in C++
UConversationMock* ANBTestBootstrap::CreateTestConversation() const
{
	UConversationMock* NewConversation = NewObject<UConversationMock>();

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

	if (!RunnerComponent)
		return;

	// Create our mock conversation
	UConversationMock* TestConversation = CreateTestConversation();
	RunnerComponent->Conversation = TestConversation;

	// Hook Runner events into the player's controller
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (ADialoguePlayerController* MPC = Cast<ADialoguePlayerController>(PC))
		{
			RunnerComponent->OnConversationStarted.AddDynamic(MPC, &ADialoguePlayerController::HandleDialogueStarted);
			RunnerComponent->OnConversationFinished.AddDynamic(MPC, &ADialoguePlayerController::HandleDialogueFinished);
		}
	}

	// Start immediately
	RunnerComponent->StartConversation(NAME_None);
}