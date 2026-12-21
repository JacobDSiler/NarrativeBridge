"""
nb_open_conversation.py -- build a small multi-page conversation and open its
editor, so a desktop screenshot can show the graph and Craft tab.

The conversation is deliberately shaped to exercise the paths the audit found
broken:

  * Start          -- two choices, both with `goto` tags, so the graph has
                      something to draw wires between (wires are a known open
                      defect; this scenario is how we will confirm the fix).
  * Accept/Decline -- targets of those gotos.
  * HubNoLines     -- a choice-only page with ZERO lines. Opening and saving
                      used to write the literal string "(Empty page)" into it
                      as real dialogue. If that string shows up in the editor
                      or in the sidecar, the regression is back.
  * MultiLine      -- three lines, so a rename can be verified not to drop
                      Lines[1..N].
"""
import unreal

ASSET_PATH = "/Game/NarrativeBridgeTests"
ASSET_NAME = "Conv_OrchestratorProbe"
FULL_PATH = "{}/{}".format(ASSET_PATH, ASSET_NAME)

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()

if unreal.EditorAssetLibrary.does_asset_exist(FULL_PATH):
    unreal.EditorAssetLibrary.delete_asset(FULL_PATH)

factory = unreal.ConversationAssetFactory()
conversation = asset_tools.create_asset(
    ASSET_NAME, ASSET_PATH, unreal.ConversationAsset, factory
)
if conversation is None:
    raise RuntimeError("Could not create {}".format(FULL_PATH))


def line(speaker, text):
    entry = unreal.NBDialogueLine()
    entry.set_editor_property("speaker", speaker)
    entry.set_editor_property("text", unreal.Text(text))
    return entry


def choice(text, goto):
    entry = unreal.NBDialogueChoice()
    entry.set_editor_property("text", unreal.Text(text))
    entry.set_editor_property("tags", {"goto": goto})
    return entry


def page(page_id, lines=None, choices=None, tags=None):
    entry = unreal.NBDialoguePage()
    entry.set_editor_property("page_id", page_id)
    entry.set_editor_property("lines", lines or [])
    entry.set_editor_property("choices", choices or [])
    entry.set_editor_property("tags", tags or {})
    return entry


pages = [
    page(
        "Start",
        lines=[line("Maren", "You're the one asking after the Anchor.")],
        choices=[
            choice("I am. Can you help?", "Accept"),
            choice("You have me confused with someone.", "Decline"),
        ],
    ),
    page(
        "Accept",
        lines=[line("Maren", "Then keep your voice down and follow me.")],
        choices=[choice("Continue", "Hub")],
    ),
    page(
        "Decline",
        lines=[line("Maren", "Suit yourself. The rain doesn't care either.")],
    ),
    # Choice-only hub: zero lines, on purpose. This is the "(Empty page)"
    # regression canary.
    page(
        "Hub",
        choices=[
            choice("Ask about the Accord", "MultiLine"),
            choice("Leave", "Decline"),
        ],
    ),
    # Three lines: a rename must preserve lines 2 and 3.
    page(
        "MultiLine",
        lines=[
            line("Maren", "The Accord bought us twelve quiet years."),
            line("Maren", "It cost us the towers, and everyone in them."),
            line("Dex", "She doesn't like telling that part."),
        ],
    ),
]

conversation.set_editor_property("pages", pages)
conversation.set_editor_property("start_page_id", "Start")
unreal.EditorAssetLibrary.save_asset(FULL_PATH)

# Data-level guard before the UI even opens: the hub page must still have zero
# lines after a save round-trip.
saved = unreal.EditorAssetLibrary.load_asset(FULL_PATH)
for saved_page in saved.get_editor_property("pages"):
    if saved_page.get_editor_property("page_id") == "Hub":
        hub_lines = saved_page.get_editor_property("lines")
        if len(hub_lines) != 0:
            texts = [str(l.get_editor_property("text")) for l in hub_lines]
            raise AssertionError(
                "Choice-only page 'Hub' gained {} line(s) on save: {}. The "
                "'(Empty page)' placeholder is being written back as real "
                "dialogue.".format(len(hub_lines), texts)
            )

unreal.log("[NB-TEST] {} pages written, Hub still line-free".format(len(pages)))

asset_tools.open_editor_for_assets([saved])
unreal.log("[NB-TEST] opened Conversation editor for {}".format(FULL_PATH))
