#pragma once
#include "CoreMinimal.h"
#include "Factories/Factory.h"
#include "NarrativeVariableRegistry.h"
#include "NarrativeVariableRegistryFactory.generated.h"

UCLASS()
class UNarrativeVariableRegistryFactory : public UFactory
{
	GENERATED_BODY()
public:
	UNarrativeVariableRegistryFactory()
	{
		bCreateNew = true;
		bEditAfterNew = true;
		SupportedClass = UNarrativeVariableRegistry::StaticClass();
	}

	virtual UObject* FactoryCreateNew(UClass* Class, UObject* InParent,
		FName Name, EObjectFlags Flags, UObject* Context,
		FFeedbackContext* Warn) override
	{
		UNarrativeVariableRegistry* Registry =
			NewObject<UNarrativeVariableRegistry>(InParent, Class, Name, Flags);
		Registry->RegistryName = Name.ToString();
		return Registry;
	}

	virtual FText GetDisplayName() const override
	{
		return FText::FromString(TEXT("Narrative Variable Registry"));
	}

	virtual FString GetDefaultNewAssetName() const override
	{
		return TEXT("NVR_Global");
	}
};
