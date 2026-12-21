#pragma once

#include "CoreMinimal.h"
#include "Factories/Factory.h"
#include "CSVImporterFactory.generated.h"

/**
 * Imports simple CSV dialogue files into UConversationMock assets.
 * Expected CSV columns: PageId,Speaker,Text,Tags
 * Tags are semicolon-delimited key=value pairs, e.g.  Position=Top;HAlign=Center
 */
UCLASS()
class NARRATIVEDIALOGUEEDITOR_API UCSVImporterFactory : public UFactory
{
	GENERATED_BODY()

public:
	UCSVImporterFactory();

	virtual bool FactoryCanImport(const FString& Filename) override;
	virtual UObject* FactoryCreateFile(
		UClass*        InClass,
		UObject*       InParent,
		FName          InName,
		EObjectFlags   Flags,
		const FString& Filename,
		const TCHAR*   Parms,
		FFeedbackContext* Warn,
		bool&          bOutCanceled) override;
};