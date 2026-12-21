# Narrative Bridge — Orchestrator Context

Automated test + capture pass for the Narrative Bridge UE5 plugin.

Run it with:

    cd C:\dev\Orchestrator
    .venv\Scripts\python orchestrator.py run --context contexts\narrativebridge.md

Add `--headless` for a faster no-window run. Note that `desktop_screenshot`
steps capture the OS desktop, so the editor-UI captures below only produce
useful images in a **non-headless** run.

## Project Type

ue5

## Launch

ue_exe: C:\UE_5.2\Engine\Binaries\Win64\UnrealEditor.exe
project: C:\Users\serpe\Documents\Unreal Projects\NarrativeBridge\NarrativeBridge.uproject
headless: false
startup_delay: 8
screenshot_resolution: 1920x1080
timeout_seconds: 900
python_root: C:\dev\Orchestrator
extra_args: -NoSound

## Scenarios

- label: "Plugin loads and core assertions pass"
  steps:
    - python_file: "nb_tests/nb_smoke.py"
  capture_after: false
  pass_criteria: "All assertions pass. Any failure is reported in Saved/NarrativeBridge/nb_smoke_report.json"

- label: "Game Context editor - Overview tab is present and populated"
  steps:
    - python_file: "nb_tests/nb_open_game_context.py"
    - wait: "3"
    - desktop_screenshot: "nb_game_context_overview.png"
  capture_after: false
  pass_criteria: "An Overview tab is visible alongside Characters/Locations/Events/Scenes/Factions/Glossary, showing Game Title, Genre, World Tone, Setting and Key Lore fields"

- label: "Conversation editor - Craft tab and graph render"
  steps:
    - python_file: "nb_tests/nb_open_conversation.py"
    - wait: "3"
    - desktop_screenshot: "nb_conversation_editor.png"
  capture_after: false
  pass_criteria: "The conversation editor opens with Graph, Craft, Preview, State and AI tabs. Graph nodes are visible and connected by wires."

## Known Acceptable States

- Output log shows warnings from LogTemp; the plugin has not yet moved to a dedicated log category
- The graph may show nodes without connecting wires — this is a known open defect, not a regression
- Empty Content Browser folders for Narrative Bridge asset types, since no demo content ships yet

## Visual Failure Indicators

- A modal dialog reading "designed for build X. Attempt to load it anyway?" — the .uplugin EngineVersion does not match the engine
- Any asset editor tab that is blank or shows only a title bar
- Text fields rendering the literal string "(Empty page)" as dialogue
- Error dialogs mentioning "Structure mismatch" or "Failed to parse JSON"
- Missing Overview tab in the Game Context editor
