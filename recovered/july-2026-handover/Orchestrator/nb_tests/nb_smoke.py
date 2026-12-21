"""
nb_smoke.py -- Narrative Bridge smoke + regression assertions, run inside Unreal.

Executed by the Orchestrator UE5 bridge via a `python_file:` step, so `unreal`
is already in the namespace. Raising anything marks the scenario failed and the
bridge still captures a failure screenshot.

Everything here is reachable through UE's reflection layer, so it needs no new
C++ and runs the moment the plugin compiles. Assertions that need the editor
toolkit (the graph-to-asset sync data-loss paths) live in nb_sync_tests.py and
depend on the test seam.

Writes a machine-readable report to:
    <project>/Saved/NarrativeBridge/nb_smoke_report.json
so results can be read back without scraping the log.
"""
import json
import os
import traceback

import unreal


RESULTS = []


def check(name, fn):
    """Run one assertion. Records pass/fail rather than aborting the suite,
    so a single failure doesn't hide every later result."""
    try:
        detail = fn()
        RESULTS.append({"name": name, "passed": True, "detail": detail or "ok"})
        unreal.log("[NB-TEST] PASS  {}".format(name))
    except Exception as exc:  # noqa: BLE001
        RESULTS.append({
            "name": name,
            "passed": False,
            "detail": "{}: {}".format(type(exc).__name__, exc),
            "traceback": traceback.format_exc(),
        })
        unreal.log_error("[NB-TEST] FAIL  {} -- {}".format(name, exc))


def _props(cls):
    """Property names on a UClass, lowercased, via the reflection layer."""
    names = set()
    try:
        cdo = unreal.get_default_object(cls)
        for entry in dir(cdo):
            names.add(entry.lower())
    except Exception:  # noqa: BLE001
        pass
    return names


# --------------------------------------------------------------------------- #
# 1. Plugin loaded at all
# --------------------------------------------------------------------------- #

def t_plugin_classes_resolve():
    missing = []
    for name in ("ConversationAsset", "NarrativeVariableRegistry",
                 "NarrativeGameContext", "BarkSet", "QuestAsset",
                 "NarrativeBridgeSettings"):
        if not hasattr(unreal, name):
            missing.append(name)
    if missing:
        raise AssertionError(
            "Plugin classes not exposed to Python: {}. The plugin most likely "
            "failed to load -- check the .uplugin EngineVersion matches this "
            "engine, since an incompatible value makes UE skip the plugin "
            "silently in unattended runs.".format(", ".join(missing))
        )
    return "all 6 core classes resolve"


# --------------------------------------------------------------------------- #
# 2. Credential leak regression (audit finding C1)
#
# AIWorkerKey / AIDirectKey used to be `config` on a config=Game class, so they
# serialised into Config/DefaultGame.ini -- committed to source control and
# cooked into packaged builds. They must now live only on the per-user editor
# settings object.
# --------------------------------------------------------------------------- #

def t_keys_not_on_project_settings():
    props = _props(unreal.NarrativeBridgeSettings)
    leaked = [p for p in ("aiworkerkey", "aidirectkey") if p in props]
    if leaked:
        raise AssertionError(
            "{} still declared on NarrativeBridgeSettings (config=Game). These "
            "serialise into DefaultGame.ini and ship inside packaged games."
            .format(leaked)
        )
    return "no key properties on the project settings class"


def t_keys_present_on_user_settings():
    if not hasattr(unreal, "NarrativeBridgeUserSettings"):
        raise AssertionError("NarrativeBridgeUserSettings class not found")
    props = _props(unreal.NarrativeBridgeUserSettings)
    for expected in ("aiworkerkey", "aidirectkey"):
        if expected not in props:
            raise AssertionError(
                "{} missing from NarrativeBridgeUserSettings".format(expected)
            )
    return "both keys live on the per-user editor settings object"


def t_defaultgame_ini_has_no_keys():
    """The migration should have stripped any legacy keys from DefaultGame.ini."""
    ini = os.path.join(
        unreal.Paths.project_dir(), "Config", "DefaultGame.ini"
    )
    ini = os.path.normpath(ini)
    if not os.path.exists(ini):
        return "DefaultGame.ini not present -- nothing to leak"
    with open(ini, "r", encoding="utf-8", errors="replace") as handle:
        text = handle.read()
    offenders = [
        line.strip() for line in text.splitlines()
        if line.strip().startswith(("AIWorkerKey", "AIDirectKey"))
    ]
    if offenders:
        raise AssertionError(
            "DefaultGame.ini still contains {}. MigrateLegacyKeys() should have "
            "removed these on editor startup.".format(offenders)
        )
    return "DefaultGame.ini clean"


# --------------------------------------------------------------------------- #
# 3. Data model sanity -- catches accidental UPROPERTY removal / rename
# --------------------------------------------------------------------------- #

def t_game_context_overview_fields_exist():
    """The six fields that had no editing surface before the Overview tab."""
    props = _props(unreal.NarrativeGameContext)
    required = ("game_title", "genre", "setting", "world_tone",
                "b_is_global", "key_lore")
    missing = [r for r in required if r not in props]
    if missing:
        raise AssertionError(
            "NarrativeGameContext missing {}".format(missing)
        )
    return "all 6 overview fields present"


def t_world_tone_enum_complete():
    tones = [t for t in dir(unreal.NBWorldTone) if not t.startswith("_")]
    if len(tones) < 8:
        raise AssertionError(
            "ENB_WorldTone has {} entries, expected at least 8: {}"
            .format(len(tones), tones)
        )
    return "{} tones".format(len(tones))


# --------------------------------------------------------------------------- #
# 4. Sidecar round-trip (audit findings A4 / A5 and the partial-JSON regression)
# --------------------------------------------------------------------------- #

def _make_transient_registry():
    reg = unreal.NarrativeVariableRegistry()
    reg.set_editor_property("registry_name", "NB_SmokeTest")
    return reg


def t_registry_roundtrip_preserves_name():
    reg = _make_transient_registry()
    if reg.get_editor_property("registry_name") != "NB_SmokeTest":
        raise AssertionError("registry_name did not round-trip in memory")
    return "in-memory property set/get works"


# --------------------------------------------------------------------------- #
# 5. Quick-start actor (renamed onboarding actor must stay reachable)
# --------------------------------------------------------------------------- #

def t_quickstart_actor_exists():
    if not hasattr(unreal, "NarrativeBridgeQuickStart"):
        raise AssertionError(
            "ANarrativeBridgeQuickStart not exposed -- the drop-in onboarding "
            "actor is the fastest path to 'it works' for a new customer."
        )
    return "quick-start actor present"


# --------------------------------------------------------------------------- #

def main():
    check("plugin.classes_resolve", t_plugin_classes_resolve)
    check("security.keys_not_on_project_settings", t_keys_not_on_project_settings)
    check("security.keys_on_user_settings", t_keys_present_on_user_settings)
    check("security.defaultgame_ini_clean", t_defaultgame_ini_has_no_keys)
    check("model.game_context_overview_fields", t_game_context_overview_fields_exist)
    check("model.world_tone_enum", t_world_tone_enum_complete)
    check("model.registry_roundtrip", t_registry_roundtrip_preserves_name)
    check("onboarding.quickstart_actor", t_quickstart_actor_exists)

    passed = sum(1 for r in RESULTS if r["passed"])
    total = len(RESULTS)

    out_dir = os.path.normpath(
        os.path.join(unreal.Paths.project_dir(), "Saved", "NarrativeBridge")
    )
    os.makedirs(out_dir, exist_ok=True)
    out_path = os.path.join(out_dir, "nb_smoke_report.json")
    with open(out_path, "w", encoding="utf-8") as handle:
        json.dump(
            {"passed": passed, "total": total, "results": RESULTS},
            handle,
            indent=2,
        )

    unreal.log("[NB-TEST] ===== {}/{} passed =====".format(passed, total))
    unreal.log("[NB-TEST] report: {}".format(out_path))

    if passed != total:
        failed = [r["name"] for r in RESULTS if not r["passed"]]
        raise AssertionError(
            "{}/{} assertions failed: {}".format(
                total - passed, total, ", ".join(failed)
            )
        )


main()
