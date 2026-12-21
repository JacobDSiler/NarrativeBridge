// Copyright Jacob Siler. All rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NarrativeEventSubsystem.h"
#include "NarrativeDebugHUDComponent.generated.h"

class SVerticalBox;
class SWidget;
class SBorder;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnNarrativeDebugPanelRebuilt);

/**
 * NarrativeDebugHUDComponent
 *
 * Drop-in ActorComponent that overlays a tabbed debug panel showing:
 *   - Quest states   (active / completed / failed / abandoned)
 *   - Variable store  (bools, ints, floats, strings, gameplay tags)
 *   - Event log       (scrolling real-time feed of narrative events)
 *
 * Each panel can be toggled independently via Blueprint-exposed booleans.
 * Attach to your PlayerController, HUD, or any actor — the widget is added
 * to the first local player's viewport overlay.
 *
 * Designed as a base class: override the virtual Rebuild* helpers in C++,
 * or subclass in Blueprint and bind to OnPanelRebuilt for custom styling.
 */
UCLASS(Blueprintable, ClassGroup=(Narrative), meta=(BlueprintSpawnableComponent), DisplayName="Narrative Debug HUD")
class NARRATIVECORE_API UNarrativeDebugHUDComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNarrativeDebugHUDComponent();

	/** Enable the Quest States tab. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Narrative Debug")
	bool bShowQuests = true;

	/** Enable the Variables tab (bools, ints, floats, strings, tags). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Narrative Debug")
	bool bShowVariables = true;

	/** Enable the Event Log tab. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Narrative Debug")
	bool bShowEvents = true;

	/** Max number of events in the rolling log. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Narrative Debug", meta=(ClampMin="1", ClampMax="500"))
	int32 MaxEventLogEntries = 30;

	/** Master visibility toggle. Turn off to hide the entire overlay. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Narrative Debug")
	bool bHUDVisible = true;

	/** Background opacity for the debug panel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Narrative Debug", meta=(ClampMin="0.0", ClampMax="1.0"))
	float BackgroundOpacity = 0.6f;

	/** Fires after the panels have been rebuilt, for Blueprint subclasses that restyle or mirror the data. */
	UPROPERTY(BlueprintAssignable, Category="Narrative Debug")
	FOnNarrativeDebugPanelRebuilt OnPanelRebuilt;

	/** Force a rebuild of all visible panels. Called automatically on data changes. */
	UFUNCTION(BlueprintCallable, Category="Narrative Debug")
	void RefreshHUD();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Fill the given box with one row per tracked quest. Override to change the layout. */
	virtual void RebuildQuestPanel(TSharedRef<SVerticalBox> Box);

	/** Fill the given box with every fact and tag in the narrative state store. */
	virtual void RebuildVariablePanel(TSharedRef<SVerticalBox> Box);

	/** Fill the given box with the rolling event log, newest first. */
	virtual void RebuildEventPanel(TSharedRef<SVerticalBox> Box);

private:
	UFUNCTION()
	void HandleStateChanged(FName KeyOrTag);

	UFUNCTION()
	void HandleNarrativeEvent(FName Name, const FNB_EventPayload& Payload);

	void BuildOverlay();
	void RemoveOverlay();

	TSharedPtr<SWidget> RootWidget;
	TSharedPtr<SBorder> PanelBorder;
	TSharedPtr<SVerticalBox> ContentBox;

	/** Newest entry last. */
	TArray<FString> EventLog;

	/** Quest states are not broadcast, so they are polled on a slow timer. */
	FTimerHandle PollTimer;
};
