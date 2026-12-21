// Copyright Jacob Siler. All rights reserved.
//
// Rewritten in December 2026 from the recovered public API and its comments.
// The original source for this file was lost; not yet compiled or play-tested.

#include "NarrativeDebugHUDComponent.h"
#include "NarrativeStateSubsystem.h"
#include "NarrativeQuestSubsystem.h"
#include "NarrativeEventSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameplayTagContainer.h"
#include "Styling/CoreStyle.h"
#include "TimerManager.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	const FLinearColor NB_DebugHeaderColor(1.f, 0.82f, 0.35f);
	const FLinearColor NB_DebugDimColor(0.65f, 0.65f, 0.65f);

	TSharedRef<SWidget> NB_DebugHeader(const FString& Text)
	{
		return SNew(STextBlock)
			.Text(FText::FromString(Text))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
			.ColorAndOpacity(FSlateColor(NB_DebugHeaderColor));
	}

	TSharedRef<SWidget> NB_DebugRow(const FString& Text, const FLinearColor& Color = FLinearColor::White)
	{
		return SNew(STextBlock)
			.Text(FText::FromString(Text))
			.Font(FCoreStyle::GetDefaultFontStyle("Mono", 9))
			.ColorAndOpacity(FSlateColor(Color));
	}

	FLinearColor NB_QuestColor(EQuestStageState State)
	{
		switch (State)
		{
		case EQuestStageState::Started:   return FLinearColor(0.45f, 0.8f, 1.f);
		case EQuestStageState::Completed: return FLinearColor(0.45f, 0.9f, 0.45f);
		case EQuestStageState::Failed:    return FLinearColor(1.f, 0.4f, 0.4f);
		case EQuestStageState::Abandoned: return FLinearColor(0.7f, 0.6f, 0.4f);
		default:                          return NB_DebugDimColor;
		}
	}

	FString NB_QuestStateText(EQuestStageState State)
	{
		switch (State)
		{
		case EQuestStageState::Started:   return TEXT("Started");
		case EQuestStageState::Completed: return TEXT("Completed");
		case EQuestStageState::Failed:    return TEXT("Failed");
		case EQuestStageState::Abandoned: return TEXT("Abandoned");
		default:                          return TEXT("None");
		}
	}
}

UNarrativeDebugHUDComponent::UNarrativeDebugHUDComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UNarrativeDebugHUDComponent::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	if (UGameInstance* GI = World->GetGameInstance())
	{
		if (UNarrativeStateSubsystem* State = GI->GetSubsystem<UNarrativeStateSubsystem>())
		{
			State->OnChanged.AddDynamic(this, &UNarrativeDebugHUDComponent::HandleStateChanged);
		}
		if (UNarrativeEventSubsystem* Events = GI->GetSubsystem<UNarrativeEventSubsystem>())
		{
			Events->OnEvent.AddDynamic(this, &UNarrativeDebugHUDComponent::HandleNarrativeEvent);
		}
	}

	BuildOverlay();
	RefreshHUD();

	World->GetTimerManager().SetTimer(PollTimer, this, &UNarrativeDebugHUDComponent::RefreshHUD, 1.0f, true);
}

void UNarrativeDebugHUDComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PollTimer);
		if (UGameInstance* GI = World->GetGameInstance())
		{
			if (UNarrativeStateSubsystem* State = GI->GetSubsystem<UNarrativeStateSubsystem>())
			{
				State->OnChanged.RemoveDynamic(this, &UNarrativeDebugHUDComponent::HandleStateChanged);
			}
			if (UNarrativeEventSubsystem* Events = GI->GetSubsystem<UNarrativeEventSubsystem>())
			{
				Events->OnEvent.RemoveDynamic(this, &UNarrativeDebugHUDComponent::HandleNarrativeEvent);
			}
		}
	}
	RemoveOverlay();
	Super::EndPlay(EndPlayReason);
}

void UNarrativeDebugHUDComponent::BuildOverlay()
{
	if (RootWidget.IsValid() || !GEngine || !GEngine->GameViewport)
	{
		return;
	}

	RootWidget =
		SNew(SOverlay)
		.Visibility(EVisibility::HitTestInvisible)
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Top)
		.Padding(FMargin(16.f, 48.f, 0.f, 0.f))
		[
			SAssignNew(PanelBorder, SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox"))
			.BorderBackgroundColor(FSlateColor(FLinearColor(0.f, 0.f, 0.f, BackgroundOpacity)))
			.Padding(FMargin(10.f, 8.f))
			[
				SNew(SBox)
				.MinDesiredWidth(280.f)
				.MaxDesiredWidth(420.f)
				.MaxDesiredHeight(640.f)
				[
					SNew(SScrollBox)
					+ SScrollBox::Slot()
					[
						SAssignNew(ContentBox, SVerticalBox)
					]
				]
			]
		];

	GEngine->GameViewport->AddViewportWidgetContent(RootWidget.ToSharedRef(), 50);
}

void UNarrativeDebugHUDComponent::RemoveOverlay()
{
	if (RootWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(RootWidget.ToSharedRef());
	}
	ContentBox.Reset();
	PanelBorder.Reset();
	RootWidget.Reset();
}

void UNarrativeDebugHUDComponent::HandleStateChanged(FName /*KeyOrTag*/)
{
	RefreshHUD();
}

void UNarrativeDebugHUDComponent::HandleNarrativeEvent(FName Name, const FNB_EventPayload& Payload)
{
	FString Line = FString::Printf(TEXT("%7.2f  %s"),
		GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f, *Name.ToString());
	for (const TPair<FName, FString>& Pair : Payload.Data)
	{
		Line += FString::Printf(TEXT("  %s=%s"), *Pair.Key.ToString(), *Pair.Value);
	}
	EventLog.Add(Line);

	const int32 Max = FMath::Max(1, MaxEventLogEntries);
	if (EventLog.Num() > Max)
	{
		EventLog.RemoveAt(0, EventLog.Num() - Max);
	}
	RefreshHUD();
}

void UNarrativeDebugHUDComponent::RefreshHUD()
{
	if (!RootWidget.IsValid() || !ContentBox.IsValid())
	{
		return;
	}

	const bool bAnyPanel = bShowQuests || bShowVariables || bShowEvents;
	RootWidget->SetVisibility(bHUDVisible && bAnyPanel ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
	if (PanelBorder.IsValid())
	{
		PanelBorder->SetBorderBackgroundColor(FSlateColor(FLinearColor(0.f, 0.f, 0.f, BackgroundOpacity)));
	}
	if (!bHUDVisible || !bAnyPanel)
	{
		return;
	}

	ContentBox->ClearChildren();
	const TSharedRef<SVerticalBox> Box = ContentBox.ToSharedRef();

	if (bShowQuests)
	{
		Box->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 2.f)[ NB_DebugHeader(TEXT("QUESTS")) ];
		RebuildQuestPanel(Box);
	}
	if (bShowVariables)
	{
		Box->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 2.f)[ NB_DebugHeader(TEXT("VARIABLES")) ];
		RebuildVariablePanel(Box);
	}
	if (bShowEvents)
	{
		Box->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 2.f)[ NB_DebugHeader(TEXT("EVENTS")) ];
		RebuildEventPanel(Box);
	}

	OnPanelRebuilt.Broadcast();
}

void UNarrativeDebugHUDComponent::RebuildQuestPanel(TSharedRef<SVerticalBox> Box)
{
	const UWorld* World = GetWorld();
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	const UNarrativeQuestSubsystem* Quests = GI ? GI->GetSubsystem<UNarrativeQuestSubsystem>() : nullptr;

	if (!Quests || Quests->GetQuestStates().Num() == 0)
	{
		Box->AddSlot().AutoHeight()[ NB_DebugRow(TEXT("(no quests tracked)"), NB_DebugDimColor) ];
		return;
	}

	TArray<FName> Ids;
	Quests->GetQuestStates().GetKeys(Ids);
	Ids.Sort(FNameLexicalLess());
	for (const FName& Id : Ids)
	{
		const EQuestStageState State = Quests->GetQuestState(Id);
		Box->AddSlot().AutoHeight()
		[
			NB_DebugRow(FString::Printf(TEXT("%-24s %s"), *Id.ToString(), *NB_QuestStateText(State)),
				NB_QuestColor(State))
		];
	}
}

void UNarrativeDebugHUDComponent::RebuildVariablePanel(TSharedRef<SVerticalBox> Box)
{
	const UWorld* World = GetWorld();
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	const UNarrativeStateSubsystem* State = GI ? GI->GetSubsystem<UNarrativeStateSubsystem>() : nullptr;
	if (!State)
	{
		Box->AddSlot().AutoHeight()[ NB_DebugRow(TEXT("(state subsystem not found)"), NB_DebugDimColor) ];
		return;
	}

	TArray<FString> Rows;
	for (const TPair<FName, bool>& P : State->Facts.Bools)
	{
		Rows.Add(FString::Printf(TEXT("bool   %-22s %s"), *P.Key.ToString(), P.Value ? TEXT("true") : TEXT("false")));
	}
	for (const TPair<FName, int32>& P : State->Facts.Ints)
	{
		Rows.Add(FString::Printf(TEXT("int    %-22s %d"), *P.Key.ToString(), P.Value));
	}
	for (const TPair<FName, float>& P : State->Facts.Floats)
	{
		Rows.Add(FString::Printf(TEXT("float  %-22s %.3f"), *P.Key.ToString(), P.Value));
	}
	for (const TPair<FName, FString>& P : State->Facts.Strings)
	{
		Rows.Add(FString::Printf(TEXT("string %-22s %s"), *P.Key.ToString(), *P.Value));
	}
	Rows.Sort();

	TArray<FGameplayTag> TagArray;
	State->Tags.GetGameplayTagArray(TagArray);
	for (const FGameplayTag& Tag : TagArray)
	{
		Rows.Add(FString::Printf(TEXT("tag    %s"), *Tag.ToString()));
	}

	if (Rows.Num() == 0)
	{
		Box->AddSlot().AutoHeight()[ NB_DebugRow(TEXT("(nothing set)"), NB_DebugDimColor) ];
		return;
	}
	for (const FString& Row : Rows)
	{
		Box->AddSlot().AutoHeight()[ NB_DebugRow(Row) ];
	}
}

void UNarrativeDebugHUDComponent::RebuildEventPanel(TSharedRef<SVerticalBox> Box)
{
	if (EventLog.Num() == 0)
	{
		Box->AddSlot().AutoHeight()[ NB_DebugRow(TEXT("(no events yet)"), NB_DebugDimColor) ];
		return;
	}
	// Newest first, so the latest event is always on screen.
	for (int32 i = EventLog.Num() - 1; i >= 0; --i)
	{
		Box->AddSlot().AutoHeight()[ NB_DebugRow(EventLog[i]) ];
	}
}
