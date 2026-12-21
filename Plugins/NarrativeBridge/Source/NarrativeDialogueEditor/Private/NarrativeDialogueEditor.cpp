// Copyright Jacob Siler. All rights reserved.

// Core engine and module infrastructure
#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"
#include "Modules/ModuleInterface.h"

// UObject / reflection
#include "UObject/Class.h"
#include "UObject/WeakObjectPtr.h"

// Plugin settings (credential migration on startup)
#include "NarrativeBridgeSettings.h"

// Editor customization
#include "PropertyEditorModule.h"
#include "IDetailCustomization.h"
#include "DetailLayoutBuilder.h"
#include "DetailCategoryBuilder.h"
#include "DetailWidgetRow.h"

// Slate UI
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Layout/SBox.h"
#include "Styling/SlateStyle.h"
#include "Styling/SlateStyleRegistry.h"
#include "Interfaces/IPluginManager.h"

// Editor utilities
#include "Editor.h"
#include "Engine/World.h"
#include "ToolMenus.h"
#include "Misc/Paths.h"

// Custom factory / asset types
#include "DesktopPlatformModule.h"
#include "IDesktopPlatform.h"
#include "DialogueRunnerComponent.h"
#include "YarnImporterFactory.h"
#include "AssetToolsModule.h"
#include "CSVImporterFactory.h"
#include "InkImporterFactory.h"
#include "JSONImporterFactory.h"
#include "Factories/Factory.h"
#include "ConversationAssetTypeActions.h"
#include "NarrativeVariableRegistryAssetActions.h"
#include "NarrativeGameContextAssetActions.h"
#include "NarrativeGameContextFactory.h"
#include "BarkSetAssetActions.h"
#include "QuestAssetActions.h"
#include "NarrativeDirector.h"
#include "NarrativeTTSSettings.h"
#include "ISettingsModule.h"
#include "NarrativeBridgeAssetCategory.h"
#include "ConversationGraphNodeFactory.h"
#include "EdGraphUtilities.h"


class IDetailCustomization;
class IDetailCategoryBuilder;
class UConversationAsset;

// ============================================================================
//  Detail Customization for UConversationAsset – adds the Preview button
// ============================================================================
class FConversationAssetDetails : public IDetailCustomization
{
public:
	static TSharedRef<IDetailCustomization> MakeInstance()
	{
		return MakeShareable(new FConversationAssetDetails);
	}

	virtual void CustomizeDetails(IDetailLayoutBuilder& DetailBuilder) override
	{
		IDetailCategoryBuilder& Category =
			DetailBuilder.EditCategory("Dialogue", FText::FromString("Dialogue"), ECategoryPriority::Important);

		TArray<TWeakObjectPtr<UObject>> SelectedObjects = DetailBuilder.GetSelectedObjects();

		Category.AddCustomRow(FText::FromString("Preview Conversation"))
		.WholeRowContent()
		[
			SNew(SBox)
			.Padding(4.f)
			[
				SNew(SButton)
				.ToolTipText(FText::FromString("Preview the selected conversation in the editor (runs in editor world)."))
				.OnClicked_Lambda([SelectedObjects]()
				{
					for (TWeakObjectPtr<UObject> Weak : SelectedObjects)
					{
						if (!Weak.IsValid())
							continue;

						UObject* Obj = Weak.Get();
						if (Obj)
						{
							if (UFunction* Func = Obj->FindFunction(TEXT("PreviewConversation")))
							{
								Obj->ProcessEvent(Func, nullptr);
							}
							else
							{
								UE_LOG(LogTemp, Warning,
									TEXT("Object %s has no PreviewConversation function."), *Obj->GetName());
							}
						}
					}
					return FReply::Handled();
				})
				[
					SNew(STextBlock)
					.Text(FText::FromString("Preview Conversation"))
					.Justification(ETextJustify::Center)
				]
			]
		];
	}
};

// ============================================================================
//  Module that registers the above customization and the menu entry
// ============================================================================
class FNarrativeDialogueEditorModule : public IModuleInterface
{
private:
    TSharedPtr<FSlateStyleSet> StyleSet;
    TSharedPtr<FNarrativeDirector> NarrativeDirector;
    
public:
	
	
virtual void StartupModule() override
	{
		// 0. One-time credential migration.
		// Earlier versions stored API keys as `config` on a config=Game class, which put
		// them in Config/DefaultGame.ini -- committed to source control and cooked into
		// packaged builds. Move any such keys into per-user editor settings and wipe the
		// originals before anything else runs.
		UNarrativeBridgeUserSettings::MigrateLegacyKeys();

		// 1. Create the Style Set
		StyleSet = MakeShareable(new FSlateStyleSet("NarrativeBridgeStyle"));

		// 2. Point to the icon directory in the project's Content folder
		FString IconPath = FPaths::ProjectContentDir() / TEXT("NarrativeBridge/Dialogue/Icons");
		
		StyleSet->SetContentRoot(IconPath);
		StyleSet->SetCoreContentRoot(IconPath);

		// 3. Define the Icon Size
		const FVector2D Icon16x16(16.0f, 16.0f);
		const FVector2D Icon64x64(64.0f, 64.0f);

		// 4. Register icon brushes for all NarrativeBridge asset types
		// Conversation asset
		StyleSet->Set("ClassIcon.ConversationAsset",     new FSlateImageBrush(StyleSet->RootToContentDir("conversation_icon.png"), Icon16x16));
		StyleSet->Set("ClassThumbnail.ConversationAsset", new FSlateImageBrush(StyleSet->RootToContentDir("conversation_icon.png"), Icon64x64));

		// Bark set asset
		StyleSet->Set("ClassIcon.BarkSet",     new FSlateImageBrush(StyleSet->RootToContentDir("bark_icon.png"), Icon16x16));
		StyleSet->Set("ClassThumbnail.BarkSet", new FSlateImageBrush(StyleSet->RootToContentDir("bark_icon.png"), Icon64x64));

		// Game context asset
		StyleSet->Set("ClassIcon.NarrativeGameContext",     new FSlateImageBrush(StyleSet->RootToContentDir("context_icon.png"), Icon16x16));
		StyleSet->Set("ClassThumbnail.NarrativeGameContext", new FSlateImageBrush(StyleSet->RootToContentDir("context_icon.png"), Icon64x64));

		// Quest asset
		StyleSet->Set("ClassIcon.QuestAsset",     new FSlateImageBrush(StyleSet->RootToContentDir("quest_icon.png"), Icon16x16));
		StyleSet->Set("ClassThumbnail.QuestAsset", new FSlateImageBrush(StyleSet->RootToContentDir("quest_icon.png"), Icon64x64));

		// Narrative Variable Registry asset
		StyleSet->Set("ClassIcon.NarrativeVariableRegistry",     new FSlateImageBrush(StyleSet->RootToContentDir("nvr_icon.png"), Icon16x16));
		StyleSet->Set("ClassThumbnail.NarrativeVariableRegistry", new FSlateImageBrush(StyleSet->RootToContentDir("nvr_icon.png"), Icon64x64));

		// 5. Register with Slate
		FSlateStyleRegistry::RegisterSlateStyle(*StyleSet);

		// Register all import factories
		RegisterImporterFactories();

		// Register custom details layout
		if (FModuleManager::Get().IsModuleLoaded("PropertyEditor"))
		{
			RegisterCustomizations();
		}
		else
		{
			FModuleManager::Get().OnModulesChanged().AddRaw(this, &FNarrativeDialogueEditorModule::OnModulesChanged);
		}

		// Ensure the Yarn factory class is known
		UYarnImporterFactory::StaticClass();
		UNarrativeGameContextFactory::StaticClass();

		// Extend the main File menu
		FToolMenuOwnerScoped OwnerScoped(this);
		if (UToolMenus* TM = UToolMenus::Get())
		{
			UToolMenu* FileMenu = TM->ExtendMenu("LevelEditor.MainMenu.File");
			FToolMenuSection& Section = FileMenu->AddSection("Narrative", FText::FromString("Narrative Bridge"));

			Section.AddMenuEntry(
				"ImportYarn",
				FText::FromString("Import Yarn File"),
				FText::FromString("Import a Yarn or Yarn JSON conversation"),
				FSlateIcon(),
				FUIAction(FExecuteAction::CreateLambda([]()
				{
					IDesktopPlatform* Platform = FDesktopPlatformModule::Get();
					if (!Platform) return;

					TArray<FString> SelectedFiles;
					bool bPicked = Platform->OpenFileDialog(
						nullptr,
						TEXT("Import Yarn"),
						FPaths::ProjectDir(),
						TEXT(""),
						TEXT("Yarn Files (*.yarn;*.json)|*.yarn;*.json"),
						EFileDialogFlags::None,
						SelectedFiles);

					if (bPicked && SelectedFiles.Num() > 0)
					{
						const FString& Path = SelectedFiles[0];
						UE_LOG(LogTemp, Log, TEXT("Importing Yarn file: %s"), *Path);

						bool bCancelled = false;
						UYarnImporterFactory* Factory = NewObject<UYarnImporterFactory>();

						UObject* NewObj = Factory->FactoryCreateFile(
							UConversationAsset::StaticClass(),
							GetTransientPackage(),
							FName(*FPaths::GetBaseFilename(Path)),
							RF_Public | RF_Standalone,
							Path,
							TEXT(""),
							GWarn,
							bCancelled);

						if (NewObj)
						{
							UE_LOG(LogTemp, Log, TEXT("Imported conversation asset %s from %s"),
								*NewObj->GetName(), *Path);
						}
					}
				}))
			);
		}

		NodeFactory = MakeShared<FConversationGraphNodeFactory>();
		FEdGraphUtilities::RegisterVisualNodeFactory(NodeFactory);


		if (FModuleManager::Get().IsModuleLoaded("AssetTools"))
		{
			RegisterAssetActions();
		}

		// Start the Narrative Director — project advisor with toast notifications
		NarrativeDirector = MakeShared<FNarrativeDirector>();
		NarrativeDirector->Start();

		// Register TTS settings in Project Settings
		if (ISettingsModule* SettingsModule =
			FModuleManager::GetModulePtr<ISettingsModule>("Settings"))
		{
			SettingsModule->RegisterSettings(
				"Project", "Plugins", "NarrativeBridgeTTS",
				FText::FromString("Narrative Bridge TTS"),
				FText::FromString(
					"API keys for TTS voice generation. "
					"Keys are stored locally and never packaged with the game."),
				UNarrativeTTSSettings::Get());
		}
	}

        virtual void ShutdownModule() override
        {
                if (ISettingsModule* SettingsModule =
                        FModuleManager::GetModulePtr<ISettingsModule>("Settings"))
                {
                        SettingsModule->UnregisterSettings(
                                "Project", "Plugins", "NarrativeBridgeTTS");
                }

                if (NarrativeDirector.IsValid())
                {
                        NarrativeDirector->Stop();
                        NarrativeDirector.Reset();
                }

                // Unregister to prevent crash on shutdown
                if (StyleSet.IsValid())
                {
                    FSlateStyleRegistry::UnRegisterSlateStyle(*StyleSet);
                    StyleSet.Reset();
                }
        
                if (NodeFactory.IsValid())
                {
                        FEdGraphUtilities::UnregisterVisualNodeFactory(NodeFactory);
                        NodeFactory.Reset();
                }

                if (FModuleManager::Get().IsModuleLoaded("AssetTools"))
                {
                        UnregisterAssetActions();
                }
                UnregisterCustomizations();
        }

        void RegisterImporterFactories()
        {
                // Local static keeps it alive but scoped here
                static const TArray<UClass*> NarrativeFactories = {
			UYarnImporterFactory::StaticClass(),
			UInkImporterFactory::StaticClass(),
			// UTwineImporterFactory::StaticClass(),
			// UArticyImporterFactory::StaticClass(),
			UCSVImporterFactory::StaticClass(),
			UJSONImporterFactory::StaticClass()
		};

		int32 PriorityBias  = 0;
		const int32 Step    = 5;

		for (UClass* FactoryClass : NarrativeFactories)
		{
			if (!FactoryClass) continue;
			UFactory* FactoryCDO = CastChecked<UFactory>(FactoryClass->GetDefaultObject());
			FactoryCDO->ImportPriority += PriorityBias;
			PriorityBias += Step;
			UE_LOG(LogTemp, Log, TEXT("Registered %s @ %d"),
				   *FactoryClass->GetName(), FactoryCDO->ImportPriority);
                }
        }

        void RegisterAssetActions()
        {
                IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();

                // Register the "Narrative Bridge" category so all our assets group together
                NarrativeBridgeAssetCategory::CategoryBit =
                        AssetTools.RegisterAdvancedAssetCategory(
                                FName(TEXT("NarrativeBridge")),
                                FText::FromString(TEXT("Narrative Bridge")));

                TSharedRef<IAssetTypeActions> ConvAction = MakeShared<FConversationAssetTypeActions>();
                AssetTools.RegisterAssetTypeActions(ConvAction);
                RegisteredAssetActions.Add(ConvAction);

                TSharedRef<IAssetTypeActions> RegAction = MakeShared<FNarrativeVariableRegistryAssetActions>();
                AssetTools.RegisterAssetTypeActions(RegAction);
                RegisteredAssetActions.Add(RegAction);

                TSharedRef<IAssetTypeActions> CtxAction = MakeShared<FNarrativeGameContextAssetActions>();
                AssetTools.RegisterAssetTypeActions(CtxAction);
                RegisteredAssetActions.Add(CtxAction);

                TSharedRef<IAssetTypeActions> BarkAction = MakeShared<FBarkSetAssetActions>();
                AssetTools.RegisterAssetTypeActions(BarkAction);
                RegisteredAssetActions.Add(BarkAction);

                TSharedRef<IAssetTypeActions> QuestAction = MakeShared<FQuestAssetActions>();
                AssetTools.RegisterAssetTypeActions(QuestAction);
                RegisteredAssetActions.Add(QuestAction);
        }

        void UnregisterAssetActions()
        {
                if (FAssetToolsModule* AssetToolsModule = FModuleManager::GetModulePtr<FAssetToolsModule>("AssetTools"))
                {
                        IAssetTools& AssetTools = AssetToolsModule->Get();
                        for (const TSharedRef<IAssetTypeActions>& Action : RegisteredAssetActions)
                        {
                                AssetTools.UnregisterAssetTypeActions(Action);
                        }
                }
                RegisteredAssetActions.Empty();
        }

private:
        // ---------------------------------------------------------------------

	void OnModulesChanged(FName ModuleName, EModuleChangeReason Reason)
	{
		if (ModuleName == "PropertyEditor" && Reason == EModuleChangeReason::ModuleLoaded)
		{
			RegisterCustomizations();
			FModuleManager::Get().OnModulesChanged().RemoveAll(this);
		}
	}

	void RegisterCustomizations()
	{
		const FName ClassName = TEXT("ConversationAsset");

		FPropertyEditorModule& PropModule =
			FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
		PropModule.RegisterCustomClassLayout(
			ClassName,
			FOnGetDetailCustomizationInstance::CreateStatic(&FConversationAssetDetails::MakeInstance));

		PropModule.NotifyCustomizationModuleChanged();
		UE_LOG(LogTemp, Log, TEXT("NarrativeBridgeEditor: Registered details for %s"), *ClassName.ToString());
		bRegistered = true;
	}

	void UnregisterCustomizations()
	{
		if (!bRegistered) return;

		if (FModuleManager::Get().IsModuleLoaded("PropertyEditor"))
		{
			FPropertyEditorModule& PropModule =
				FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");

			const FName ClassName = TEXT("ConversationAsset");
			PropModule.UnregisterCustomClassLayout(ClassName);
			PropModule.NotifyCustomizationModuleChanged();

			UE_LOG(LogTemp, Log, TEXT("NarrativeBridgeEditor: Unregistered details for %s"),
				*ClassName.ToString());
		}

                bRegistered = false;
        }

private:
        bool bRegistered = false;
        TSharedPtr<FConversationGraphNodeFactory> NodeFactory;
        TArray<TSharedRef<IAssetTypeActions>> RegisteredAssetActions;
};

IMPLEMENT_MODULE(FNarrativeDialogueEditorModule, NarrativeDialogueEditor)