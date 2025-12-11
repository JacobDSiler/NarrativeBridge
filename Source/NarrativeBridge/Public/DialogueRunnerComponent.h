#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
//#include "SDialogueMenu.h"
#include "DialogueRunnerComponent.generated.h"

class SDialogueMenu;

// -----------------------------------------------------------------------------
// Dialogue data structures
// -----------------------------------------------------------------------------
USTRUCT(BlueprintType)
struct NARRATIVEBRIDGE_API FNB_DialogueLine
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName Speaker;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Text;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TMap<FName, FString> Tags;
};

USTRUCT(BlueprintType)
struct NARRATIVEBRIDGE_API FNB_DialogueChoice
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Text;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TMap<FName, FString> Tags;
};

USTRUCT(BlueprintType)
struct NARRATIVEBRIDGE_API FNB_DialoguePage
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName PageId;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<FNB_DialogueLine> Lines;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<FNB_DialogueChoice> Choices;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TMap<FName, FString> Tags;
	// Stores the X/Y position of the node in the graph editor
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FVector2D GraphPosition = FVector2D(0.f, 0.f); 
};


// Pure‑Slate widget instance shared across all runners
static TSharedPtr<SDialogueMenu> SharedDialogueMenu;

UCLASS(BlueprintType)
class NARRATIVEBRIDGE_API UConversationMock : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName StartPageId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<FNB_DialoguePage> Pages;

	const FNB_DialoguePage* FindPage(FName Id) const
	{
		for (const auto& P : Pages)
			if (P.PageId == Id)
				return &P;
		return nullptr;
	}

	void PreviewConversation();
};

// -----------------------------------------------------------------------------
// Delegates
// -----------------------------------------------------------------------------
// keep these Blueprint‑safe
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNB_OnConversationStarted, UDialogueRunnerComponent*, Runner);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNB_OnConversationFinished, UDialogueRunnerComponent*, Runner);

// Blueprint‑dynamic delegates (for BP scripts)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNB_OnLine, const FNB_DialogueLine&, Line);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNB_OnChoices, const TArray<FNB_DialogueChoice>&, Choices);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNB_OnTag, FName, Key, const FString&, Value);

// Native delegates (for C++ / Slate use)
DECLARE_MULTICAST_DELEGATE_OneParam(FNB_OnLineNative, const FNB_DialogueLine&);
DECLARE_MULTICAST_DELEGATE_OneParam(FNB_OnChoicesNative, const TArray<FNB_DialogueChoice>&);
DECLARE_MULTICAST_DELEGATE_TwoParams(FNB_OnTagNative, FName, const FString&);

// -----------------------------------------------------------------------------
// Dialogue runner
// -----------------------------------------------------------------------------
UCLASS(ClassGroup=(Narrative), meta=(BlueprintSpawnableComponent))
class NARRATIVEBRIDGE_API UDialogueRunnerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UConversationMock* Conversation = nullptr;

	virtual void OnRegister() override;
	UFUNCTION(BlueprintCallable) void StartConversation(FName PageId = NAME_None);
	UFUNCTION()
	void HandleConversationStarted(UDialogueRunnerComponent* Runner);

	UFUNCTION()
	void HandleConversationFinished(UDialogueRunnerComponent* Runner);
	UFUNCTION(BlueprintCallable) void Advance();
	UFUNCTION(BlueprintCallable) void Choose(int32 Index);

	// --- Blueprint-facing dynamic versions ---
	UPROPERTY(BlueprintAssignable) FNB_OnLine OnLine;
	UPROPERTY(BlueprintAssignable) FNB_OnChoices OnChoices;
	UPROPERTY(BlueprintAssignable) FNB_OnTag OnTag;

	// --- Native versions for C++ / Slate ---
	FNB_OnLineNative OnLineNative;
	FNB_OnChoicesNative OnChoicesNative;
	FNB_OnTagNative OnTagNative;

	// new native versions for C++ / Slate
	DECLARE_MULTICAST_DELEGATE_OneParam(FOnConversationStartedNative, UDialogueRunnerComponent*);
	DECLARE_MULTICAST_DELEGATE_OneParam(FOnConversationFinishedNative,  UDialogueRunnerComponent*);

	FOnConversationStartedNative  OnConversationStartedNative;
	FOnConversationFinishedNative OnConversationFinishedNative;
	
	UPROPERTY(BlueprintAssignable) FNB_OnConversationStarted OnConversationStarted;
	UPROPERTY(BlueprintAssignable) FNB_OnConversationFinished OnConversationFinished;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Narrative|Runner")
	bool bAutoStartOnBeginPlay = false;

private:
	const FNB_DialoguePage* Current = nullptr;
	int32 LineCursor = 0;

	void ApplyTags(const TMap<FName,FString>& Tags);
	virtual void BeginDestroy() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;
	bool PassesRequire(const TMap<FName,FString>& Tags) const;
	void ApplySetOrEvent(const TMap<FName,FString>& Tags) const;

	// Pure‑Slate widget instance shared across all runners
	static TSharedPtr<SDialogueMenu> SharedDialogueMenu;

	TSharedPtr<SDialogueMenu> ActiveDialogueMenu;
	
	UPROPERTY(Transient)
	bool bConversationActive = false;

};