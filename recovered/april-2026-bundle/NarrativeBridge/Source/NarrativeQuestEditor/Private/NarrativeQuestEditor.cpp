#include "NarrativeQuestEditor.h"
#include "Modules/ModuleManager.h"

class FNarrativeQuestEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		// This is where we will register the Quest Editor later
	}
	virtual void ShutdownModule() override
	{
	}
};

IMPLEMENT_MODULE(FNarrativeQuestEditorModule, NarrativeQuestEditor)