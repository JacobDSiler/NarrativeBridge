// Copyright Jacob Siler. All rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "BarkComponent.h"
#include "DialogueRunnerComponent.h"
#include "BarkBubbleComponent.generated.h"

class UWidgetComponent;

/**
 * Displays a speech bubble above an NPC when a bark fires or dialogue lines play.
 *
 * Add this as a sibling to a UBarkComponent on any actor. It automatically
 * binds to OnBarkPlayed and (optionally) to DialogueRunnerComponent::OnLine
 * to show NPC dialogue lines as overhead speech bubbles.
 */
UCLASS(ClassGroup=(Narrative), meta=(BlueprintSpawnableComponent), DisplayName="Bark Bubble")
class NARRATIVECORE_API UBarkBubbleComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UBarkBubbleComponent();

	/** How long the speech bubble stays visible (seconds). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark Bubble", meta=(ClampMin="0.1"))
	float DisplayDuration = 3.f;

	/** Vertical offset from the attach point. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark Bubble")
	float HeightOffset = 120.f;

	/** Socket or bone name to attach the bubble to (e.g. "head"). Leave empty for actor origin + HeightOffset. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark Bubble")
	FName BubbleSocketName;

	/** Font size for the bark text. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark Bubble|Style", meta=(ClampMin="6"))
	int32 FontSize = 14;

	/** Text color. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark Bubble|Style")
	FLinearColor TextColor = FLinearColor::White;

	/** Background color (with alpha for transparency). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark Bubble|Style")
	FLinearColor BackgroundColor = FLinearColor(0.f, 0.f, 0.f, 0.7f);

	/** Max width of the bubble before text wraps. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark Bubble|Style", meta=(ClampMin="50.0"))
	float BubbleWidth = 300.f;

	/**
	 * If true (default), the bubble is clamped to stay within the camera viewport
	 * so it never flies off-screen. Applies in screen-space mode.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark Bubble|Placement")
	bool bClampToViewport = true;

	/** Margin in pixels from the screen edge when clamping. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark Bubble|Placement", meta=(EditCondition="bClampToViewport", ClampMin="0.0"))
	float ViewportEdgeMargin = 24.f;

	/**
	 * If true, the bubble renders in world space with proper depth occlusion.
	 * Characters and objects in front will obscure the bubble.
	 * If false (default), the bubble always renders on top in screen space.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark Bubble|Placement")
	bool bUseWorldSpace = false;

	/**
	 * If true, the bubble rotates to always face the active camera (billboard).
	 * Ideal for 3D games. Disable for 2D games or fixed-camera setups where
	 * the bubble should stay at a fixed orientation.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark Bubble|Placement", meta=(EditCondition="bUseWorldSpace"))
	bool bFaceCamera = true;

	/**
	 * If true, the bubble renders double-sided so it is visible from behind.
	 * Useful for 2D games or fixed-camera setups where bFaceCamera is off.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark Bubble|Placement", meta=(EditCondition="bUseWorldSpace"))
	bool bTwoSided = false;

	/**
	 * If true, NPC dialogue lines from a sibling DialogueRunnerComponent are
	 * also displayed in this speech bubble (filtered by speaker name).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark Bubble|Dialogue")
	bool bShowDialogueLines = false;

	/**
	 * The speaker name that this bubble represents. Only dialogue lines matching
	 * this speaker are shown. Leave empty to auto-detect from the actor's name.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark Bubble|Dialogue", meta=(EditCondition="bShowDialogueLines"))
	FName SpeakerName;

	/**
	 * Duration for dialogue lines (may differ from bark duration).
	 * Set to 0 to use the same DisplayDuration as barks.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark Bubble|Dialogue", meta=(EditCondition="bShowDialogueLines", ClampMin="0.0"))
	float DialogueLineDuration = 0.f;

	/** Show arbitrary text in the bubble. Duration of 0 uses DisplayDuration. */
	void ShowBubble(const FText& Text, float Duration = 0.f);

	/** Manually hide the bubble. */
	UFUNCTION(BlueprintCallable, Category="Bark Bubble")
	void HideBubble();

	/** Also show lines from this runner (for runners that live on the player, not on this actor). */
	void BindToRunner(UDialogueRunnerComponent* Runner);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void CreateWidgetComponent();
	void ShowBubbleInternal(const FText& Text, float Duration);

	UFUNCTION()
	void OnBarkPlayed(const FNB_BarkPlayedInfo& Info);

	UFUNCTION()
	void OnDialogueLine(const FNB_DialogueLine& Line);

	UFUNCTION()
	void OnDialogueStarted(UDialogueRunnerComponent* Runner);

	UPROPERTY(Transient)
	TObjectPtr<UWidgetComponent> BubbleWidget = nullptr;

	TArray<TWeakObjectPtr<UDialogueRunnerComponent>> BoundRunners;

	FTimerHandle HideTimerHandle;
};
