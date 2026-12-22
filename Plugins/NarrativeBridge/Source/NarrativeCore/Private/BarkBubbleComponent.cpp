// Copyright Jacob Siler. All rights reserved.

#include "BarkBubbleComponent.h"
#include "Components/WidgetComponent.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Camera/PlayerCameraManager.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "NarrativeBridgeSettings.h"

namespace
{
	/**
	 * Should world-space bark UI use orthographic maths?
	 *
	 * Honours the project's ProjectionMode setting, which defaults to auto-detect.
	 * Kept as a free function so the answer is fetched once per tick rather than
	 * per branch.
	 */
	bool NB_IsOrthographic(const UObject* WorldContext)
	{
		const UNarrativeBridgeSettings* Settings = UNarrativeBridgeSettings::Get();
		if (!Settings)
		{
			return false;
		}
		return Settings->ShouldUse2DProjection(
			WorldContext ? WorldContext->GetWorld() : nullptr);
	}
}

UBarkBubbleComponent::UBarkBubbleComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	bWantsInitializeComponent = true;
}

void UBarkBubbleComponent::BeginPlay()
{
	Super::BeginPlay();

	CreateWidgetComponent();

	// Enable tick when we need camera-facing (world space) or viewport clamping (screen space)
	if ((bUseWorldSpace && bFaceCamera) || (!bUseWorldSpace && bClampToViewport))
	{
		PrimaryComponentTick.SetTickFunctionEnable(true);
	}

	AActor* Owner = GetOwner();
	if (!Owner) return;

	// Bind to bark events
	if (UBarkComponent* Bark = Owner->FindComponentByClass<UBarkComponent>())
	{
		Bark->OnBarkPlayed.AddDynamic(this, &UBarkBubbleComponent::OnBarkPlayed);
	}

	// Bind to dialogue events on this actor's runners
	if (bShowDialogueLines)
	{
		TArray<UDialogueRunnerComponent*> Runners;
		Owner->GetComponents<UDialogueRunnerComponent>(Runners);
		UE_LOG(LogTemp, Log, TEXT("[BarkBubble] %s: bShowDialogueLines=true, found %d DialogueRunner(s) on owner."),
			*Owner->GetName(), Runners.Num());
		for (UDialogueRunnerComponent* Runner : Runners)
		{
			BindToRunner(Runner);
		}
	}
}

void UBarkBubbleComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	AActor* Owner = GetOwner();
	if (Owner)
	{
		if (UBarkComponent* Bark = Owner->FindComponentByClass<UBarkComponent>())
		{
			Bark->OnBarkPlayed.RemoveDynamic(this, &UBarkBubbleComponent::OnBarkPlayed);
		}

		for (const auto& Weak : BoundRunners)
		{
			if (UDialogueRunnerComponent* Runner = Weak.Get())
			{
				Runner->OnLine.RemoveDynamic(this, &UBarkBubbleComponent::OnDialogueLine);
				Runner->OnConversationStarted.RemoveDynamic(this, &UBarkBubbleComponent::OnDialogueStarted);
			}
		}
		BoundRunners.Empty();
	}

	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(HideTimerHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void UBarkBubbleComponent::CreateWidgetComponent()
{
	AActor* Owner = GetOwner();
	if (!Owner) return;

	BubbleWidget = NewObject<UWidgetComponent>(Owner, UWidgetComponent::StaticClass(),
		FName(TEXT("BarkBubbleWidgetComp")));

	if (!BubbleWidget) return;

	// Attach to socket or actor root
	USceneComponent* AttachTarget = Owner->GetRootComponent();
	FName Socket = NAME_None;

	if (!BubbleSocketName.IsNone())
	{
		// Search every scene component, not just skeletal meshes. DoesSocketExist is
		// virtual on USceneComponent, so this picks up Paper2D flipbook and sprite
		// sockets, static mesh sockets, and plain scene-component children -- all
		// without linking Paper2D. Previously a 2D project's socket name was silently
		// ignored and the bubble always sat at actor origin.
		TArray<USceneComponent*> SceneComponents;
		Owner->GetComponents<USceneComponent>(SceneComponents);

		for (USceneComponent* Candidate : SceneComponents)
		{
			if (Candidate && Candidate->DoesSocketExist(BubbleSocketName))
			{
				AttachTarget = Candidate;
				Socket = BubbleSocketName;
				break;
			}
		}

		if (Socket.IsNone())
		{
			UE_LOG(LogTemp, Warning,
				TEXT("[BarkBubble] Socket '%s' not found on any component of %s. "
					 "Attaching to the root instead."),
				*BubbleSocketName.ToString(), *GetNameSafe(Owner));
		}
	}

	BubbleWidget->AttachToComponent(AttachTarget,
		FAttachmentTransformRules::SnapToTargetNotIncludingScale, Socket);
	BubbleWidget->SetRelativeLocation(FVector(0.f, 0.f, HeightOffset));

	// World space = proper 3D depth occlusion; Screen space = always on top
	BubbleWidget->SetWidgetSpace(bUseWorldSpace ? EWidgetSpace::World : EWidgetSpace::Screen);
	BubbleWidget->SetDrawAtDesiredSize(true); // Auto-size to fit content
	BubbleWidget->SetPivot(FVector2D(0.5f, 1.0f));
	BubbleWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BubbleWidget->SetTwoSided(bTwoSided);
	BubbleWidget->RegisterComponent();

	BubbleWidget->SetVisibility(false);
}

void UBarkBubbleComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!BubbleWidget || !BubbleWidget->IsVisible()) return;

	const bool bOrthographic = NB_IsOrthographic(this);

	// ── World-space orientation ──────────────────────────────────────────
	if (bUseWorldSpace)
	{
		APlayerCameraManager* CamMgr = UGameplayStatics::GetPlayerCameraManager(this, 0);
		if (CamMgr)
		{
			if (bOrthographic)
			{
				// Under an orthographic projection every view ray is parallel, so a
				// per-bubble look-at is wrong: bubbles away from screen centre come
				// out yawed and their text renders foreshortened. The correct facing
				// is the negated camera forward, shared by every bubble.
				//
				// This branch also covers the bFaceCamera == false case, which
				// previously left the widget with no orientation at all. A
				// UWidgetComponent quad lies in its local YZ plane, so an unrotated
				// bubble in a standard 2D scene is exactly edge-on -- a zero-width
				// sliver. That made the documented "turn billboarding off for 2D"
				// advice produce an invisible bubble.
				const FVector CamForward = CamMgr->GetCameraRotation().Vector();
				FRotator Facing = (-CamForward).Rotation();
				Facing.Roll = 0.f;
				// Zero the pitch only for a side-on camera, where it keeps the text
				// upright. A top-down orthographic camera -- a common Paper2D layout --
				// looks straight down, so zeroing pitch there would leave the quad
				// edge-on and invisible, which is the very failure being fixed.
				if (FMath::Abs(CamForward.Z) < 0.9f)
				{
					Facing.Pitch = 0.f;
				}
				BubbleWidget->SetWorldRotation(Facing);
			}
			else if (bFaceCamera)
			{
				const FVector CamLocation = CamMgr->GetCameraLocation();
				const FVector BubbleLocation = BubbleWidget->GetComponentLocation();
				const FVector Direction = CamLocation - BubbleLocation;

				if (!Direction.IsNearlyZero())
				{
					FRotator LookAt = Direction.Rotation();
					LookAt.Pitch = 0.f;
					LookAt.Roll = 0.f;
					BubbleWidget->SetWorldRotation(LookAt);
				}
			}
		}
	}

	// ── Screen-space viewport clamping ──────────────────────────────────
	// When in screen-space mode, the widget is projected to 2D automatically
	// by UWidgetComponent. We adjust the 3D offset so the projected position
	// stays within the viewport, preventing bubbles from flying off-screen.
	if (!bUseWorldSpace && bClampToViewport)
	{
		APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
		if (!PC) return;

		int32 ViewX = 0, ViewY = 0;
		PC->GetViewportSize(ViewX, ViewY);
		if (ViewX == 0 || ViewY == 0) return;

		// Project the bubble's world position to screen coordinates
		const FVector WorldPos = BubbleWidget->GetComponentLocation();
		FVector2D ScreenPos;
		if (!PC->ProjectWorldLocationToScreen(WorldPos, ScreenPos, true))
			return;

		// Clamp to viewport with margin
		const float Margin = ViewportEdgeMargin;
		const float MinX = Margin;
		const float MaxX = (float)ViewX - Margin;
		const float MinY = Margin;
		const float MaxY = (float)ViewY - Margin;

		const float ClampedX = FMath::Clamp(ScreenPos.X, MinX, MaxX);
		const float ClampedY = FMath::Clamp(ScreenPos.Y, MinY, MaxY);

		// Hysteresis: only act when the bubble is meaningfully outside the margin.
		//
		// Without this the clamp pushes the bubble in, the next tick finds it inside
		// and resets it to HeightOffset -- which puts it back outside -- and the
		// bubble flickers between the two positions every frame.
		constexpr float ReleaseSlack = 8.f;
		const bool bNeedsClamp =
			ScreenPos.X < MinX || ScreenPos.X > MaxX ||
			ScreenPos.Y < MinY || ScreenPos.Y > MaxY;
		const bool bComfortablyInside =
			ScreenPos.X > MinX + ReleaseSlack && ScreenPos.X < MaxX - ReleaseSlack &&
			ScreenPos.Y > MinY + ReleaseSlack && ScreenPos.Y < MaxY - ReleaseSlack;

		if (bNeedsClamp)
		{
			// Deproject the clamped screen position back into the world.
			FVector ClampedWorldPos, ClampedWorldDir;
			if (PC->DeprojectScreenPositionToWorld(ClampedX, ClampedY,
				ClampedWorldPos, ClampedWorldDir))
			{
				FVector NewWorldPos;

				if (bOrthographic)
				{
					// Orthographic deprojection returns a VARYING origin and a
					// constant direction. The old code discarded the origin and
					// rebuilt the position as CamPos + Dir * Dist, which under ortho
					// collapses every clamped bubble onto a single point on the
					// camera axis -- so instead of sliding to the screen edge, the
					// bubble teleported to the middle of the view.
					//
					// The deprojected origin is already the answer; we only need to
					// keep the bubble's own depth along the view axis.
					const FVector ViewDir = ClampedWorldDir.GetSafeNormal();
					const float DepthAlongView = FVector::DotProduct(WorldPos - ClampedWorldPos, ViewDir);
					NewWorldPos = ClampedWorldPos + ViewDir * DepthAlongView;
				}
				else
				{
					// Perspective: all rays share the camera origin, so the original
					// same-distance-along-the-clamped-ray construction is correct.
					if (APlayerCameraManager* CamMgr = PC->PlayerCameraManager)
					{
						const FVector CamPos = CamMgr->GetCameraLocation();
						const float Dist = FVector::Dist(CamPos, WorldPos);
						NewWorldPos = CamPos + ClampedWorldDir.GetSafeNormal() * Dist;
					}
					else
					{
						return;
					}
				}

				// Set the WORLD position directly.
				//
				// This used to compute a world-space delta from the parent and pass
				// it to SetRelativeLocation, which is only correct when the parent
				// has identity rotation and scale. In 2D that assumption breaks
				// constantly, because the standard way to face a sprite left is a
				// 180-degree yaw or a negative X scale on the actor -- either of
				// which mirrored the offset and threw the bubble to the wrong side
				// of the character.
				BubbleWidget->SetWorldLocation(NewWorldPos);
			}
		}
		else if (bComfortablyInside)
		{
			// Only return to the resting offset once well clear of the boundary.
			const FVector RestingOffset(0.f, 0.f, HeightOffset);
			if (!BubbleWidget->GetRelativeLocation().Equals(RestingOffset, 0.5f))
			{
				BubbleWidget->SetRelativeLocation(RestingOffset);
			}
		}
	}
}

// ── Binding ──────────────────────────────────────────────────────────────────

void UBarkBubbleComponent::BindToRunner(UDialogueRunnerComponent* Runner)
{
	if (!Runner) return;

	// Prevent double-binding
	for (const auto& Weak : BoundRunners)
	{
		if (Weak.Get() == Runner) return;
	}

	Runner->OnLine.AddDynamic(this, &UBarkBubbleComponent::OnDialogueLine);
	Runner->OnConversationStarted.AddDynamic(this, &UBarkBubbleComponent::OnDialogueStarted);
	BoundRunners.Add(Runner);

	UE_LOG(LogTemp, Log, TEXT("[BarkBubble] Bound to runner %s on %s"),
		*Runner->GetName(), *GetNameSafe(Runner->GetOwner()));
}

void UBarkBubbleComponent::OnDialogueStarted(UDialogueRunnerComponent* Runner)
{
	// Re-bind in case we missed this runner at BeginPlay
	BindToRunner(Runner);
}

// ── Event Handlers ───────────────────────────────────────────────────────────

void UBarkBubbleComponent::OnBarkPlayed(const FNB_BarkPlayedInfo& Info)
{
	// Bubble stays for whichever is longer: the audio or DisplayDuration,
	// then lingers for an additional DisplayDuration after that.
	const float AudioLen = Info.AudioDuration;
	const float Duration = FMath::Max(AudioLen, DisplayDuration) + DisplayDuration;
	ShowBubbleInternal(Info.Text, Duration);
}

void UBarkBubbleComponent::OnDialogueLine(const FNB_DialogueLine& Line)
{
	UE_LOG(LogTemp, Log, TEXT("[BarkBubble] OnDialogueLine fired — Speaker: '%s', Text: '%s', bShowDialogueLines: %s"),
		*Line.Speaker.ToString(), *Line.Text.ToString().Left(50),
		bShowDialogueLines ? TEXT("true") : TEXT("false"));

	if (!bShowDialogueLines) return;

	// If SpeakerName is set, only show lines from that speaker.
	// If SpeakerName is empty/None, show all NPC lines (skip "Player" lines).
	if (!SpeakerName.IsNone())
	{
		if (Line.Speaker != SpeakerName)
		{
			UE_LOG(LogTemp, Log, TEXT("[BarkBubble] Skipped — speaker '%s' != filter '%s'"),
				*Line.Speaker.ToString(), *SpeakerName.ToString());
			return;
		}
	}
	else
	{
		static const FName PlayerSpeaker("Player");
		if (Line.Speaker == PlayerSpeaker) return;
	}

	const float BaseDuration = (DialogueLineDuration > 0.f) ? DialogueLineDuration : DisplayDuration;
	const float AudioLen = Line.Sound ? Line.Sound->GetDuration() : 0.f;
	const float Duration = FMath::Max(AudioLen, BaseDuration) + BaseDuration;
	ShowBubbleInternal(Line.Text, Duration);
}

// ── Display ──────────────────────────────────────────────────────────────────

void UBarkBubbleComponent::ShowBubble(const FText& Text, float Duration)
{
	ShowBubbleInternal(Text, Duration > 0.f ? Duration : DisplayDuration);
}

void UBarkBubbleComponent::ShowBubbleInternal(const FText& Text, float Duration)
{
	if (!BubbleWidget || !GetOwner()) return;

	TSharedRef<SWidget> BubbleContent =
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox"))
		.BorderBackgroundColor(FSlateColor(BackgroundColor))
		.Padding(FMargin(12.f, 8.f))
		[
			SNew(SBox)
			.MaxDesiredWidth(BubbleWidth)
			[
				SNew(STextBlock)
				.Text(Text)
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", FontSize))
				.ColorAndOpacity(FSlateColor(TextColor))
				.AutoWrapText(true)
				.Justification(ETextJustify::Center)
			]
		];

	BubbleWidget->SetSlateWidget(BubbleContent);
	BubbleWidget->SetVisibility(true);

	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(HideTimerHandle);
		GetWorld()->GetTimerManager().SetTimer(HideTimerHandle,
			this, &UBarkBubbleComponent::HideBubble, Duration, false);
	}
}

void UBarkBubbleComponent::HideBubble()
{
	if (BubbleWidget)
	{
		BubbleWidget->SetVisibility(false);
	}
}
