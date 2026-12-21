#include "NBTestBootstrap.h"
#include "DialogueRunnerComponent.h"
#include "DialoguePlayerController.h"
#include "DialogueUIManager.h"
#include "Kismet/GameplayStatics.h"

ANBTestBootstrap::ANBTestBootstrap()
{
	PrimaryActorTick.bCanEverTick = false;
	RunnerComponent = CreateDefaultSubobject<UDialogueRunnerComponent>(TEXT("DialogueRunner"));
}

// Builds a simple in‑memory conversation
UConversationMock* ANBTestBootstrap::CreateTestConversation() const
{
	UConversationMock* NewConversation = NewObject<UConversationMock>();

	FNB_DialoguePage Page;
	Page.PageId = FName("Start");

	FNB_DialogueLine Line1;
	Line1.Speaker = FName("Guide");
	Line1.Text = FText::FromString(TEXT("Welcome to NarrativeBridge — if you can read this, your dialogue system works!"));
	Page.Lines.Add(Line1);

	FNB_DialogueLine Line2;
	Line2.Speaker = FName("Guide");
	Line2.Text = FText::FromString(TEXT("This conversation will now end."));
	Page.Lines.Add(Line2);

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

	// ▶️ Automatically use the test only if no asset is assigned
	if (RunnerComponent->Conversation == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("NBTestBootstrap: No Conversation assigned, creating default in‑memory test conversation."));
		RunnerComponent->Conversation = CreateTestConversation();
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("NBTestBootstrap: Using assigned conversation asset %s"),
			   *GetNameSafe(RunnerComponent->Conversation));
	}

	// Hook runner events to the player's controller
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