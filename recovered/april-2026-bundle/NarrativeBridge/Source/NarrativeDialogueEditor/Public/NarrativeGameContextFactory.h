#pragma once
#include "CoreMinimal.h"
#include "Factories/Factory.h"
#include "NarrativeGameContext.h"
#include "NarrativeGameContextFactory.generated.h"

UCLASS()
class UNarrativeGameContextFactory : public UFactory
{
	GENERATED_BODY()
public:
	UNarrativeGameContextFactory()
	{
		bCreateNew = true;
		bEditAfterNew = true;
		SupportedClass = UNarrativeGameContext::StaticClass();
	}

	virtual UObject* FactoryCreateNew(UClass* Class, UObject* InParent,
		FName Name, EObjectFlags Flags, UObject* Context, FFeedbackContext* Warn) override
	{
		UNarrativeGameContext* Asset =
			NewObject<UNarrativeGameContext>(InParent, Class, Name, Flags);
		Asset->GameTitle = Name.ToString();
		return Asset;
	}

	virtual FText GetDisplayName() const override
	{ return FText::FromString("Narrative Game Context"); }

	virtual FString GetDefaultNewAssetName() const override
	{ return TEXT("NGC_Global"); }
};
