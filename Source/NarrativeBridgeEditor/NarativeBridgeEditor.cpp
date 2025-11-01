#include "Modules/ModuleManager.h"

class FNarrativeBridgeEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override {}
	virtual void ShutdownModule() override {}
};

IMPLEMENT_MODULE(FNarrativeBridgeEditorModule, NarrativeBridgeEditor)

/**********************************************************************************************
GOAL
-----
Implement a fully working, minimal Editor‑module architecture for my Unreal Engine 5 plugin
"**NarrativeBridge**".  The runtime code and dialogue system work.  I now need the companion
**NarrativeBridgeEditor** module so that custom UConversationMock assets can be created,
previewed, and later extended into a full conversation editor.

IMPORTANT CONTEXT
-----------------
Project layout:

  Source/
    NarrativeBridge/          <-- Runtime module (already working)
    NarrativeBridgeEditor/    <-- Editor module (the one to finish)

Existing runtime types that the editor must reference and compile against:
  • UConversationMock  (DataAsset)
  • UDialogueRunnerComponent
  • ADialoguePlayerController
  • UDialogueUIManager
  • SDialogueMenu

These all compile in the "NarrativeBridge" module, which must be listed as a dependency in the
editor module build.cs.

REQUIREMENTS FOR COPILOT
-------------------------
1. Create or complete the following files in the NarrativeBridgeEditor module.

   (a) NarrativeBridgeEditor.Build.cs
       • Type = ModuleType.Editor
       • Add dependencies: Core, CoreUObject, Engine, Slate, SlateCore,
         UnrealEd, PropertyEditor, AssetTools, EditorSubsystem, NarrativeBridge

   (b) NarrativeBridgeEditor.cpp / .h
       • Implement a bare IModuleInterface subclass called FNarrativeBridgeEditorModule
         with StartupModule() and ShutdownModule() definitions.
       • IMPLEMENT_MODULE(FNarrativeBridgeEditorModule, NarrativeBridgeEditor)

   (c) UConversationMock_AssetTypeActions.h / .cpp
       • Derive from FAssetTypeActions_Base.
       • Category: a custom asset category "Narrative Bridge".
       • Asset type name: "Conversation".
       • Asset class: UConversationMock.
       • In GetSupportedClass() return UConversationMock::StaticClass().
       • In OpenAssetEditor()  (for now) log that the asset was opened instead of
         creating a custom editor.

   (d) NarrativeBridgeEditorModule::StartupModule()
       • Register the Narrative Bridge asset category using IAssetTools.
       • Register the FAssetTypeActions_ConversationMock instance.
       • Optionally register a simple style set with an icon.

       NarrativeBridgeEditorModule::ShutdownModule()
       • Unregister the AssetTypeActions and clean up the style set.

   (e) Extend UConversationMock with a WITH_EDITOR only “Preview Conversation”
       button callable from the asset’s Details panel:

          UFUNCTION(CallInEditor, Category="Dialogue")
          void PreviewConversation();

       The function body should:
         #if WITH_EDITOR
            - Log the preview start.
            - Get the current EditorWorldContext world.
            - Spawn a transient UDialogueRunnerComponent or use GEditor->GetPIEWorldContext().
            - Assign this asset to Runner->Conversation.
            - Call Runner->StartConversation(NAME_None).
         #endif

   (f) Adjust .uproject or .uplugin descriptor so the module list contains:
          { "Name": "NarrativeBridge", "Type": "Runtime" },
          { "Name": "NarrativeBridgeEditor", "Type": "Editor" }

2. Make sure all headers include minimal includes and proper forward declarations,
   but the code must compile without unresolved identifiers or missing definitions.

3. The final generated code must compile in UE5 with the standard Tools >
   Refresh Visual Studio Project Files step and build successfully
   in the “Editor” target.

4. Do NOT add replication, networking, or singleton global managers.
   Keep it strictly Editor‑only functionality.

5. Verify that after building, I can:
     • Right‑click → Create → Narrative Bridge → Conversation asset.
     • See icon labelled “Conversation”.
     • In the asset’s Details panel, click “Preview Conversation” to run
       the runtime dialogue UI using the existing system.

**********************************************************************************************/