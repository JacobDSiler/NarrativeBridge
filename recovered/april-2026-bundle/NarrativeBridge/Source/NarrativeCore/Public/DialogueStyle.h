// DialogueStyle.h  (Runtime → NarrativeCore module)
#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DialogueStyle.generated.h"

UENUM(BlueprintType)
enum class EDialogueBoxPosition : uint8
{
	Top,
	Middle,
	Bottom
};

UENUM(BlueprintType)
enum class EDialogueBoxHorizontal : uint8
{
	Fill,
	Left,
	Center,
	Right
};


/**
 * Dialogue UI style defaults.
 */
UCLASS(BlueprintType)
class NARRATIVECORE_API UDialogueStyle : public UDataAsset
{
	GENERATED_BODY()

public:
	// Default alignment on screen
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout")
	EDialogueBoxPosition DefaultScreenPosition = EDialogueBoxPosition::Bottom;

	// new
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Layout")
	EDialogueBoxHorizontal DefaultHorizontal = EDialogueBoxHorizontal::Fill;

	// Example future fields
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Appearance")
	FLinearColor DefaultTextColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Appearance")
	FSlateFontInfo DefaultFont = FCoreStyle::GetDefaultFontStyle("Regular", 14);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Appearance")
	FLinearColor DefaultBackgroundColor = FLinearColor(0,0,0,1.0f);
	
};