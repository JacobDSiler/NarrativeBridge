// Copyright Jacob Siler. All rights reserved.

#include "NBTestBootStrap.h"
#include "DialogueRunnerComponent.h"
#include "Kismet/GameplayStatics.h"

ANarrativeBridgeQuickStart::ANarrativeBridgeQuickStart()
{
	PrimaryActorTick.bCanEverTick = false;

	DialogueRunner = CreateDefaultSubobject<UDialogueRunnerComponent>(
		TEXT("DialogueRunner"));
}

void ANarrativeBridgeQuickStart::BeginPlay()
{
	Super::BeginPlay();

	if (bAutoStart)
		StartConversation();
}

void ANarrativeBridgeQuickStart::StartConversation()
{
	if (!DialogueRunner)
		return;

	if (Conversation)
	{
		DialogueRunner->Conversation = Conversation;
		UE_LOG(LogTemp, Log,
			TEXT("[NarrativeBridge] Quick Start: playing '%s'"),
			*GetNameSafe(Conversation));
	}
	else
	{
		DialogueRunner->Conversation = CreateDemoConversation();
		UE_LOG(LogTemp, Log,
			TEXT("[NarrativeBridge] Quick Start: no asset assigned — "
				 "playing built-in demo. Assign a Conversation Asset in "
				 "the Details panel to use your own."));
	}

	DialogueRunner->StartConversation(NAME_None);
}

UConversationAsset* ANarrativeBridgeQuickStart::CreateDemoConversation() const
{
	UConversationAsset* Demo = NewObject<UConversationAsset>();

	// ── Page 1: Greeting with a choice ────────────────────────────────────
	{
		FNB_DialoguePage Page;
		Page.PageId = FName("Welcome");

		FNB_DialogueLine L1;
		L1.Speaker = FName("Guide");
		L1.Text = FText::FromString(
			TEXT("Welcome to NarrativeBridge! If you can read this, "
				 "your dialogue system is working."));
		Page.Lines.Add(L1);

		FNB_DialogueLine L2;
		L2.Speaker = FName("Guide");
		L2.Text = FText::FromString(
			TEXT("This is a built-in demo conversation. You can assign "
				 "your own Conversation Asset in the Details panel."));
		Page.Lines.Add(L2);

		FNB_DialogueChoice C1;
		C1.Text = FText::FromString(TEXT("Tell me more about NarrativeBridge."));
		C1.Tags.Add(FName("goto"), TEXT("LearnMore"));
		Page.Choices.Add(C1);

		FNB_DialogueChoice C2;
		C2.Text = FText::FromString(TEXT("Great, I'm ready to build my own!"));
		C2.Tags.Add(FName("goto"), TEXT("GoodLuck"));
		Page.Choices.Add(C2);

		Demo->Pages.Add(Page);
	}

	// ── Page 2: Learn More ────────────────────────────────────────────────
	{
		FNB_DialoguePage Page;
		Page.PageId = FName("LearnMore");

		FNB_DialogueLine L1;
		L1.Speaker = FName("Guide");
		L1.Text = FText::FromString(
			TEXT("NarrativeBridge gives you a visual conversation editor, "
				 "AI-powered dialogue generation, variable registries, "
				 "and quest tracking — all in one plugin."));
		Page.Lines.Add(L1);

		FNB_DialogueLine L2;
		L2.Speaker = FName("Guide");
		L2.Text = FText::FromString(
			TEXT("Create a Conversation Asset in the Content Browser, "
				 "double-click it, and start building your story."));
		Page.Lines.Add(L2);

		FNB_DialogueChoice C1;
		C1.Text = FText::FromString(TEXT("Thanks!"));
		C1.Tags.Add(FName("goto"), TEXT("GoodLuck"));
		Page.Choices.Add(C1);

		Demo->Pages.Add(Page);
	}

	// ── Page 3: Farewell (terminal) ───────────────────────────────────────
	{
		FNB_DialoguePage Page;
		Page.PageId = FName("GoodLuck");

		FNB_DialogueLine L1;
		L1.Speaker = FName("Guide");
		L1.Text = FText::FromString(
			TEXT("Good luck with your project! Drop a Conversation Asset "
				 "onto this actor's Details panel to replace this demo."));
		Page.Lines.Add(L1);

		// Empty choices = terminal page
		Demo->Pages.Add(Page);
	}

	Demo->StartPageId = FName("Welcome");
	return Demo;
}
