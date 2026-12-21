"""
nb_open_game_context.py -- create (or reuse) a Game Context asset and open its
editor, so a desktop screenshot can verify the Overview tab.

The Overview tab is the fix for the audit's biggest customer-visible defect:
GameTitle / Genre / Setting / WorldTone / KeyLore / bIsGlobal previously had no
editing surface anywhere, because the only widget covering them was never
instantiated.

Populates the fields with recognisable values so a screenshot proves not just
that the tab exists, but that it reads and writes the asset.
"""
import unreal

ASSET_PATH = "/Game/NarrativeBridgeTests"
ASSET_NAME = "NGC_OrchestratorProbe"
FULL_PATH = "{}/{}".format(ASSET_PATH, ASSET_NAME)

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()

if unreal.EditorAssetLibrary.does_asset_exist(FULL_PATH):
    context = unreal.EditorAssetLibrary.load_asset(FULL_PATH)
    unreal.log("[NB-TEST] reusing existing {}".format(FULL_PATH))
else:
    factory = unreal.NarrativeGameContextFactory()
    context = asset_tools.create_asset(
        ASSET_NAME, ASSET_PATH, unreal.NarrativeGameContext, factory
    )
    unreal.log("[NB-TEST] created {}".format(FULL_PATH))

if context is None:
    raise RuntimeError(
        "Could not create or load {} -- is UNarrativeGameContextFactory "
        "registered?".format(FULL_PATH)
    )

# Distinctive values so the screenshot proves the tab is bound to the asset
# rather than just rendering empty boxes.
context.set_editor_property("game_title", "The Sky Bridge")
context.set_editor_property("genre", "Steampunk spy thriller")
context.set_editor_property(
    "setting",
    "Brass gantries strung between airship towers, forever slick with condenser "
    "rain. Below the cloud deck nobody asks where you came from."
)
context.set_editor_property(
    "key_lore",
    "The Accord ended the sky war twelve years ago. Everyone remembers where "
    "they were when the Anchor fell. Nobody says the word 'Cartographer' aloud."
)
context.set_editor_property("world_tone", unreal.NBWorldTone.MYSTERY)
context.set_editor_property("b_is_global", True)

unreal.EditorAssetLibrary.save_asset(FULL_PATH)

# Verify the writes landed before opening the editor, so a failure here is
# attributed to the data layer rather than to the UI.
if context.get_editor_property("game_title") != "The Sky Bridge":
    raise AssertionError("game_title did not persist")
if not context.get_editor_property("b_is_global"):
    raise AssertionError(
        "b_is_global did not persist -- this is the flag the AI widgets use to "
        "auto-select a context"
    )

unreal.AssetToolsHelpers.get_asset_tools().open_editor_for_assets([context])
unreal.log("[NB-TEST] opened Game Context editor for {}".format(FULL_PATH))
