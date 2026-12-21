#pragma once

#include "CoreMinimal.h"
#include "Factories/Factory.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonReader.h"
#include "Dom/JsonObject.h"
#include "JSONImporterFactory.generated.h"

/**
 * Imports JSON dialogue files into UConversationMock.
 * Expected JSON format:
 * {
 *   "pages": [
 *     {
 *        "PageId": "Start",
 *        "Lines": [ { "Speaker":"Name", "Text":"...", "Tags": { "Key":"Val" } }, ... ],
 *        "Choices": [ { "Text":"Option", "Tags":{...} }, ... ],
 *        "Tags": { ... }
 *     },
 *     ...
 *   ]
 * }
 */
UCLASS()
class NARRATIVEDIALOGUEEDITOR_API UJSONImporterFactory : public UFactory
{
	GENERATED_BODY()

public:
	UJSONImporterFactory();

	virtual bool FactoryCanImport(const FString& Filename) override;
	virtual UObject* FactoryCreateFile(
		UClass* InClass,
		UObject* InParent,
		FName InName,
		EObjectFlags Flags,
		const FString& Filename,
		const TCHAR* Parms,
		FFeedbackContext* Warn,
		bool& bOutCanceled) override;
};