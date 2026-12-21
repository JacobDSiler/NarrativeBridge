class NarrativeInspectBlend(EnumBase):
    r"""
    Easing used when the view blends between the player camera and the inspect camera.
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeInspectCamera.h
    
    """

    LINEAR: NarrativeInspectBlend #: 0
    CUBIC: NarrativeInspectBlend #: 1
    EASE_IN: NarrativeInspectBlend #: 2
    EASE_OUT: NarrativeInspectBlend #: 3
    EASE_IN_OUT: NarrativeInspectBlend #: 4
    ...

class DialogueBoxPosition(EnumBase):
    r"""
    EDialogue Box Position
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: DialogueStyle.h
    
    """

    TOP: DialogueBoxPosition #: 0
    MIDDLE: DialogueBoxPosition #: 1
    BOTTOM: DialogueBoxPosition #: 2
    ...

class DialogueBoxHorizontal(EnumBase):
    r"""
    EDialogue Box Horizontal
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: DialogueStyle.h
    
    """

    FILL: DialogueBoxHorizontal #: 0
    LEFT: DialogueBoxHorizontal #: 1
    CENTER: DialogueBoxHorizontal #: 2
    RIGHT: DialogueBoxHorizontal #: 3
    ...

class DialoguePortraitPlacement(EnumBase):
    r"""
    Where the speaker portrait sits relative to the dialogue text.
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: DialogueStyle.h
    
    """

    HIDDEN: DialoguePortraitPlacement #: 0: No portrait, even if the speaker has one.
    LEFT: DialoguePortraitPlacement #: 1: Portrait to the left of the text block. The usual JRPG / visual-novel layout.
    RIGHT: DialoguePortraitPlacement #: 2: Portrait to the right of the text block.
    ...

class NB_WorldTone(EnumBase):
    r"""
    Supporting structs
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeGameContext.h
    
    """

    NEUTRAL: NB_WorldTone #: 0
    DARK_GRITTY: NB_WorldTone #: 1
    HOPEFUL: NB_WorldTone #: 2
    COMEDIC: NB_WorldTone #: 3
    MYSTERY: NB_WorldTone #: 4
    HORROR: NB_WorldTone #: 5
    POLITICAL: NB_WorldTone #: 6
    ROMANTIC: NB_WorldTone #: 7
    ...

class QuestStageState(EnumBase):
    r"""
    Basic quest lifecycle states
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeQuestSubsystem.h
    
    """

    NONE: QuestStageState #: 0
    STARTED: QuestStageState #: 1
    COMPLETED: QuestStageState #: 2
    FAILED: QuestStageState #: 3
    ABANDONED: QuestStageState #: 4
    ...

class NB_VarType(EnumBase):
    r"""
    Variable type enum
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeVariableRegistry.h
    
    """

    BOOL: NB_VarType #: 0
    INT: NB_VarType #: 1
    FLOAT: NB_VarType #: 2
    STRING: NB_VarType #: 3
    ...

class NB_TTSProvider(EnumBase):
    r"""
    TTS Provider
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeVariableRegistry.h
    
    """

    NONE: NB_TTSProvider #: 0
    GOOGLE_TTS: NB_TTSProvider #: 1
    OPEN_AITTS: NB_TTSProvider #: 2
    ELEVEN_LABS: NB_TTSProvider #: 3
    ...

class NB_QuestState(EnumBase):
    r"""
    ENB Quest State
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: QuestAsset.h
    
    """

    NOT_STARTED: NB_QuestState #: 0
    STARTED: NB_QuestState #: 1
    COMPLETED: NB_QuestState #: 2
    FAILED: NB_QuestState #: 3
    ...

class NB_OnLine(MulticastDelegateBase):
    r"""
    Blueprint-dynamic delegates (bindable from BP Event Graphs)
    
    Args:
        line (NB_DialogueLine):
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: DialogueRunnerComponent.h
    
    """
    def __init__(self, *args: Any, **kwargs: Any) -> None:
        ...

class NB_OnChoices(MulticastDelegateBase):
    r"""
    NB on Choices  Delegate Signature
    
    Args:
        choices (Array[NB_DialogueChoice]):
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: DialogueRunnerComponent.h
    
    """
    def __init__(self, *args: Any, **kwargs: Any) -> None:
        ...

class NB_OnTag(MulticastDelegateBase):
    r"""
    NB on Tag  Delegate Signature
    
    Args:
        key (Name): 
        value (str):
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: DialogueRunnerComponent.h
    
    """
    def __init__(self, *args: Any, **kwargs: Any) -> None:
        ...

class NB_OnCinematic(MulticastDelegateBase):
    r"""
    NB on Cinematic  Delegate Signature
    
    Args:
        directive (NB_CinematicDirective):
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: DialogueRunnerComponent.h
    
    """
    def __init__(self, *args: Any, **kwargs: Any) -> None:
        ...

class NB_OnConversationStarted(MulticastDelegateBase):
    r"""
    Delegates
    
    Args:
        runner (DialogueRunnerComponent):
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: DialogueRunnerComponent.h
    
    """
    def __init__(self, *args: Any, **kwargs: Any) -> None:
        ...

class NB_OnConversationFinished(MulticastDelegateBase):
    r"""
    NB on Conversation Finished  Delegate Signature
    
    Args:
        runner (DialogueRunnerComponent):
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: DialogueRunnerComponent.h
    
    """
    def __init__(self, *args: Any, **kwargs: Any) -> None:
        ...

class OnNarrativeInspectEntered(MulticastDelegateBase):
    r"""
    On Narrative Inspect Entered  Delegate Signature
    
    Args:
        pawn (Pawn):
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeInspectCamera.h
    
    """
    def __init__(self, *args: Any, **kwargs: Any) -> None:
        ...

class OnNarrativeInspectExited(MulticastDelegateBase):
    r"""
    On Narrative Inspect Exited  Delegate Signature
    
    Args:
        pawn (Pawn):
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeInspectCamera.h
    
    """
    def __init__(self, *args: Any, **kwargs: Any) -> None:
        ...

class DialogueTagTriggeredSignature(MulticastDelegateBase):
    r"""
    Dialogue Tag Triggered Signature  Delegate Signature
    
    Args:
        tag_key (Name): 
        tag_value (str):
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeTagEventListenerComponent.h
    
    """
    def __init__(self, *args: Any, **kwargs: Any) -> None:
        ...

class NarrativeActionsDone(DelegateBase):
    r"""
    Narrative Actions Done  Delegate Signature
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeActions.h
    
    """
    def __init__(self, *args: Any, **kwargs: Any) -> None:
        ...

class OnBarkPlayed(MulticastDelegateBase):
    r"""
    On Bark Played  Delegate Signature
    
    Args:
        info (NB_BarkPlayedInfo):
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: BarkComponent.h
    
    """
    def __init__(self, *args: Any, **kwargs: Any) -> None:
        ...

class OnNarrativeChanged(MulticastDelegateBase):
    r"""
    On Narrative Changed  Delegate Signature
    
    Args:
        key_or_tag (Name):
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeStateSubsystem.h
    
    """
    def __init__(self, *args: Any, **kwargs: Any) -> None:
        ...

class OnNarrativeEvent(MulticastDelegateBase):
    r"""
    On Narrative Event  Delegate Signature
    
    Args:
        name (Name): 
        payload (NB_EventPayload):
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeEventSubsystem.h
    
    """
    def __init__(self, *args: Any, **kwargs: Any) -> None:
        ...

class OnNarrativeTransitionBlocked(MulticastDelegateBase):
    r"""
    On Narrative Transition Blocked  Delegate Signature
    
    Args:
        message (Text):
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeLevelTransition.h
    
    """
    def __init__(self, *args: Any, **kwargs: Any) -> None:
        ...

class OnNarrativeTransitionStarted(MulticastDelegateBase):
    r"""
    On Narrative Transition Started  Delegate Signature
    
    Args:
        target_level_name (Name):
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeLevelTransition.h
    
    """
    def __init__(self, *args: Any, **kwargs: Any) -> None:
        ...

class NB_DialogueLine(StructBase):
    r"""
    Dialogue data structures
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: DialogueRunnerComponent.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``expression`` (Name):  [Read-Write] Expression portrait for this line (Angry, Happy, Hurt...). Empty uses the speaker's default portrait.
    - ``localization_key`` (str):  [Read-Write] String table key for localized text. Leave empty to use Text directly.
    - ``sound`` (SoundBase):  [Read-Write] Voice audio for this line. Can be auto-generated via TTS or manually assigned.
    - ``speaker`` (Name):  [Read-Write] The character name who speaks this line.
    - ``tags`` (Map[Name, str]):  [Read-Write] Tags like 'require', 'set', 'event', 'goto', or custom keys.
    - ``text`` (Text):  [Read-Write] The actual dialogue text shown in-game.
    """
    def __init__(self, speaker: Name = "None", text: Text = "", sound: SoundBase = None, localization_key: str = "", expression: Name = "None", tags: Map[Name, str] = {}) -> None:
        ...
    @property
    def speaker(self) -> Name:
        r"""
        (Name):  [Read-Only] The character name who speaks this line.
        """
        ...
    @property
    def text(self) -> Text:
        r"""
        (Text):  [Read-Only] The actual dialogue text shown in-game.
        """
        ...
    @property
    def sound(self) -> SoundBase:
        r"""
        (SoundBase):  [Read-Only] Voice audio for this line. Can be auto-generated via TTS or manually assigned.
        """
        ...
    @property
    def localization_key(self) -> str:
        r"""
        (str):  [Read-Only] String table key for localized text. Leave empty to use Text directly.
        """
        ...
    @property
    def expression(self) -> Name:
        r"""
        (Name):  [Read-Only] Expression portrait for this line (Angry, Happy, Hurt...). Empty uses the speaker's default portrait.
        """
        ...
    @property
    def tags(self) -> Map[Name, str]:
        r"""
        (Map[Name, str]):  [Read-Only] Tags like 'require', 'set', 'event', 'goto', or custom keys.
        """
        ...

class NB_DialoguePage(StructBase):
    r"""
    NB Dialogue Page
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: DialogueRunnerComponent.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``choices`` (Array[NB_DialogueChoice]):  [Read-Write] Player choices shown after all lines have been delivered.
    - ``cinematic`` (NB_CinematicDirective):  [Read-Write] Camera, blend, shake, and visibility settings for this page.
    - ``graph_position`` (Vector2D):  [Read-Write] Position of this node in the graph editor canvas.
    - ``lines`` (Array[NB_DialogueLine]):  [Read-Write] Ordered list of dialogue lines on this page.
    - ``page_id`` (Name):  [Read-Write] Unique page ID — referenced by goto tags in choices.
    - ``sound`` (SoundBase):  [Read-Write] Audio that plays when this page starts. Use for ambient, music, or page-level narration.
    - ``tags`` (Map[Name, str]):  [Read-Write] Page-level tags. 'require' gates entry via smart-start scoring.
    """
    def __init__(self, page_id: Name = "None", lines: Array[NB_DialogueLine] = [], choices: Array[NB_DialogueChoice] = [], sound: SoundBase = None, cinematic: NB_CinematicDirective = ["None", 0.000000, None, 1.000000, [], []], tags: Map[Name, str] = {}, graph_position: Vector2D = [0.000000, 0.000000]) -> None:
        ...
    @property
    def page_id(self) -> Name:
        r"""
        (Name):  [Read-Only] Unique page ID — referenced by goto tags in choices.
        """
        ...
    @property
    def lines(self) -> Array[NB_DialogueLine]:
        r"""
        (Array[NB_DialogueLine]):  [Read-Only] Ordered list of dialogue lines on this page.
        """
        ...
    @property
    def choices(self) -> Array[NB_DialogueChoice]:
        r"""
        (Array[NB_DialogueChoice]):  [Read-Only] Player choices shown after all lines have been delivered.
        """
        ...
    @property
    def sound(self) -> SoundBase:
        r"""
        (SoundBase):  [Read-Only] Audio that plays when this page starts. Use for ambient, music, or page-level narration.
        """
        ...
    @property
    def cinematic(self) -> NB_CinematicDirective:
        r"""
        (NB_CinematicDirective):  [Read-Only] Camera, blend, shake, and visibility settings for this page.
        """
        ...
    @property
    def tags(self) -> Map[Name, str]:
        r"""
        (Map[Name, str]):  [Read-Only] Page-level tags. 'require' gates entry via smart-start scoring.
        """
        ...
    @property
    def graph_position(self) -> Vector2D:
        r"""
        (Vector2D):  [Read-Only] Position of this node in the graph editor canvas.
        """
        ...

class NB_CinematicDirective(StructBase):
    r"""
    Cinematic directive — per-page camera + visibility control
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: DialogueRunnerComponent.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``blend_time`` (float):  [Read-Write] Blend duration in seconds. 0 = instant cut.
    - ``camera_shake`` (type(Class)):  [Read-Write] Camera shake class to play on this page. Leave empty for none.
    - ``camera_shake_scale`` (float):  [Read-Write] Shake intensity multiplier.
    - ``camera_tag`` (Name):  [Read-Write] Actor tag of the CameraActor to cut/blend to when this page starts.
    - ``hide_actor_tags`` (Array[Name]):  [Read-Write] Actors with these tags will be hidden when this page starts.
    - ``show_actor_tags`` (Array[Name]):  [Read-Write] Actors with these tags will be set visible when this page starts.
    """
    def __init__(self, camera_tag: Name = "None", blend_time: float = 0.000000, camera_shake: Class = None, camera_shake_scale: float = 0.000000, show_actor_tags: Array[Name] = [], hide_actor_tags: Array[Name] = []) -> None:
        ...
    @property
    def camera_tag(self) -> Name:
        r"""
        (Name):  [Read-Write] Actor tag of the CameraActor to cut/blend to when this page starts.
        """
        ...
    @camera_tag.setter
    def camera_tag(self, value: Name) -> None:
        ...
    @property
    def blend_time(self) -> float:
        r"""
        (float):  [Read-Write] Blend duration in seconds. 0 = instant cut.
        """
        ...
    @blend_time.setter
    def blend_time(self, value: float) -> None:
        ...
    @property
    def camera_shake(self) -> Class:
        r"""
        (type(Class)):  [Read-Write] Camera shake class to play on this page. Leave empty for none.
        """
        ...
    @camera_shake.setter
    def camera_shake(self, value: Class) -> None:
        ...
    @property
    def camera_shake_scale(self) -> float:
        r"""
        (float):  [Read-Write] Shake intensity multiplier.
        """
        ...
    @camera_shake_scale.setter
    def camera_shake_scale(self, value: float) -> None:
        ...
    @property
    def show_actor_tags(self) -> Array[Name]:
        r"""
        (Array[Name]):  [Read-Write] Actors with these tags will be set visible when this page starts.
        """
        ...
    @show_actor_tags.setter
    def show_actor_tags(self, value: Array[Name]) -> None:
        ...
    @property
    def hide_actor_tags(self) -> Array[Name]:
        r"""
        (Array[Name]):  [Read-Write] Actors with these tags will be hidden when this page starts.
        """
        ...
    @hide_actor_tags.setter
    def hide_actor_tags(self, value: Array[Name]) -> None:
        ...

class NB_DialogueChoice(StructBase):
    r"""
    NB Dialogue Choice
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: DialogueRunnerComponent.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``localization_key`` (str):  [Read-Write] String table key for localized choice text. Leave empty to use Text directly.
    - ``tags`` (Map[Name, str]):  [Read-Write] Tags like 'goto', 'require', 'set', 'event', or custom keys.
    - ``text`` (Text):  [Read-Write] Text displayed for this dialogue choice.
    """
    def __init__(self, text: Text = "", localization_key: str = "", tags: Map[Name, str] = {}) -> None:
        ...
    @property
    def text(self) -> Text:
        r"""
        (Text):  [Read-Only] Text displayed for this dialogue choice.
        """
        ...
    @property
    def localization_key(self) -> str:
        r"""
        (str):  [Read-Only] String table key for localized choice text. Leave empty to use Text directly.
        """
        ...
    @property
    def tags(self) -> Map[Name, str]:
        r"""
        (Map[Name, str]):  [Read-Only] Tags like 'goto', 'require', 'set', 'event', or custom keys.
        """
        ...

class NB_BarkPlayedInfo(StructBase):
    r"""
    Payload broadcast when a bark fires.
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: BarkComponent.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``audio_duration`` (float):  [Read-Write]
    - ``bark_source`` (Actor):  [Read-Write] The actor that owns this bark component (the NPC).
    - ``priority`` (int32):  [Read-Write]
    - ``sound`` (SoundBase):  [Read-Write]
    - ``text`` (Text):  [Read-Write]
    """
    def __init__(self, text: Text = "", sound: SoundBase = None, audio_duration: float = 0.000000, priority: int = 0, bark_source: Actor = None) -> None:
        ...
    @property
    def text(self) -> Text:
        r"""
        (Text):  [Read-Only]
        """
        ...
    @property
    def sound(self) -> SoundBase:
        r"""
        (SoundBase):  [Read-Only]
        """
        ...
    @property
    def audio_duration(self) -> float:
        r"""
        (float):  [Read-Only]
        """
        ...
    @property
    def priority(self) -> int:
        r"""
        (int32):  [Read-Only]
        """
        ...
    @property
    def bark_source(self) -> Actor:
        r"""
        (Actor):  [Read-Only] The actor that owns this bark component (the NPC).
        """
        ...

class NB_EventPayload(StructBase):
    r"""
    NB Event Payload
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeEventSubsystem.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``data`` (Map[Name, str]):  [Read-Write]
    """
    def __init__(self, data: Map[Name, str] = {}) -> None:
        ...
    @property
    def data(self) -> Map[Name, str]:
        r"""
        (Map[Name, str]):  [Read-Write]
        """
        ...
    @data.setter
    def data(self, value: Map[Name, str]) -> None:
        ...

class NB_BarkEntry(StructBase):
    r"""
    NB Bark Entry
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: BarkSet.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``cooldown_seconds`` (float):  [Read-Write]
    - ``localization_key`` (str):  [Read-Write] String table key for localized text. Leave empty to use Text directly.
    - ``max_plays`` (int32):  [Read-Write] Max times this entry can play. 0 = unlimited.
    - ``priority`` (int32):  [Read-Write] Higher priority entries are chosen first. Among equal priority, weight is used.
    - ``sound`` (SoundBase):  [Read-Write] Optional audio to play with this bark.
    - ``tags`` (Map[Name, str]):  [Read-Write] Require/voice/sfx tags — "require" is evaluated against NarrativeStateSubsystem.
    - ``text`` (Text):  [Read-Write]
    - ``weight`` (int32):  [Read-Write] Relative weight for random selection among same-priority candidates.
    """
    def __init__(self, text: Text = "", sound: SoundBase = None, localization_key: str = "", priority: int = 0, weight: int = 0, cooldown_seconds: float = 0.000000, max_plays: int = 0, tags: Map[Name, str] = {}) -> None:
        ...
    @property
    def text(self) -> Text:
        r"""
        (Text):  [Read-Only]
        """
        ...
    @property
    def sound(self) -> SoundBase:
        r"""
        (SoundBase):  [Read-Only] Optional audio to play with this bark.
        """
        ...
    @property
    def localization_key(self) -> str:
        r"""
        (str):  [Read-Only] String table key for localized text. Leave empty to use Text directly.
        """
        ...
    @property
    def priority(self) -> int:
        r"""
        (int32):  [Read-Only] Higher priority entries are chosen first. Among equal priority, weight is used.
        """
        ...
    @property
    def weight(self) -> int:
        r"""
        (int32):  [Read-Only] Relative weight for random selection among same-priority candidates.
        """
        ...
    @property
    def cooldown_seconds(self) -> float:
        r"""
        (float):  [Read-Only]
        """
        ...
    @property
    def max_plays(self) -> int:
        r"""
        (int32):  [Read-Only] Max times this entry can play. 0 = unlimited.
        """
        ...
    @property
    def tags(self) -> Map[Name, str]:
        r"""
        (Map[Name, str]):  [Read-Only] Require/voice/sfx tags — "require" is evaluated against NarrativeStateSubsystem.
        """
        ...

class QuestRuntimeState(StructBase):
    r"""
    Runtime record for a quest
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeQuestSubsystem.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``current_stage`` (int32):  [Read-Only]
    - ``state`` (QuestStageState):  [Read-Only]
    """
    def __init__(self, state: QuestStageState = QuestStageState.NONE, current_stage: int = 0) -> None:
        ...
    @property
    def state(self) -> QuestStageState:
        r"""
        (QuestStageState):  [Read-Only]
        """
        ...
    @property
    def current_stage(self) -> int:
        r"""
        (int32):  [Read-Only]
        """
        ...

class NB_NameIntPair(StructBase):
    r"""
    --- NEW: simple pair structs for replication ---
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeReplicator.h
    
    """
    def __init__(self) -> None:
        ...

class NB_NameBoolPair(StructBase):
    r"""
    NB Name Bool Pair
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeReplicator.h
    
    """
    def __init__(self) -> None:
        ...

class NB_Facts(StructBase):
    r"""
    NB Facts
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeStateSubsystem.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``bools`` (Map[Name, bool]):  [Read-Write]
    - ``floats`` (Map[Name, float]):  [Read-Write]
    - ``ints`` (Map[Name, int32]):  [Read-Write]
    - ``strings`` (Map[Name, str]):  [Read-Write]
    """
    def __init__(self, ints: Map[Name, int] = {}, floats: Map[Name, float] = {}, bools: Map[Name, bool] = {}, strings: Map[Name, str] = {}) -> None:
        ...
    @property
    def ints(self) -> Map[Name, int]:
        r"""
        (Map[Name, int32]):  [Read-Write]
        """
        ...
    @ints.setter
    def ints(self, value: Map[Name, int]) -> None:
        ...
    @property
    def floats(self) -> Map[Name, float]:
        r"""
        (Map[Name, float]):  [Read-Write]
        """
        ...
    @floats.setter
    def floats(self, value: Map[Name, float]) -> None:
        ...
    @property
    def bools(self) -> Map[Name, bool]:
        r"""
        (Map[Name, bool]):  [Read-Write]
        """
        ...
    @bools.setter
    def bools(self, value: Map[Name, bool]) -> None:
        ...
    @property
    def strings(self) -> Map[Name, str]:
        r"""
        (Map[Name, str]):  [Read-Write]
        """
        ...
    @strings.setter
    def strings(self, value: Map[Name, str]) -> None:
        ...

class NB_VariableEntry(StructBase):
    r"""
    A single variable entry in the registry
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeVariableRegistry.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``category`` (str):  [Read-Write] Optional grouping label (e.g. "Player", "World", "Act1").
      Variables with the same category are grouped together in the crafter UI.
    - ``default_value`` (str):  [Read-Write] The default value as a string — parsed according to Type at seed time.
      Bool: "true"/"false". Int: "0". Float: "0.0". String: any value.
      Only meaningful when bHasDefault is true.
    - ``description`` (str):  [Read-Write] Human-readable description shown in the Dialogue Crafter tooltip.
    - ``has_default`` (bool):  [Read-Write] Whether this variable should be seeded into NarrativeStateSubsystem
      at game start if it hasn't been set yet.
    - ``name`` (Name):  [Read-Write] The variable name as used in require/set tags and Blueprint nodes.
    - ``type`` (NB_VarType):  [Read-Write] Data type of this variable.
    """
    def __init__(self, name: Name = "None", type: NB_VarType = NB_VarType.BOOL, description: str = "", category: str = "", has_default: bool = False, default_value: str = "") -> None:
        ...
    @property
    def name(self) -> Name:
        r"""
        (Name):  [Read-Write] The variable name as used in require/set tags and Blueprint nodes.
        """
        ...
    @name.setter
    def name(self, value: Name) -> None:
        ...
    @property
    def type(self) -> NB_VarType:
        r"""
        (NB_VarType):  [Read-Write] Data type of this variable.
        """
        ...
    @type.setter
    def type(self, value: NB_VarType) -> None:
        ...
    @property
    def description(self) -> str:
        r"""
        (str):  [Read-Write] Human-readable description shown in the Dialogue Crafter tooltip.
        """
        ...
    @description.setter
    def description(self, value: str) -> None:
        ...
    @property
    def category(self) -> str:
        r"""
        (str):  [Read-Write] Optional grouping label (e.g. "Player", "World", "Act1").
        Variables with the same category are grouped together in the crafter UI.
        """
        ...
    @category.setter
    def category(self, value: str) -> None:
        ...
    @property
    def has_default(self) -> bool:
        r"""
        (bool):  [Read-Write] Whether this variable should be seeded into NarrativeStateSubsystem
        at game start if it hasn't been set yet.
        """
        ...
    @has_default.setter
    def has_default(self, value: bool) -> None:
        ...
    @property
    def default_value(self) -> str:
        r"""
        (str):  [Read-Write] The default value as a string — parsed according to Type at seed time.
        Bool: "true"/"false". Int: "0". Float: "0.0". String: any value.
        Only meaningful when bHasDefault is true.
        """
        ...
    @default_value.setter
    def default_value(self, value: str) -> None:
        ...

class NB_QuestEntry(StructBase):
    r"""
    A single quest entry in the registry
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeVariableRegistry.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``category`` (str):  [Read-Write] Category/chapter grouping (e.g. "Act 1", "Side Quests").
    - ``description`` (str):  [Read-Write] Designer notes — what this quest is about, triggers, rewards etc.
    - ``display_name`` (str):  [Read-Write] Friendly name shown in the UI (e.g. "Find the Wedding Ring").
    - ``quest_id`` (Name):  [Read-Write] The quest ID as used in QuestStart/QuestComplete tags.
    """
    def __init__(self, quest_id: Name = "None", display_name: str = "", description: str = "", category: str = "") -> None:
        ...
    @property
    def quest_id(self) -> Name:
        r"""
        (Name):  [Read-Write] The quest ID as used in QuestStart/QuestComplete tags.
        """
        ...
    @quest_id.setter
    def quest_id(self, value: Name) -> None:
        ...
    @property
    def display_name(self) -> str:
        r"""
        (str):  [Read-Write] Friendly name shown in the UI (e.g. "Find the Wedding Ring").
        """
        ...
    @display_name.setter
    def display_name(self, value: str) -> None:
        ...
    @property
    def description(self) -> str:
        r"""
        (str):  [Read-Write] Designer notes — what this quest is about, triggers, rewards etc.
        """
        ...
    @description.setter
    def description(self, value: str) -> None:
        ...
    @property
    def category(self) -> str:
        r"""
        (str):  [Read-Write] Category/chapter grouping (e.g. "Act 1", "Side Quests").
        """
        ...
    @category.setter
    def category(self, value: str) -> None:
        ...

class NB_SpeakerEntry(StructBase):
    r"""
    A registered speaker entry
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeVariableRegistry.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``default_portrait`` (Texture2D):  [Read-Write] Portrait shown for this speaker's lines. Leave empty for a speaker with no portrait -- the dialogue box simply renders without one.
    - ``description`` (str):  [Read-Write] Optional description — role, location, notes for writers.
    - ``expressions`` (Map[Name, Texture2D]):  [Read-Write] Named expression variants (Angry, Happy, Hurt...). A line picks one by name; anything unrecognised falls back to the default portrait.
    - ``language_code`` (str):  [Read-Write] Language code for Google TTS. e.g. "en-US", "en-GB"
    - ``name`` (Name):  [Read-Write] The speaker name as it appears in dialogue lines (e.g. "Villager", "Player").
    - ``tts_provider`` (NB_TTSProvider):  [Read-Write] TTS provider for editor-time voice generation.
    - ``voice_id`` (str):  [Read-Write] Provider-specific voice identifier.
      Google: e.g. "en-US-Neural2-D"
      OpenAI: e.g. "onyx", "nova", "shimmer"
      ElevenLabs: voice ID from your account
    """
    def __init__(self, name: Name = "None", description: str = "", tts_provider: NB_TTSProvider = NB_TTSProvider.NONE, voice_id: str = "", language_code: str = "", default_portrait: Texture2D = None, expressions: Map[Name, Texture2D] = {}) -> None:
        ...
    @property
    def name(self) -> Name:
        r"""
        (Name):  [Read-Write] The speaker name as it appears in dialogue lines (e.g. "Villager", "Player").
        """
        ...
    @name.setter
    def name(self, value: Name) -> None:
        ...
    @property
    def description(self) -> str:
        r"""
        (str):  [Read-Write] Optional description — role, location, notes for writers.
        """
        ...
    @description.setter
    def description(self, value: str) -> None:
        ...
    @property
    def tts_provider(self) -> NB_TTSProvider:
        r"""
        (NB_TTSProvider):  [Read-Write] TTS provider for editor-time voice generation.
        """
        ...
    @tts_provider.setter
    def tts_provider(self, value: NB_TTSProvider) -> None:
        ...
    @property
    def voice_id(self) -> str:
        r"""
        (str):  [Read-Write] Provider-specific voice identifier.
        Google: e.g. "en-US-Neural2-D"
        OpenAI: e.g. "onyx", "nova", "shimmer"
        ElevenLabs: voice ID from your account
        """
        ...
    @voice_id.setter
    def voice_id(self, value: str) -> None:
        ...
    @property
    def language_code(self) -> str:
        r"""
        (str):  [Read-Write] Language code for Google TTS. e.g. "en-US", "en-GB"
        """
        ...
    @language_code.setter
    def language_code(self, value: str) -> None:
        ...
    @property
    def default_portrait(self) -> Texture2D:
        r"""
        (Texture2D):  [Read-Write] Portrait shown for this speaker's lines. Leave empty for a speaker with no portrait -- the dialogue box simply renders without one.
        """
        ...
    @default_portrait.setter
    def default_portrait(self, value: Texture2D) -> None:
        ...
    @property
    def expressions(self) -> Map[Name, Texture2D]:
        r"""
        (Map[Name, Texture2D]):  [Read-Write] Named expression variants (Angry, Happy, Hurt...). A line picks one by name; anything unrecognised falls back to the default portrait.
        """
        ...
    @expressions.setter
    def expressions(self, value: Map[Name, Texture2D]) -> None:
        ...

class NB_QuestObjective(StructBase):
    r"""
    NB Quest Objective
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: QuestAsset.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``conditions`` (Map[Name, str]):  [Read-Write] Conditions that must pass for this objective to be completable.
      Uses the standard tag map: "require" = condition expression.
    - ``description`` (Text):  [Read-Write] Designer description / notes.
    - ``display_name`` (Text):  [Read-Write] Display text shown in the quest journal (e.g. "Talk to Stanton about the ring").
    - ``id`` (Name):  [Read-Write] Unique identifier for this objective (e.g. "TalkToStanton").
    - ``on_complete`` (Map[Name, str]):  [Read-Write] Actions triggered when this objective completes.
      Standard tags: "set", "event", "addtag", etc.
    - ``optional`` (bool):  [Read-Write] If true, this objective is optional and won't block quest completion.
    - ``required_count`` (int32):  [Read-Write] For countable objectives (e.g. "Collect 5 herbs"). 0 = single completion.
    """
    def __init__(self, id: Name = "None", display_name: Text = "", description: Text = "", optional: bool = False, required_count: int = 0, conditions: Map[Name, str] = {}, on_complete: Map[Name, str] = {}) -> None:
        ...
    @property
    def id(self) -> Name:
        r"""
        (Name):  [Read-Only] Unique identifier for this objective (e.g. "TalkToStanton").
        """
        ...
    @property
    def display_name(self) -> Text:
        r"""
        (Text):  [Read-Only] Display text shown in the quest journal (e.g. "Talk to Stanton about the ring").
        """
        ...
    @property
    def description(self) -> Text:
        r"""
        (Text):  [Read-Only] Designer description / notes.
        """
        ...
    @property
    def optional(self) -> bool:
        r"""
        (bool):  [Read-Only] If true, this objective is optional and won't block quest completion.
        """
        ...
    @property
    def required_count(self) -> int:
        r"""
        (int32):  [Read-Only] For countable objectives (e.g. "Collect 5 herbs"). 0 = single completion.
        """
        ...
    @property
    def conditions(self) -> Map[Name, str]:
        r"""
        (Map[Name, str]):  [Read-Only] Conditions that must pass for this objective to be completable.
        Uses the standard tag map: "require" = condition expression.
        """
        ...
    @property
    def on_complete(self) -> Map[Name, str]:
        r"""
        (Map[Name, str]):  [Read-Only] Actions triggered when this objective completes.
        Standard tags: "set", "event", "addtag", etc.
        """
        ...

class NB_CharacterEntry(StructBase):
    r"""
    NB Character Entry
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeGameContext.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``ipa_pronunciation`` (str):  [Read-Write] IPA pronunciation for Google Cloud TTS — e.g. "ɛɹ.skɪn" for "Earskin".
      When set, the name is wrapped in SSML phoneme tags for precise control.
      OpenAI and ElevenLabs ignore this and use the Pronunciation field.
    - ``name`` (Name):  [Read-Write] Character name — appears in Speaker autocomplete in dialogue editor.
    - ``personality`` (str):  [Read-Write] Personality description for AI dialogue generation.
    - ``pronunciation`` (str):  [Read-Write] Phonetic pronunciation hint for TTS — e.g. "air skin" for "Earskin".
      When set, the character's name is replaced with this text before TTS.
      Works with all TTS providers.
    - ``relationships`` (str):  [Read-Write] Relationships to other characters — e.g. "Reports to Director Kane".
    - ``role`` (str):  [Read-Write] Role in the story — e.g. "Protagonist", "Antagonist", "Office Manager".
    - ``speaking_style`` (str):  [Read-Write] How this character speaks — e.g. "Dry wit, formal, uses understatement".
    """
    def __init__(self) -> None:
        ...

class NB_FactionEntry(StructBase):
    r"""
    NB Faction Entry
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeGameContext.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``alignment`` (str):  [Read-Write] e.g. "Lawful", "Neutral", "Hostile", "Secret"
    - ``description`` (str):  [Read-Write]
    - ``name`` (Name):  [Read-Write]
    """
    def __init__(self) -> None:
        ...

class NB_GlossaryEntry(StructBase):
    r"""
    NB Glossary Entry
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeGameContext.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``definition`` (str):  [Read-Write]
    - ``ipa_pronunciation`` (str):  [Read-Write] Optional IPA (International Phonetic Alphabet) pronunciation.
      e.g. "ɛl.ɛ.kɹɑ" for "Elekra".
      
      When set AND the TTS provider is Google Cloud, the term is wrapped
      in an SSML <phoneme> tag for precise pronunciation control.
      OpenAI and ElevenLabs do not support SSML, so they fall back to the
      plain-text Pronunciation field above.
      
      Leave empty to use the plain-text pronunciation for all providers.
    - ``pronunciation`` (str):  [Read-Write] Phonetic pronunciation hint for TTS engines — e.g. "AY-ther-vail".
      When set, this replaces the Term in text sent to TTS so the voice
      speaks it correctly. The original text in dialogue assets is unchanged.
      Leave empty to let the TTS engine pronounce the term naturally.
    - ``term`` (str):  [Read-Write] World-specific term — e.g. "Aetherveil", "Clockwork Syndicate"
    """
    def __init__(self) -> None:
        ...

class NB_LocationEntry(StructBase):
    r"""
    NB Location Entry
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeGameContext.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``connected_characters`` (Array[Name]):  [Read-Write] Characters typically found here.
    - ``description`` (str):  [Read-Write] Physical description, sensory details, atmosphere.
    - ``key_features`` (str):  [Read-Write] Notable props, objects, or features at this location.
    - ``mood`` (str):  [Read-Write] Mood/atmosphere — e.g. "Tense", "Welcoming", "Eerie", "Bustling".
    - ``name`` (str):  [Read-Write] Location name — e.g. "The Rusty Compass", "Sky Bridge Level 3"
    """
    def __init__(self) -> None:
        ...

class NB_EventEntry(StructBase):
    r"""
    NB Event Entry
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeGameContext.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``consequences`` (str):  [Read-Write] What changes because of this event? Story consequences.
    - ``description`` (str):  [Read-Write] What happens and why it matters.
    - ``location`` (str):  [Read-Write] Where does this event occur?
    - ``participants`` (Array[Name]):  [Read-Write] Characters involved in this event.
    - ``sequence_order`` (int32):  [Read-Write] Suggested sequence order (0-based). Multiple events can share the
      same number for concurrent events. Used for editorial ordering only.
    - ``title`` (str):  [Read-Write] Short event title — e.g. "The Patrol Disappears", "Dex's Map Reveals the Pattern"
    - ``trigger`` (str):  [Read-Write] What triggers or causes this event?
    """
    def __init__(self) -> None:
        ...

class NB_SceneEntry(StructBase):
    r"""
    A Scene is a self-contained dramatic unit with enough context to generate
    a full game sequence — conversations, barks, quests, camera directives.
    Think of it as a "recipe" the plugin can use to build playable content.
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeGameContext.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``conflict`` (str):  [Read-Write] The core conflict, tension, or question driving this scene.
    - ``dialogue_hooks`` (str):  [Read-Write] Key dialogue moments or lines that should appear in this scene.
    - ``gameplay_hooks`` (str):  [Read-Write] Connections to quests, variables, or other scenes.
    - ``location`` (str):  [Read-Write] Where the scene takes place.
    - ``participants`` (Array[Name]):  [Read-Write] Characters who speak or act in this scene.
    - ``resolution`` (str):  [Read-Write] How the scene can resolve — possible outcomes.
    - ``sequence_order`` (int32):  [Read-Write] Suggested sequence order within the narrative.
      Scenes with the same order can happen in any order.
    - ``setup`` (str):  [Read-Write] The dramatic setup — what's happening when this scene starts.
    - ``title`` (str):  [Read-Write] Scene title — e.g. "Maren Warns the Traveller", "Dex Reveals the Map"
    - ``tone`` (str):  [Read-Write] Emotional tone or atmosphere — e.g. "Suspicious warmth", "Rising dread".
    """
    def __init__(self) -> None:
        ...

class DialoguePlayerController(PlayerController):
    r"""
    Dialogue Player Controller
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: DialoguePlayerController.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``actor_guid`` (Guid):  [Read-Write] The GUID for this actor.
      
      Note: Don't use VisibleAnywhere here to avoid getting the CPF_Edit flag and get this property reset when resetting to defaults.
            See FActorDetails::AddActorCategory and EditorUtilities::CopySingleProperty for details.
    - ``allow_tick_before_begin_play`` (bool):  [Read-Write] Whether we allow this Actor to tick before it receives the BeginPlay event.
      Normally we don't tick actors until after BeginPlay; this setting allows this behavior to be overridden.
      This Actor must be able to tick for this setting to be relevant.
    - ``always_relevant`` (bool):  [Read-Write] Always relevant for network (overrides bOnlyRelevantToOwner).
    - ``async_physics_data_class`` (type(Class)):  [Read-Write] The type of async physics data object to use
    - ``async_physics_tick_enabled`` (bool):  [Read-Write] Whether to use use the async physics tick with this actor.
    - ``attach_to_pawn`` (bool):  [Read-Write] If true, the controller location will match the possessed Pawn's location. If false, it will not be updated. Rotation will match ControlRotation in either case.
      Since a Controller's location is normally inaccessible, this is intended mainly for purposes of being able to attach
      an Actor that follows the possessed Pawn location, but that still has the full aim rotation (since a Pawn might
      update only some components of the rotation).
    - ``auto_destroy_when_finished`` (bool):  [Read-Write] If true then destroy self when "finished", meaning all relevant components report that they are done and no timelines or timers are in flight.
    - ``auto_manage_active_camera_target`` (bool):  [Read-Write] True to allow this player controller to manage the camera target for you,
      typically by using the possessed pawn as the camera target. Set to false
      if you want to manually control the camera target.
    - ``auto_receive_input`` (AutoReceiveInput):  [Read-Write] Automatically registers this actor to receive input from a player.
    - ``block_input`` (bool):  [Read-Write] If true, all input on the stack below this actor will not be considered
    - ``call_pre_replication`` (bool):  [Read-Write]
    - ``call_pre_replication_for_replay`` (bool):  [Read-Write]
    - ``can_be_damaged`` (bool):  [Read-Write] Whether this actor can take damage. Must be true for damage events (e.g. ReceiveDamage()) to be called.
      see: https://www.unrealengine.com/blog/damage-in-ue4
      see: TakeDamage(), ReceiveDamage()
    - ``can_be_in_cluster`` (bool):  [Read-Write] If true, this actor can be put inside of a GC Cluster to improve Garbage Collection performance
    - ``cheat_class`` (type(Class)):  [Read-Write] Class of my CheatManager.
      see: CheatManager for more information about when it will be instantiated.
    - ``cheat_manager`` (CheatManager):  [Read-Write] Object that manages "cheat" commands.
      
      By default:
            - In Shipping configurations, the manager is always disabled because UE_WITH_CHEAT_MANAGER is 0
        - When playing in the editor, cheats are always enabled
        - In other cases, cheats are enabled by default in single player games but can be forced on with the EnableCheats console command
      
      This behavior can be changed either by overriding APlayerController::EnableCheats or AGameModeBase::AllowCheats.
    - ``click_event_keys`` (Array[Key]):  [Read-Write] List of keys that will cause click events to be forwarded, default to left click
    - ``content_bundle_guid`` (Guid):  [Read-Write] The GUID for this actor's content bundle.
    - ``current_click_trace_channel`` (CollisionChannel):  [Read-Write] Trace channel currently being used for determining what world object was clicked on.
    - ``current_mouse_cursor`` (MouseCursor):  [Read-Write] Currently visible mouse cursor
    - ``custom_time_dilation`` (float):  [Read-Write] Allow each actor to run at a different time speed. The DeltaTime for a frame is multiplied by the global TimeDilation (in WorldSettings) and this CustomTimeDilation for this actor's tick.
    - ``data_layer_assets`` (Array[DataLayerAsset]):  [Read-Write]
    - ``data_layers`` (Array[ActorDataLayer]):  [Read-Only] DataLayers the actor belongs to.
    - ``default_click_trace_channel`` (CollisionChannel):  [Read-Write] Default trace channel used for determining what world object was clicked on.
    - ``default_mouse_cursor`` (MouseCursor):  [Read-Write] Type of mouse cursor to show by default
    - ``default_update_overlaps_method_during_level_streaming`` (ActorUpdateOverlapsMethod):  [Read-Only] Default value taken from config file for this class when 'UseConfigDefault' is chosen for
      'UpdateOverlapsMethodDuringLevelStreaming'. This allows a default to be chosen per class in the matching config.
      For example, for Actor it could be specified in DefaultEngine.ini as:
      
      [/Script/Engine.Actor]
      DefaultUpdateOverlapsMethodDuringLevelStreaming = OnlyUpdateMovable
      
      Another subclass could set their default to something different, such as:
      
      [/Script/Engine.BlockingVolume]
      DefaultUpdateOverlapsMethodDuringLevelStreaming = NeverUpdate
      see: UpdateOverlapsMethodDuringLevelStreaming
    - ``enable_auto_lod_generation`` (bool):  [Read-Write] Whether this actor should be considered or not during HLOD generation.
    - ``enable_click_events`` (bool):  [Read-Write] Whether actor/component click events should be generated.
    - ``enable_motion_controls`` (bool):  [Read-Write] Whether or not to consider input from motion sources (tilt, acceleration, etc)
    - ``enable_mouse_over_events`` (bool):  [Read-Write] Whether actor/component mouse over events should be generated.
    - ``enable_streaming_source`` (bool):  [Read-Write] Whether the PlayerController should be used as a World Partiton streaming source.
    - ``enable_touch_events`` (bool):  [Read-Write] Whether actor/component touch events should be generated.
    - ``enable_touch_over_events`` (bool):  [Read-Write] Whether actor/component touch over events should be generated.
    - ``find_camera_component_when_view_target`` (bool):  [Read-Write] If true, this actor should search for an owned camera component to view through when used as a view target.
    - ``force_feedback_enabled`` (bool):  [Read-Write]
    - ``generate_overlap_events_during_level_streaming`` (bool):  [Read-Write] If true, this actor will generate overlap Begin/End events when spawned as part of level streaming, which includes initial level load.
      You might enable this is in the case where a streaming level loads around an actor and you want Begin/End overlap events to trigger.
      see: UpdateOverlapsMethodDuringLevelStreaming
    - ``hidden`` (bool):  [Read-Write] Allows us to only see this Actor in the Editor, and not in the actual game.
      see: SetActorHiddenInGame()
    - ``hit_result_trace_distance`` (float):  [Read-Write] Distance to trace when computing click events
    - ``hlod_layer`` (HLODLayer):  [Read-Write] The UHLODLayer in which this actor should be included.
    - ``ignores_origin_shifting`` (bool):  [Read-Write] Whether this actor should not be affected by world origin shifting.
    - ``initial_life_span`` (float):  [Read-Write] How long this Actor lives before dying, 0=forever. Note this is the INITIAL value and should not be modified once play has begun.
    - ``input_pitch_scale`` (float):  [Read-Write] Pitch input speed scaling
      deprecated: Use the Enhanced Input plugin Scalar Modifier instead. See UInputSettings::bEnableLegacyInputScales to enable legacy behavior
    - ``input_priority`` (int32):  [Read-Write] The priority of this input component when pushed in to the stack.
    - ``input_roll_scale`` (float):  [Read-Write] Roll input speed scaling
      deprecated: Use the Enhanced Input plugin Scalar Modifier instead. See UInputSettings::bEnableLegacyInputScales to enable legacy behavior
    - ``input_yaw_scale`` (float):  [Read-Write] Yaw input speed scaling
      deprecated: Use the Enhanced Input plugin Scalar Modifier instead. See UInputSettings::bEnableLegacyInputScales to enable legacy behavior
    - ``instigator`` (Pawn):  [Read-Write] Pawn responsible for damage and other gameplay events caused by this actor.
    - ``is_editor_only_actor`` (bool):  [Read-Write] Whether this actor is editor-only. Use with care, as if this actor is referenced by anything else that reference will be NULL in cooked builds
    - ``is_spatially_loaded`` (bool):  [Read-Write] Determine if this actor is spatially loaded when placed in a partitioned world.
           If true, this actor will be loaded when in the range of any streaming sources and if (1) in no data layers, or (2) one or more of its data layers are enabled.
           If false, this actor will be loaded if (1) in no data layers, or (2) one or more of its data layers are enabled.
    - ``layers`` (Array[Name]):  [Read-Write] Layers the actor belongs to.  This is outside of the editoronly data to allow hiding of LD-specified layers at runtime for profiling.
    - ``min_net_update_frequency`` (float):  [Read-Write] Used to determine what rate to throttle down to when replicated properties are changing infrequently
    - ``net_cull_distance_squared`` (float):  [Read-Write] Square of the max distance from the client's viewpoint that this actor is relevant and will be replicated.
    - ``net_dormancy`` (NetDormancy):  [Read-Write] Dormancy setting for actor to take itself off of the replication list without being destroyed on clients.
    - ``net_load_on_client`` (bool):  [Read-Write] This actor will be loaded on network clients during map load
    - ``net_priority`` (float):  [Read-Write] Priority for this actor when checking for replication in a low bandwidth or saturated situation, higher priority means it is more likely to replicate
    - ``net_update_frequency`` (float):  [Read-Write] How often (per second) this actor will be considered for replication, used to determine NetUpdateTime
    - ``net_use_owner_relevancy`` (bool):  [Read-Write] If actor has valid Owner, call Owner's IsNetRelevantFor and GetNetPriority
    - ``on_actor_begin_overlap`` (ActorBeginOverlapSignature):  [Read-Write] Called when another actor begins to overlap this actor, for example a player walking into a trigger.
      For events when objects have a blocking collision, for example a player hitting a wall, see 'Hit' events.
      note: Components on both this and the other Actor must have bGenerateOverlapEvents set to true to generate overlap events.
    - ``on_actor_end_overlap`` (ActorEndOverlapSignature):  [Read-Write] Called when another actor stops overlapping this actor.
      note: Components on both this and the other Actor must have bGenerateOverlapEvents set to true to generate overlap events.
    - ``on_actor_hit`` (ActorHitSignature):  [Read-Write] Called when this Actor hits (or is hit by) something solid. This could happen due to things like Character movement, using Set Location with 'sweep' enabled, or physics simulation.
      For events when objects overlap (e.g. walking into a trigger) see the 'Overlap' event.
      note: For collisions during physics simulation to generate hit events, 'Simulation Generates Hit Events' must be enabled.
    - ``on_begin_cursor_over`` (ActorBeginCursorOverSignature):  [Read-Write] Called when the mouse cursor is moved over this actor if mouse over events are enabled in the player controller.
    - ``on_clicked`` (ActorOnClickedSignature):  [Read-Write] Called when the left mouse button is clicked while the mouse is over this actor and click events are enabled in the player controller.
    - ``on_destroyed`` (ActorDestroyedSignature):  [Read-Write] Event triggered when the actor has been explicitly destroyed.
    - ``on_end_cursor_over`` (ActorEndCursorOverSignature):  [Read-Write] Called when the mouse cursor is moved off this actor if mouse over events are enabled in the player controller.
    - ``on_end_play`` (ActorEndPlaySignature):  [Read-Write] Event triggered when the actor is being deleted or removed from a level.
    - ``on_input_touch_begin`` (ActorOnInputTouchBeginSignature):  [Read-Write] Called when a touch input is received over this actor when touch events are enabled in the player controller.
    - ``on_input_touch_end`` (ActorOnInputTouchEndSignature):  [Read-Write] Called when a touch input is received over this component when touch events are enabled in the player controller.
    - ``on_input_touch_enter`` (ActorBeginTouchOverSignature):  [Read-Write] Called when a finger is moved over this actor when touch over events are enabled in the player controller.
    - ``on_input_touch_leave`` (ActorEndTouchOverSignature):  [Read-Write] Called when a finger is moved off this actor when touch over events are enabled in the player controller.
    - ``on_instigated_any_damage`` (InstigatedAnyDamageSignature):  [Read-Write] Called when the controller has instigated damage in any way
    - ``on_possessed_pawn_changed`` (OnPossessedPawnChanged):  [Read-Write] Called on both authorities and clients when the possessed pawn changes (either OldPawn or NewPawn might be nullptr)
    - ``on_released`` (ActorOnReleasedSignature):  [Read-Write] Called when the left mouse button is released while the mouse is over this actor and click events are enabled in the player controller.
    - ``on_take_any_damage`` (TakeAnyDamageSignature):  [Read-Write] Called when the actor is damaged in any way.
    - ``on_take_point_damage`` (TakePointDamageSignature):  [Read-Write] Called when the actor is damaged by point damage.
    - ``on_take_radial_damage`` (TakeRadialDamageSignature):  [Read-Write] Called when the actor is damaged by radial damage.
    - ``only_relevant_to_owner`` (bool):  [Read-Write] If true, this actor is only relevant to its owner. If this flag is changed during play, all non-owner channels would need to be explicitly closed.
    - ``optimize_bp_component_data`` (bool):  [Read-Write] Whether to cook additional data to speed up spawn events at runtime for any Blueprint classes based on this Actor. This option may slightly increase memory usage in a cooked build.
    - ``override_player_input_class`` (type(Class)):  [Read-Write] If set, then this UPlayerInput class will be used instead of the Input Settings' DefaultPlayerInputClass
    - ``pivot_offset`` (Vector):  [Read-Write] Local space pivot offset for the actor, only used in the editor
    - ``player_camera_manager`` (PlayerCameraManager):  [Read-Write] Camera manager associated with this Player Controller.
    - ``player_camera_manager_class`` (type(Class)):  [Read-Write] PlayerCamera class should be set for each game, otherwise Engine.PlayerCameraManager is used
    - ``player_is_waiting`` (bool):  [Read-Only] True if PlayerController is currently waiting for the match to start or to respawn. Only valid in Spectating state.
    - ``player_state`` (PlayerState):  [Read-Write] PlayerState containing replicated information about the player using this controller (only exists for players, not NPCs).
    - ``primary_actor_tick`` (ActorTickFunction):  [Read-Write] Primary Actor tick function, which calls TickActor().
      Tick functions can be configured to control whether ticking is enabled, at what time during a frame the update occurs, and to set up tick dependencies.
      see: https://docs.unrealengine.com/API/Runtime/Engine/Engine/FTickFunction
      see: AddTickPrerequisiteActor(), AddTickPrerequisiteComponent()
    - ``relevant_for_level_bounds`` (bool):  [Read-Write] If true, this actor's component's bounds will be included in the level's
      bounding box unless the Actor's class has overridden IsLevelBoundsRelevant
    - ``remote_role`` (NetRole):  [Read-Only] Describes how much control the remote machine has over the actor.
    - ``replay_rewindable`` (bool):  [Read-Write] If true, this actor will only be destroyed during scrubbing if the replay is set to a time before the actor existed.
      Otherwise, RewindForReplay will be called if we detect the actor needs to be reset.
      Note, this Actor must not be destroyed by gamecode, and RollbackViaDeletion may not be used.
    - ``replicate_movement`` (bool):  [Read-Write] If true, replicate movement/location related properties.
      Actor must also be set to replicate.
      see: SetReplicates()
      see: https://docs.unrealengine.com/InteractiveExperiences/Networking/Actors
    - ``replicate_using_registered_sub_object_list`` (bool):  [Read-Write] When true the replication system will only replicate the registered subobjects and the replicated actor components list
      When false the replication system will instead call the virtual ReplicateSubobjects() function where the subobjects and actor components need to be manually replicated.
    - ``replicated_movement`` (RepMovement):  [Read-Write] Used for replication of our RootComponent's position and velocity
    - ``replicates`` (bool):  [Read-Write] If true, this actor will replicate to remote machines
      see: SetReplicates()
    - ``role`` (NetRole):  [Read-Only] Describes how much control the local machine has over the actor.
    - ``root_component`` (SceneComponent):  [Read-Write] The component that defines the transform (location, rotation, scale) of this Actor in the world, all other components must be attached to this one somehow
    - ``runtime_grid`` (Name):  [Read-Write] Determine in which partition grid this actor will be placed in the partition (if the world is partitioned).
      If None, the decision will be left to the partition.
    - ``should_perform_full_tick_when_paused`` (bool):  [Read-Write] Whether we fully tick when the game is paused, if our tick function is allowed to do so. If false, we do a minimal update during the tick.
    - ``show_mouse_cursor`` (bool):  [Read-Write] Whether the mouse cursor should be displayed.
    - ``smooth_target_view_rotation_speed`` (float):  [Read-Write] Interp speed for blending remote view rotation for smoother client updates
    - ``spawn_collision_handling_method`` (SpawnActorCollisionHandlingMethod):  [Read-Write] Controls how to handle spawning this actor in a situation where it's colliding with something else. "Default" means AlwaysSpawn here.
    - ``sprite_scale`` (float):  [Read-Write] The scale to apply to any billboard components in editor builds (happens in any WITH_EDITOR build, including non-cooked games).
    - ``streaming_source_debug_color`` (Color):  [Read-Write] Color used for debugging.
    - ``streaming_source_priority`` (StreamingSourcePriority):  [Read-Write] PlayerController streaming source priority.
    - ``streaming_source_shapes`` (Array[StreamingSourceShape]):  [Read-Write] Optional aggregated shape list used to build a custom shape for the streaming source. When empty, fallbacks sphere shape with a radius equal to grid's loading range.
    - ``streaming_source_should_activate`` (bool):  [Read-Write] Whether the PlayerController streaming source should activate cells after loading.
    - ``streaming_source_should_block_on_slow_streaming`` (bool):  [Read-Write] Whether the PlayerController streaming source should block on slow streaming.
    - ``tags`` (Array[Name]):  [Read-Write] Array of tags that can be used for grouping and categorizing.
    - ``update_overlaps_method_during_level_streaming`` (ActorUpdateOverlapsMethod):  [Read-Write] Condition for calling UpdateOverlaps() to initialize overlap state when loaded in during level streaming.
      If set to 'UseConfigDefault', the default specified in ini (displayed in 'DefaultUpdateOverlapsMethodDuringLevelStreaming') will be used.
      If overlaps are not initialized, this actor and attached components will not have an initial state of what objects are touching it,
      and overlap events may only come in once one of those objects update overlaps themselves (for example when moving).
      However if an object touching it *does* initialize state, both objects will know about their touching state with each other.
      This can be a potentially large performance savings during level loading and streaming, and is safe if the object and others initially
      overlapping it do not need the overlap state because they will not trigger overlap notifications.
      
      Note that if 'bGenerateOverlapEventsDuringLevelStreaming' is true, overlaps are always updated in this case, but that flag
      determines whether the Begin/End overlap events are triggered.
      see: bGenerateOverlapEventsDuringLevelStreaming, DefaultUpdateOverlapsMethodDuringLevelStreaming, GetUpdateOverlapsMethodDuringLevelStreaming()
    """
    def show_dialogue(self, runner: DialogueRunnerComponent) -> None:
        r"""
        x.show_dialogue(runner) -> None
        Show Dialogue
        
        Args:
            runner (DialogueRunnerComponent):
        """
        ...
    def hide_dialogue(self) -> None:
        r"""
        x.hide_dialogue() -> None
        Hide Dialogue
        """
        ...

class NarrativeSaveGame(SaveGame):
    r"""
    SaveGame object used by NarrativeStateSubsystem to persist narrative state.
    Not intended for direct use — call SaveState/LoadState on the subsystem instead.
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeSaveGame.h
    
    """
    ...

class DialogueRunnerComponent(ActorComponent):
    r"""
    Dialogue runner
    
    Built-in tag keys processed by the runner:
      require      — condition expression; line/choice/page skipped if false
      set          — "VarName=Value"; always writes to NarrativeStateSubsystem
      setdefault   — "VarName=Value"; writes only if variable not yet set
      goto         — on choices: "PageId"; navigates to target page
      event        — "EventName"; broadcasts via NarrativeEventSubsystem
      addtag       — "GameplayTag"; adds a gameplay tag to state
      removetag    — "GameplayTag"; removes a gameplay tag from state
      QuestStart   — "QuestId"; starts a quest via NarrativeQuestSubsystem
      QuestComplete, QuestFail, QuestAbandon — same pattern
      AllowInput   — on page tags: prevents input lock when conversation starts
                      (player retains movement/interaction while dialogue runs)
    
    Any other tag key is broadcast via OnTag for custom Blueprint handling.
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: DialogueRunnerComponent.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``asset_user_data`` (Array[AssetUserData]):  [Read-Write] Array of user data stored with the component
    - ``auto_activate`` (bool):  [Read-Write] Whether the component is activated at creation or must be explicitly activated.
    - ``auto_start_on_begin_play`` (bool):  [Read-Write] When enabled, the conversation starts automatically when the game begins.
    - ``can_ever_affect_navigation`` (bool):  [Read-Write] Whether this component can potentially influence navigation
    - ``component_tags`` (Array[Name]):  [Read-Write] Array of tags that can be used for grouping and categorizing. Can also be accessed from scripting.
    - ``conversation`` (ConversationAsset):  [Read-Write] Assign a Conversation Asset to run. Can also be set at runtime via StartConversationWithAsset().
    - ``dialogue_style_override`` (DialogueStyle):  [Read-Write] Overrides the project-wide dialogue style for this runner only. Leave unset to use the project setting.
    - ``editable_when_inherited`` (bool):  [Read-Write] True if this component can be modified when it was inherited from a parent actor class
    - ``is_editor_only`` (bool):  [Read-Write] If true, the component will be excluded from non-editor builds
    - ``on_choices`` (NB_OnChoices):  [Read-Write] Fires when the runner reaches a choice branch.
    - ``on_cinematic`` (NB_OnCinematic):  [Read-Write] Fires when a new page starts and has cinematic data (camera, visibility, shake).
      NarrativeCinematicsComponent binds to this automatically. You can also bind
      from Blueprint for custom handling.
    - ``on_component_activated`` (ActorComponentActivatedSignature):  [Read-Write] Called when the component has been activated, with parameter indicating if it was from a reset
    - ``on_component_deactivated`` (ActorComponentDeactivateSignature):  [Read-Write] Called when the component has been deactivated
    - ``on_conversation_finished`` (NB_OnConversationFinished):  [Read-Write]
    - ``on_conversation_started`` (NB_OnConversationStarted):  [Read-Write]
    - ``on_line`` (NB_OnLine):  [Read-Write] Fires for each dialogue line. Bind in Blueprint to drive your UI.
    - ``on_tag`` (NB_OnTag):  [Read-Write] Fires for every tag key/value pair on pages, lines, and choices.
      Use this in Blueprint to respond to custom tags (camera cuts, animations, audio, etc.).
      Tags with key "event" are also automatically forwarded to NarrativeEventSubsystem.
    - ``primary_component_tick`` (ActorComponentTickFunction):  [Read-Write] Main tick function for the Component
    - ``replicate_using_registered_sub_object_list`` (bool):  [Read-Write] When true the replication system will only replicate the registered subobjects list
      When false the replication system will instead call the virtual ReplicateSubObjects() function where the subobjects need to be manually replicated.
    - ``replicates`` (bool):  [Read-Write] Is this component currently replicating? Should the network code consider it for replication? Owning Actor must be replicating first!
    """
    @property
    def conversation(self) -> ConversationAsset:
        r"""
        (ConversationAsset):  [Read-Write] Assign a Conversation Asset to run. Can also be set at runtime via StartConversationWithAsset().
        """
        ...
    @conversation.setter
    def conversation(self, value: ConversationAsset) -> None:
        ...
    @property
    def auto_start_on_begin_play(self) -> bool:
        r"""
        (bool):  [Read-Write] When enabled, the conversation starts automatically when the game begins.
        """
        ...
    @auto_start_on_begin_play.setter
    def auto_start_on_begin_play(self, value: bool) -> None:
        ...
    @property
    def dialogue_style_override(self) -> DialogueStyle:
        r"""
        (DialogueStyle):  [Read-Write] Overrides the project-wide dialogue style for this runner only. Leave unset to use the project setting.
        """
        ...
    @dialogue_style_override.setter
    def dialogue_style_override(self, value: DialogueStyle) -> None:
        ...
    @property
    def on_line(self) -> NB_OnLine:
        r"""
        (NB_OnLine):  [Read-Write] Fires for each dialogue line. Bind in Blueprint to drive your UI.
        """
        ...
    @on_line.setter
    def on_line(self, value: NB_OnLine) -> None:
        ...
    @property
    def on_choices(self) -> NB_OnChoices:
        r"""
        (NB_OnChoices):  [Read-Write] Fires when the runner reaches a choice branch.
        """
        ...
    @on_choices.setter
    def on_choices(self, value: NB_OnChoices) -> None:
        ...
    @property
    def on_tag(self) -> NB_OnTag:
        r"""
        (NB_OnTag):  [Read-Write] Fires for every tag key/value pair on pages, lines, and choices.
        Use this in Blueprint to respond to custom tags (camera cuts, animations, audio, etc.).
        Tags with key "event" are also automatically forwarded to NarrativeEventSubsystem.
        """
        ...
    @on_tag.setter
    def on_tag(self, value: NB_OnTag) -> None:
        ...
    @property
    def on_cinematic(self) -> NB_OnCinematic:
        r"""
        (NB_OnCinematic):  [Read-Write] Fires when a new page starts and has cinematic data (camera, visibility, shake).
        NarrativeCinematicsComponent binds to this automatically. You can also bind
        from Blueprint for custom handling.
        """
        ...
    @on_cinematic.setter
    def on_cinematic(self, value: NB_OnCinematic) -> None:
        ...
    @property
    def on_conversation_started(self) -> NB_OnConversationStarted:
        r"""
        (NB_OnConversationStarted):  [Read-Write]
        """
        ...
    @on_conversation_started.setter
    def on_conversation_started(self, value: NB_OnConversationStarted) -> None:
        ...
    @property
    def on_conversation_finished(self) -> NB_OnConversationFinished:
        r"""
        (NB_OnConversationFinished):  [Read-Write]
        """
        ...
    @on_conversation_finished.setter
    def on_conversation_finished(self, value: NB_OnConversationFinished) -> None:
        ...
    def start_conversation_with_asset(self, new_conversation: ConversationAsset, page_id: Name = "None") -> None:
        r"""
        x.start_conversation_with_asset(new_conversation, page_id="None") -> None
        Swap to a new conversation asset and start it immediately.
        Preferred entry point for triggers and interaction components.
        
        Args:
            new_conversation (ConversationAsset): 
            page_id (Name):
        """
        ...
    def start_conversation(self, page_id: Name = "None") -> None:
        r"""
        x.start_conversation(page_id="None") -> None
        Start the assigned Conversation asset from its default start page, or a specific PageId.
        
        Args:
            page_id (Name):
        """
        ...
    @classmethod
    def resolve_portrait_for_line(cls, line: NB_DialogueLine) -> Texture2D:
        r"""
        X.resolve_portrait_for_line(line) -> Texture2D
        Portrait texture for this line: expression variant, then speaker default, then none.
        
        Args:
            line (NB_DialogueLine): 
        
        Returns:
            Texture2D:
        """
        ...
    def release_advance(self) -> None:
        r"""
        x.release_advance() -> None
        Release Advance
        """
        ...
    def is_held(self) -> bool:
        r"""
        x.is_held() -> bool
        Is Held
        
        Returns:
            bool:
        """
        ...
    def is_conversation_active(self) -> bool:
        r"""
        x.is_conversation_active() -> bool
        Returns true while a conversation is actively running.
        
        Returns:
            bool:
        """
        ...
    def hold_advance(self) -> None:
        r"""
        x.hold_advance() -> None
        Pause progress (Advance/Choose-goto) until ReleaseAdvance is called the same number of times.
        Used by `do` tags: the dialogue waits for the scripted stage directions to finish.
        """
        ...
    def choose(self, index: int) -> None:
        r"""
        x.choose(index) -> None
        Choose a branch by 0-based index when the runner is waiting at a choice prompt.
        
        Args:
            index (int32):
        """
        ...
    def advance(self) -> None:
        r"""
        x.advance() -> None
        Advance to the next line. Ends the conversation if no lines and no choices remain.
        """
        ...

class NarrativeShotCamera(Actor):
    r"""
    An authored camera angle for level storytelling. Place one per room / beat, aim it like any camera,
    then either
      - pair it with a Narrative Shot Volume (the view eases to this camera while the player is inside), or
      - call PlayGlance from anything (an event, a dialogue beat, a trigger) to cut to it for a few
        seconds -- "look at the door the guard is about to come through" -- and hand the view back.
    
    The camera can keep watching the player (or a point of interest) from its fixed position, frame a
    point between the two, and push in slowly for tension. Movement stays camera-relative: the player's
    control yaw is set to the shot's authored yaw when it takes over, so W always means "away from camera".
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeShotCamera.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``actor_guid`` (Guid):  [Read-Write] The GUID for this actor.
      
      Note: Don't use VisibleAnywhere here to avoid getting the CPF_Edit flag and get this property reset when resetting to defaults.
            See FActorDetails::AddActorCategory and EditorUtilities::CopySingleProperty for details.
    - ``aim_offset`` (Vector):  [Read-Write] Added to the target's location when aiming (to look at the chest rather than the feet).
    - ``align_movement`` (bool):  [Read-Write] Make the player's controls camera-relative to this shot (control yaw = the shot's authored yaw).
    - ``allow_tick_before_begin_play`` (bool):  [Read-Write] Whether we allow this Actor to tick before it receives the BeginPlay event.
      Normally we don't tick actors until after BeginPlay; this setting allows this behavior to be overridden.
      This Actor must be able to tick for this setting to be relevant.
    - ``always_relevant`` (bool):  [Read-Write] Always relevant for network (overrides bOnlyRelevantToOwner).
    - ``async_physics_tick_enabled`` (bool):  [Read-Write] Whether to use use the async physics tick with this actor.
    - ``auto_destroy_when_finished`` (bool):  [Read-Write] If true then destroy self when "finished", meaning all relevant components report that they are done and no timelines or timers are in flight.
    - ``auto_receive_input`` (AutoReceiveInput):  [Read-Write] Automatically registers this actor to receive input from a player.
    - ``blend_exponent`` (float):  [Read-Write]
    - ``blend_function`` (NarrativeInspectBlend):  [Read-Write]
    - ``blend_in_seconds`` (float):  [Read-Write] Seconds to blend into this shot. 0 = hard cut.
    - ``blend_out_seconds`` (float):  [Read-Write] Seconds to blend back to the player's own camera when the last shot ends.
    - ``block_input`` (bool):  [Read-Write] If true, all input on the stack below this actor will not be considered
    - ``call_pre_replication`` (bool):  [Read-Write]
    - ``call_pre_replication_for_replay`` (bool):  [Read-Write]
    - ``camera`` (CameraComponent):  [Read-Only]
    - ``can_be_damaged`` (bool):  [Read-Write] Whether this actor can take damage. Must be true for damage events (e.g. ReceiveDamage()) to be called.
      see: https://www.unrealengine.com/blog/damage-in-ue4
      see: TakeDamage(), ReceiveDamage()
    - ``can_be_in_cluster`` (bool):  [Read-Write] If true, this actor can be put inside of a GC Cluster to improve Garbage Collection performance
    - ``content_bundle_guid`` (Guid):  [Read-Write] The GUID for this actor's content bundle.
    - ``custom_time_dilation`` (float):  [Read-Write] Allow each actor to run at a different time speed. The DeltaTime for a frame is multiplied by the global TimeDilation (in WorldSettings) and this CustomTimeDilation for this actor's tick.
    - ``data_layer_assets`` (Array[DataLayerAsset]):  [Read-Write]
    - ``data_layers`` (Array[ActorDataLayer]):  [Read-Only] DataLayers the actor belongs to.
    - ``default_update_overlaps_method_during_level_streaming`` (ActorUpdateOverlapsMethod):  [Read-Only] Default value taken from config file for this class when 'UseConfigDefault' is chosen for
      'UpdateOverlapsMethodDuringLevelStreaming'. This allows a default to be chosen per class in the matching config.
      For example, for Actor it could be specified in DefaultEngine.ini as:
      
      [/Script/Engine.Actor]
      DefaultUpdateOverlapsMethodDuringLevelStreaming = OnlyUpdateMovable
      
      Another subclass could set their default to something different, such as:
      
      [/Script/Engine.BlockingVolume]
      DefaultUpdateOverlapsMethodDuringLevelStreaming = NeverUpdate
      see: UpdateOverlapsMethodDuringLevelStreaming
    - ``enable_auto_lod_generation`` (bool):  [Read-Write] Whether this actor should be considered or not during HLOD generation.
    - ``find_camera_component_when_view_target`` (bool):  [Read-Write] If true, this actor should search for an owned camera component to view through when used as a view target.
    - ``focus_actor`` (Actor):  [Read-Write] Optional point of interest (the door, the window, the guard...). With FocusWeight above 0 the camera frames it.
    - ``focus_weight`` (float):  [Read-Write] 0 = frame only the player, 1 = frame only the focus actor, in between = a point on the line between them.
    - ``generate_overlap_events_during_level_streaming`` (bool):  [Read-Write] If true, this actor will generate overlap Begin/End events when spawned as part of level streaming, which includes initial level load.
      You might enable this is in the case where a streaming level loads around an actor and you want Begin/End overlap events to trigger.
      see: UpdateOverlapsMethodDuringLevelStreaming
    - ``hidden`` (bool):  [Read-Write] Allows us to only see this Actor in the Editor, and not in the actual game.
      see: SetActorHiddenInGame()
    - ``hlod_layer`` (HLODLayer):  [Read-Write] The UHLODLayer in which this actor should be included.
    - ``ignores_origin_shifting`` (bool):  [Read-Write] Whether this actor should not be affected by world origin shifting.
    - ``initial_life_span`` (float):  [Read-Write] How long this Actor lives before dying, 0=forever. Note this is the INITIAL value and should not be modified once play has begun.
    - ``input_priority`` (int32):  [Read-Write] The priority of this input component when pushed in to the stack.
    - ``instigator`` (Pawn):  [Read-Write] Pawn responsible for damage and other gameplay events caused by this actor.
    - ``is_editor_only_actor`` (bool):  [Read-Write] Whether this actor is editor-only. Use with care, as if this actor is referenced by anything else that reference will be NULL in cooked builds
    - ``is_spatially_loaded`` (bool):  [Read-Write] Determine if this actor is spatially loaded when placed in a partitioned world.
           If true, this actor will be loaded when in the range of any streaming sources and if (1) in no data layers, or (2) one or more of its data layers are enabled.
           If false, this actor will be loaded if (1) in no data layers, or (2) one or more of its data layers are enabled.
    - ``layers`` (Array[Name]):  [Read-Write] Layers the actor belongs to.  This is outside of the editoronly data to allow hiding of LD-specified layers at runtime for profiling.
    - ``max_track_pitch`` (float):  [Read-Write]
    - ``max_track_yaw`` (float):  [Read-Write] The tracking never turns further than this away from the authored aim (degrees).
    - ``min_net_update_frequency`` (float):  [Read-Write] Used to determine what rate to throttle down to when replicated properties are changing infrequently
    - ``net_cull_distance_squared`` (float):  [Read-Write] Square of the max distance from the client's viewpoint that this actor is relevant and will be replicated.
    - ``net_dormancy`` (NetDormancy):  [Read-Write] Dormancy setting for actor to take itself off of the replication list without being destroyed on clients.
    - ``net_load_on_client`` (bool):  [Read-Write] This actor will be loaded on network clients during map load
    - ``net_priority`` (float):  [Read-Write] Priority for this actor when checking for replication in a low bandwidth or saturated situation, higher priority means it is more likely to replicate
    - ``net_update_frequency`` (float):  [Read-Write] How often (per second) this actor will be considered for replication, used to determine NetUpdateTime
    - ``net_use_owner_relevancy`` (bool):  [Read-Write] If actor has valid Owner, call Owner's IsNetRelevantFor and GetNetPriority
    - ``on_actor_begin_overlap`` (ActorBeginOverlapSignature):  [Read-Write] Called when another actor begins to overlap this actor, for example a player walking into a trigger.
      For events when objects have a blocking collision, for example a player hitting a wall, see 'Hit' events.
      note: Components on both this and the other Actor must have bGenerateOverlapEvents set to true to generate overlap events.
    - ``on_actor_end_overlap`` (ActorEndOverlapSignature):  [Read-Write] Called when another actor stops overlapping this actor.
      note: Components on both this and the other Actor must have bGenerateOverlapEvents set to true to generate overlap events.
    - ``on_actor_hit`` (ActorHitSignature):  [Read-Write] Called when this Actor hits (or is hit by) something solid. This could happen due to things like Character movement, using Set Location with 'sweep' enabled, or physics simulation.
      For events when objects overlap (e.g. walking into a trigger) see the 'Overlap' event.
      note: For collisions during physics simulation to generate hit events, 'Simulation Generates Hit Events' must be enabled.
    - ``on_begin_cursor_over`` (ActorBeginCursorOverSignature):  [Read-Write] Called when the mouse cursor is moved over this actor if mouse over events are enabled in the player controller.
    - ``on_clicked`` (ActorOnClickedSignature):  [Read-Write] Called when the left mouse button is clicked while the mouse is over this actor and click events are enabled in the player controller.
    - ``on_destroyed`` (ActorDestroyedSignature):  [Read-Write] Event triggered when the actor has been explicitly destroyed.
    - ``on_end_cursor_over`` (ActorEndCursorOverSignature):  [Read-Write] Called when the mouse cursor is moved off this actor if mouse over events are enabled in the player controller.
    - ``on_end_play`` (ActorEndPlaySignature):  [Read-Write] Event triggered when the actor is being deleted or removed from a level.
    - ``on_input_touch_begin`` (ActorOnInputTouchBeginSignature):  [Read-Write] Called when a touch input is received over this actor when touch events are enabled in the player controller.
    - ``on_input_touch_end`` (ActorOnInputTouchEndSignature):  [Read-Write] Called when a touch input is received over this component when touch events are enabled in the player controller.
    - ``on_input_touch_enter`` (ActorBeginTouchOverSignature):  [Read-Write] Called when a finger is moved over this actor when touch over events are enabled in the player controller.
    - ``on_input_touch_leave`` (ActorEndTouchOverSignature):  [Read-Write] Called when a finger is moved off this actor when touch over events are enabled in the player controller.
    - ``on_released`` (ActorOnReleasedSignature):  [Read-Write] Called when the left mouse button is released while the mouse is over this actor and click events are enabled in the player controller.
    - ``on_take_any_damage`` (TakeAnyDamageSignature):  [Read-Write] Called when the actor is damaged in any way.
    - ``on_take_point_damage`` (TakePointDamageSignature):  [Read-Write] Called when the actor is damaged by point damage.
    - ``on_take_radial_damage`` (TakeRadialDamageSignature):  [Read-Write] Called when the actor is damaged by radial damage.
    - ``only_relevant_to_owner`` (bool):  [Read-Write] If true, this actor is only relevant to its owner. If this flag is changed during play, all non-owner channels would need to be explicitly closed.
    - ``optimize_bp_component_data`` (bool):  [Read-Write] Whether to cook additional data to speed up spawn events at runtime for any Blueprint classes based on this Actor. This option may slightly increase memory usage in a cooked build.
    - ``pivot_offset`` (Vector):  [Read-Write] Local space pivot offset for the actor, only used in the editor
    - ``primary_actor_tick`` (ActorTickFunction):  [Read-Write] Primary Actor tick function, which calls TickActor().
      Tick functions can be configured to control whether ticking is enabled, at what time during a frame the update occurs, and to set up tick dependencies.
      see: https://docs.unrealengine.com/API/Runtime/Engine/Engine/FTickFunction
      see: AddTickPrerequisiteActor(), AddTickPrerequisiteComponent()
    - ``push_in_cm`` (float):  [Read-Write] Slow dolly toward the aim point over PushInSeconds, in cm (0 = none).
    - ``push_in_seconds`` (float):  [Read-Write]
    - ``relevant_for_level_bounds`` (bool):  [Read-Write] If true, this actor's component's bounds will be included in the level's
      bounding box unless the Actor's class has overridden IsLevelBoundsRelevant
    - ``remote_role`` (NetRole):  [Read-Only] Describes how much control the remote machine has over the actor.
    - ``replay_rewindable`` (bool):  [Read-Write] If true, this actor will only be destroyed during scrubbing if the replay is set to a time before the actor existed.
      Otherwise, RewindForReplay will be called if we detect the actor needs to be reset.
      Note, this Actor must not be destroyed by gamecode, and RollbackViaDeletion may not be used.
    - ``replicate_movement`` (bool):  [Read-Write] If true, replicate movement/location related properties.
      Actor must also be set to replicate.
      see: SetReplicates()
      see: https://docs.unrealengine.com/InteractiveExperiences/Networking/Actors
    - ``replicate_using_registered_sub_object_list`` (bool):  [Read-Write] When true the replication system will only replicate the registered subobjects and the replicated actor components list
      When false the replication system will instead call the virtual ReplicateSubobjects() function where the subobjects and actor components need to be manually replicated.
    - ``replicated_movement`` (RepMovement):  [Read-Write] Used for replication of our RootComponent's position and velocity
    - ``replicates`` (bool):  [Read-Write] If true, this actor will replicate to remote machines
      see: SetReplicates()
    - ``role`` (NetRole):  [Read-Only] Describes how much control the local machine has over the actor.
    - ``root_component`` (SceneComponent):  [Read-Write] The component that defines the transform (location, rotation, scale) of this Actor in the world, all other components must be attached to this one somehow
    - ``runtime_grid`` (Name):  [Read-Write] Determine in which partition grid this actor will be placed in the partition (if the world is partitioned).
      If None, the decision will be left to the partition.
    - ``scene_root`` (SceneComponent):  [Read-Only]
    - ``shot_id`` (Name):  [Read-Write]
    - ``spawn_collision_handling_method`` (SpawnActorCollisionHandlingMethod):  [Read-Write] Controls how to handle spawning this actor in a situation where it's colliding with something else. "Default" means AlwaysSpawn here.
    - ``sprite_scale`` (float):  [Read-Write] The scale to apply to any billboard components in editor builds (happens in any WITH_EDITOR build, including non-cooked games).
    - ``tags`` (Array[Name]):  [Read-Write] Array of tags that can be used for grouping and categorizing.
    - ``track_player`` (bool):  [Read-Write] Keep turning to follow the player from the fixed camera position.
    - ``track_smoothing`` (float):  [Read-Write] Higher = the camera follows more tightly; lower = a lazier, more filmic pan.
    - ``update_overlaps_method_during_level_streaming`` (ActorUpdateOverlapsMethod):  [Read-Write] Condition for calling UpdateOverlaps() to initialize overlap state when loaded in during level streaming.
      If set to 'UseConfigDefault', the default specified in ini (displayed in 'DefaultUpdateOverlapsMethodDuringLevelStreaming') will be used.
      If overlaps are not initialized, this actor and attached components will not have an initial state of what objects are touching it,
      and overlap events may only come in once one of those objects update overlaps themselves (for example when moving).
      However if an object touching it *does* initialize state, both objects will know about their touching state with each other.
      This can be a potentially large performance savings during level loading and streaming, and is safe if the object and others initially
      overlapping it do not need the overlap state because they will not trigger overlap notifications.
      
      Note that if 'bGenerateOverlapEventsDuringLevelStreaming' is true, overlaps are always updated in this case, but that flag
      determines whether the Begin/End overlap events are triggered.
      see: bGenerateOverlapEventsDuringLevelStreaming, DefaultUpdateOverlapsMethodDuringLevelStreaming, GetUpdateOverlapsMethodDuringLevelStreaming()
    - ``zoom_seconds`` (float):  [Read-Write]
    - ``zoom_to_fov`` (float):  [Read-Write] Slowly zoom to this field of view over ZoomSeconds (0 = off).
    """
    @property
    def shot_id(self) -> Name:
        r"""
        (Name):  [Read-Write]
        """
        ...
    @shot_id.setter
    def shot_id(self, value: Name) -> None:
        ...
    @property
    def blend_in_seconds(self) -> float:
        r"""
        (float):  [Read-Write] Seconds to blend into this shot. 0 = hard cut.
        """
        ...
    @blend_in_seconds.setter
    def blend_in_seconds(self, value: float) -> None:
        ...
    @property
    def blend_out_seconds(self) -> float:
        r"""
        (float):  [Read-Write] Seconds to blend back to the player's own camera when the last shot ends.
        """
        ...
    @blend_out_seconds.setter
    def blend_out_seconds(self, value: float) -> None:
        ...
    @property
    def blend_function(self) -> NarrativeInspectBlend:
        r"""
        (NarrativeInspectBlend):  [Read-Write]
        """
        ...
    @blend_function.setter
    def blend_function(self, value: NarrativeInspectBlend) -> None:
        ...
    @property
    def blend_exponent(self) -> float:
        r"""
        (float):  [Read-Write]
        """
        ...
    @blend_exponent.setter
    def blend_exponent(self, value: float) -> None:
        ...
    @property
    def track_player(self) -> bool:
        r"""
        (bool):  [Read-Write] Keep turning to follow the player from the fixed camera position.
        """
        ...
    @track_player.setter
    def track_player(self, value: bool) -> None:
        ...
    @property
    def focus_actor(self) -> Actor:
        r"""
        (Actor):  [Read-Write] Optional point of interest (the door, the window, the guard...). With FocusWeight above 0 the camera frames it.
        """
        ...
    @focus_actor.setter
    def focus_actor(self, value: Actor) -> None:
        ...
    @property
    def focus_weight(self) -> float:
        r"""
        (float):  [Read-Write] 0 = frame only the player, 1 = frame only the focus actor, in between = a point on the line between them.
        """
        ...
    @focus_weight.setter
    def focus_weight(self, value: float) -> None:
        ...
    @property
    def aim_offset(self) -> Vector:
        r"""
        (Vector):  [Read-Write] Added to the target's location when aiming (to look at the chest rather than the feet).
        """
        ...
    @aim_offset.setter
    def aim_offset(self, value: Vector) -> None:
        ...
    @property
    def track_smoothing(self) -> float:
        r"""
        (float):  [Read-Write] Higher = the camera follows more tightly; lower = a lazier, more filmic pan.
        """
        ...
    @track_smoothing.setter
    def track_smoothing(self, value: float) -> None:
        ...
    @property
    def max_track_yaw(self) -> float:
        r"""
        (float):  [Read-Write] The tracking never turns further than this away from the authored aim (degrees).
        """
        ...
    @max_track_yaw.setter
    def max_track_yaw(self, value: float) -> None:
        ...
    @property
    def max_track_pitch(self) -> float:
        r"""
        (float):  [Read-Write]
        """
        ...
    @max_track_pitch.setter
    def max_track_pitch(self, value: float) -> None:
        ...
    @property
    def push_in_cm(self) -> float:
        r"""
        (float):  [Read-Write] Slow dolly toward the aim point over PushInSeconds, in cm (0 = none).
        """
        ...
    @push_in_cm.setter
    def push_in_cm(self, value: float) -> None:
        ...
    @property
    def push_in_seconds(self) -> float:
        r"""
        (float):  [Read-Write]
        """
        ...
    @push_in_seconds.setter
    def push_in_seconds(self, value: float) -> None:
        ...
    @property
    def zoom_to_fov(self) -> float:
        r"""
        (float):  [Read-Write] Slowly zoom to this field of view over ZoomSeconds (0 = off).
        """
        ...
    @zoom_to_fov.setter
    def zoom_to_fov(self, value: float) -> None:
        ...
    @property
    def zoom_seconds(self) -> float:
        r"""
        (float):  [Read-Write]
        """
        ...
    @zoom_seconds.setter
    def zoom_seconds(self, value: float) -> None:
        ...
    @property
    def align_movement(self) -> bool:
        r"""
        (bool):  [Read-Write] Make the player's controls camera-relative to this shot (control yaw = the shot's authored yaw).
        """
        ...
    @align_movement.setter
    def align_movement(self, value: bool) -> None:
        ...
    @property
    def scene_root(self) -> SceneComponent:
        r"""
        (SceneComponent):  [Read-Only]
        """
        ...
    @property
    def camera(self) -> CameraComponent:
        r"""
        (CameraComponent):  [Read-Only]
        """
        ...
    def play_glance(self, seconds: float = 3.000000, lock_player_input: bool = True) -> None:
        r"""
        x.play_glance(seconds=3.000000, lock_player_input=True) -> None
        Cut to this shot for a few seconds (e.g. to show where a sound came from), then return to whatever was showing.
        
        Args:
            seconds (float): 
            lock_player_input (bool):
        """
        ...
    def is_active_shot(self) -> bool:
        r"""
        x.is_active_shot() -> bool
        Is Active Shot
        
        Returns:
            bool:
        """
        ...

class NarrativeInspectCamera(Actor):
    r"""
    A fixed "look closer" camera. Call EnterInspect from anything (an interact prompt, a trigger volume,
    a dialogue event, Sequencer) and the player's view blends smoothly into this camera; the player's
    movement is locked, they can optionally look around within a small cone, and pressing the exit key
    (E / Escape / gamepad B by default) blends the view back to the player.
    
     - Place the actor in the level, position/aim it like any camera (the details panel exposes the
       Camera component: field of view, depth of field and other post-process settings).
     - Tune BlendInSeconds / BlendOutSeconds / BlendFunction for the transition.
     - Optional narrative gate and flags use the same UNarrativeStateSubsystem bool store as quest items.
    
    Games that already route "E" through their own interaction code should call
    UNarrativeInspectSubsystem::RequestExit at the top of that handler so the same key steps back out.
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeInspectCamera.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``actor_guid`` (Guid):  [Read-Write] The GUID for this actor.
      
      Note: Don't use VisibleAnywhere here to avoid getting the CPF_Edit flag and get this property reset when resetting to defaults.
            See FActorDetails::AddActorCategory and EditorUtilities::CopySingleProperty for details.
    - ``allow_look_around`` (bool):  [Read-Write] Let the player nudge the view with the mouse / right stick, within the limits below.
    - ``allow_tick_before_begin_play`` (bool):  [Read-Write] Whether we allow this Actor to tick before it receives the BeginPlay event.
      Normally we don't tick actors until after BeginPlay; this setting allows this behavior to be overridden.
      This Actor must be able to tick for this setting to be relevant.
    - ``always_relevant`` (bool):  [Read-Write] Always relevant for network (overrides bOnlyRelevantToOwner).
    - ``ambient_fade_in_seconds`` (float):  [Read-Write]
    - ``ambient_fade_out_seconds`` (float):  [Read-Write]
    - ``ambient_loop`` (SoundBase):  [Read-Write] Looping bed that fades in while this view is active (a river, wind, a crowd...).
    - ``ambient_low_pass_hz`` (float):  [Read-Write] Low-pass cutoff (Hz) that muffles the loop so it reads as distant, e.g. a river heard through a wall. 0 = off.
    - ``ambient_volume`` (float):  [Read-Write]
    - ``async_physics_tick_enabled`` (bool):  [Read-Write] Whether to use use the async physics tick with this actor.
    - ``auto_destroy_when_finished`` (bool):  [Read-Write] If true then destroy self when "finished", meaning all relevant components report that they are done and no timelines or timers are in flight.
    - ``auto_receive_input`` (AutoReceiveInput):  [Read-Write] Automatically registers this actor to receive input from a player.
    - ``blend_exponent`` (float):  [Read-Write] Curve steepness for the ease functions (2-3 feels natural; ignored for Linear).
    - ``blend_function`` (NarrativeInspectBlend):  [Read-Write]
    - ``blend_in_seconds`` (float):  [Read-Write] Seconds to blend from the player's camera into this one.
    - ``blend_out_seconds`` (float):  [Read-Write] Seconds to blend back to the player's camera.
    - ``block_input`` (bool):  [Read-Write] If true, all input on the stack below this actor will not be considered
    - ``blocked_message`` (Text):  [Read-Write] Shown by callers (see CanEnter) when the gate fails.
    - ``call_pre_replication`` (bool):  [Read-Write]
    - ``call_pre_replication_for_replay`` (bool):  [Read-Write]
    - ``camera`` (CameraComponent):  [Read-Only]
    - ``can_be_damaged`` (bool):  [Read-Write] Whether this actor can take damage. Must be true for damage events (e.g. ReceiveDamage()) to be called.
      see: https://www.unrealengine.com/blog/damage-in-ue4
      see: TakeDamage(), ReceiveDamage()
    - ``can_be_in_cluster`` (bool):  [Read-Write] If true, this actor can be put inside of a GC Cluster to improve Garbage Collection performance
    - ``content_bundle_guid`` (Guid):  [Read-Write] The GUID for this actor's content bundle.
    - ``custom_time_dilation`` (float):  [Read-Write] Allow each actor to run at a different time speed. The DeltaTime for a frame is multiplied by the global TimeDilation (in WorldSettings) and this CustomTimeDilation for this actor's tick.
    - ``data_layer_assets`` (Array[DataLayerAsset]):  [Read-Write]
    - ``data_layers`` (Array[ActorDataLayer]):  [Read-Only] DataLayers the actor belongs to.
    - ``default_update_overlaps_method_during_level_streaming`` (ActorUpdateOverlapsMethod):  [Read-Only] Default value taken from config file for this class when 'UseConfigDefault' is chosen for
      'UpdateOverlapsMethodDuringLevelStreaming'. This allows a default to be chosen per class in the matching config.
      For example, for Actor it could be specified in DefaultEngine.ini as:
      
      [/Script/Engine.Actor]
      DefaultUpdateOverlapsMethodDuringLevelStreaming = OnlyUpdateMovable
      
      Another subclass could set their default to something different, such as:
      
      [/Script/Engine.BlockingVolume]
      DefaultUpdateOverlapsMethodDuringLevelStreaming = NeverUpdate
      see: UpdateOverlapsMethodDuringLevelStreaming
    - ``enable_auto_lod_generation`` (bool):  [Read-Write] Whether this actor should be considered or not during HLOD generation.
    - ``exit_arm_delay`` (float):  [Read-Write] Ignore exit presses for this long after entering, so the key that opened the view can't also close it.
    - ``exit_hint`` (Text):  [Read-Write]
    - ``exit_keys`` (Array[Key]):  [Read-Write] Keys that step back out of the inspect view.
    - ``find_camera_component_when_view_target`` (bool):  [Read-Write] If true, this actor should search for an owned camera component to view through when used as a view target.
    - ``generate_overlap_events_during_level_streaming`` (bool):  [Read-Write] If true, this actor will generate overlap Begin/End events when spawned as part of level streaming, which includes initial level load.
      You might enable this is in the case where a streaming level loads around an actor and you want Begin/End overlap events to trigger.
      see: UpdateOverlapsMethodDuringLevelStreaming
    - ``hidden`` (bool):  [Read-Write] Allows us to only see this Actor in the Editor, and not in the actual game.
      see: SetActorHiddenInGame()
    - ``hide_pawn_while_inspecting`` (bool):  [Read-Write] Hide the player's pawn once the blend-in has finished (useful when the camera looks back at it).
    - ``hlod_layer`` (HLODLayer):  [Read-Write] The UHLODLayer in which this actor should be included.
    - ``ignores_origin_shifting`` (bool):  [Read-Write] Whether this actor should not be affected by world origin shifting.
    - ``initial_life_span`` (float):  [Read-Write] How long this Actor lives before dying, 0=forever. Note this is the INITIAL value and should not be modified once play has begun.
    - ``input_priority`` (int32):  [Read-Write] The priority of this input component when pushed in to the stack.
    - ``instigator`` (Pawn):  [Read-Write] Pawn responsible for damage and other gameplay events caused by this actor.
    - ``is_editor_only_actor`` (bool):  [Read-Write] Whether this actor is editor-only. Use with care, as if this actor is referenced by anything else that reference will be NULL in cooked builds
    - ``is_spatially_loaded`` (bool):  [Read-Write] Determine if this actor is spatially loaded when placed in a partitioned world.
           If true, this actor will be loaded when in the range of any streaming sources and if (1) in no data layers, or (2) one or more of its data layers are enabled.
           If false, this actor will be loaded if (1) in no data layers, or (2) one or more of its data layers are enabled.
    - ``layers`` (Array[Name]):  [Read-Write] Layers the actor belongs to.  This is outside of the editoronly data to allow hiding of LD-specified layers at runtime for profiling.
    - ``lock_player_input`` (bool):  [Read-Write] Block the player's movement and camera input while inspecting.
    - ``look_pitch_limit`` (float):  [Read-Write] Maximum vertical deviation from the camera's aim, in degrees each way.
    - ``look_sensitivity`` (float):  [Read-Write] Degrees of camera motion per unit of mouse / stick input.
    - ``look_smoothing`` (float):  [Read-Write] How quickly the view follows the input (higher = snappier).
    - ``look_yaw_limit`` (float):  [Read-Write] Maximum horizontal deviation from the camera's aim, in degrees each way.
    - ``min_net_update_frequency`` (float):  [Read-Write] Used to determine what rate to throttle down to when replicated properties are changing infrequently
    - ``net_cull_distance_squared`` (float):  [Read-Write] Square of the max distance from the client's viewpoint that this actor is relevant and will be replicated.
    - ``net_dormancy`` (NetDormancy):  [Read-Write] Dormancy setting for actor to take itself off of the replication list without being destroyed on clients.
    - ``net_load_on_client`` (bool):  [Read-Write] This actor will be loaded on network clients during map load
    - ``net_priority`` (float):  [Read-Write] Priority for this actor when checking for replication in a low bandwidth or saturated situation, higher priority means it is more likely to replicate
    - ``net_update_frequency`` (float):  [Read-Write] How often (per second) this actor will be considered for replication, used to determine NetUpdateTime
    - ``net_use_owner_relevancy`` (bool):  [Read-Write] If actor has valid Owner, call Owner's IsNetRelevantFor and GetNetPriority
    - ``on_actor_begin_overlap`` (ActorBeginOverlapSignature):  [Read-Write] Called when another actor begins to overlap this actor, for example a player walking into a trigger.
      For events when objects have a blocking collision, for example a player hitting a wall, see 'Hit' events.
      note: Components on both this and the other Actor must have bGenerateOverlapEvents set to true to generate overlap events.
    - ``on_actor_end_overlap`` (ActorEndOverlapSignature):  [Read-Write] Called when another actor stops overlapping this actor.
      note: Components on both this and the other Actor must have bGenerateOverlapEvents set to true to generate overlap events.
    - ``on_actor_hit`` (ActorHitSignature):  [Read-Write] Called when this Actor hits (or is hit by) something solid. This could happen due to things like Character movement, using Set Location with 'sweep' enabled, or physics simulation.
      For events when objects overlap (e.g. walking into a trigger) see the 'Overlap' event.
      note: For collisions during physics simulation to generate hit events, 'Simulation Generates Hit Events' must be enabled.
    - ``on_begin_cursor_over`` (ActorBeginCursorOverSignature):  [Read-Write] Called when the mouse cursor is moved over this actor if mouse over events are enabled in the player controller.
    - ``on_clicked`` (ActorOnClickedSignature):  [Read-Write] Called when the left mouse button is clicked while the mouse is over this actor and click events are enabled in the player controller.
    - ``on_destroyed`` (ActorDestroyedSignature):  [Read-Write] Event triggered when the actor has been explicitly destroyed.
    - ``on_end_cursor_over`` (ActorEndCursorOverSignature):  [Read-Write] Called when the mouse cursor is moved off this actor if mouse over events are enabled in the player controller.
    - ``on_end_play`` (ActorEndPlaySignature):  [Read-Write] Event triggered when the actor is being deleted or removed from a level.
    - ``on_input_touch_begin`` (ActorOnInputTouchBeginSignature):  [Read-Write] Called when a touch input is received over this actor when touch events are enabled in the player controller.
    - ``on_input_touch_end`` (ActorOnInputTouchEndSignature):  [Read-Write] Called when a touch input is received over this component when touch events are enabled in the player controller.
    - ``on_input_touch_enter`` (ActorBeginTouchOverSignature):  [Read-Write] Called when a finger is moved over this actor when touch over events are enabled in the player controller.
    - ``on_input_touch_leave`` (ActorEndTouchOverSignature):  [Read-Write] Called when a finger is moved off this actor when touch over events are enabled in the player controller.
    - ``on_inspect_entered`` (OnNarrativeInspectEntered):  [Read-Write] Fired as the blend-in begins.
    - ``on_inspect_exited`` (OnNarrativeInspectExited):  [Read-Write] Fired once the player has their own camera back.
    - ``on_released`` (ActorOnReleasedSignature):  [Read-Write] Called when the left mouse button is released while the mouse is over this actor and click events are enabled in the player controller.
    - ``on_take_any_damage`` (TakeAnyDamageSignature):  [Read-Write] Called when the actor is damaged in any way.
    - ``on_take_point_damage`` (TakePointDamageSignature):  [Read-Write] Called when the actor is damaged by point damage.
    - ``on_take_radial_damage`` (TakeRadialDamageSignature):  [Read-Write] Called when the actor is damaged by radial damage.
    - ``only_relevant_to_owner`` (bool):  [Read-Write] If true, this actor is only relevant to its owner. If this flag is changed during play, all non-owner channels would need to be explicitly closed.
    - ``optimize_bp_component_data`` (bool):  [Read-Write] Whether to cook additional data to speed up spawn events at runtime for any Blueprint classes based on this Actor. This option may slightly increase memory usage in a cooked build.
    - ``pivot_offset`` (Vector):  [Read-Write] Local space pivot offset for the actor, only used in the editor
    - ``primary_actor_tick`` (ActorTickFunction):  [Read-Write] Primary Actor tick function, which calls TickActor().
      Tick functions can be configured to control whether ticking is enabled, at what time during a frame the update occurs, and to set up tick dependencies.
      see: https://docs.unrealengine.com/API/Runtime/Engine/Engine/FTickFunction
      see: AddTickPrerequisiteActor(), AddTickPrerequisiteComponent()
    - ``random_first_delay`` (float):  [Read-Write] Delay before the first random sound after entering.
    - ``random_low_pass_hz`` (float):  [Read-Write] Low-pass cutoff (Hz) for the random sounds, so they sound far off too. 0 = off.
    - ``random_max_interval`` (float):  [Read-Write]
    - ``random_min_interval`` (float):  [Read-Write]
    - ``random_sounds`` (Array[SoundBase]):  [Read-Write] Played at random intervals only while the loop is running (gulls over a river, a distant bell...).
    - ``random_variation`` (float):  [Read-Write] Each play picks a volume/pitch within +/- this fraction so repeats don't sound identical.
    - ``random_volume`` (float):  [Read-Write]
    - ``relevant_for_level_bounds`` (bool):  [Read-Write] If true, this actor's component's bounds will be included in the level's
      bounding box unless the Actor's class has overridden IsLevelBoundsRelevant
    - ``remote_role`` (NetRole):  [Read-Only] Describes how much control the remote machine has over the actor.
    - ``replay_rewindable`` (bool):  [Read-Write] If true, this actor will only be destroyed during scrubbing if the replay is set to a time before the actor existed.
      Otherwise, RewindForReplay will be called if we detect the actor needs to be reset.
      Note, this Actor must not be destroyed by gamecode, and RollbackViaDeletion may not be used.
    - ``replicate_movement`` (bool):  [Read-Write] If true, replicate movement/location related properties.
      Actor must also be set to replicate.
      see: SetReplicates()
      see: https://docs.unrealengine.com/InteractiveExperiences/Networking/Actors
    - ``replicate_using_registered_sub_object_list`` (bool):  [Read-Write] When true the replication system will only replicate the registered subobjects and the replicated actor components list
      When false the replication system will instead call the virtual ReplicateSubobjects() function where the subobjects and actor components need to be manually replicated.
    - ``replicated_movement`` (RepMovement):  [Read-Write] Used for replication of our RootComponent's position and velocity
    - ``replicates`` (bool):  [Read-Write] If true, this actor will replicate to remote machines
      see: SetReplicates()
    - ``required_bool_key`` (Name):  [Read-Write] If set, this Narrative State bool must be true before the view can be entered.
    - ``role`` (NetRole):  [Read-Only] Describes how much control the local machine has over the actor.
    - ``root_component`` (SceneComponent):  [Read-Write] The component that defines the transform (location, rotation, scale) of this Actor in the world, all other components must be attached to this one somehow
    - ``runtime_grid`` (Name):  [Read-Write] Determine in which partition grid this actor will be placed in the partition (if the world is partitioned).
      If None, the decision will be left to the partition.
    - ``scene_root`` (SceneComponent):  [Read-Only]
    - ``sets_bool_on_enter`` (Name):  [Read-Write] Narrative State bool set to true when the view is entered (e.g. "inspected_window").
    - ``sets_bool_on_exit`` (Name):  [Read-Write] Narrative State bool set to true when the view is left.
    - ``show_exit_hint`` (bool):  [Read-Write] Show a small "[E] Step back" hint along the bottom of the screen while inspecting.
    - ``spawn_collision_handling_method`` (SpawnActorCollisionHandlingMethod):  [Read-Write] Controls how to handle spawning this actor in a situation where it's colliding with something else. "Default" means AlwaysSpawn here.
    - ``sprite_scale`` (float):  [Read-Write] The scale to apply to any billboard components in editor builds (happens in any WITH_EDITOR build, including non-cooked games).
    - ``tags`` (Array[Name]):  [Read-Write] Array of tags that can be used for grouping and categorizing.
    - ``update_overlaps_method_during_level_streaming`` (ActorUpdateOverlapsMethod):  [Read-Write] Condition for calling UpdateOverlaps() to initialize overlap state when loaded in during level streaming.
      If set to 'UseConfigDefault', the default specified in ini (displayed in 'DefaultUpdateOverlapsMethodDuringLevelStreaming') will be used.
      If overlaps are not initialized, this actor and attached components will not have an initial state of what objects are touching it,
      and overlap events may only come in once one of those objects update overlaps themselves (for example when moving).
      However if an object touching it *does* initialize state, both objects will know about their touching state with each other.
      This can be a potentially large performance savings during level loading and streaming, and is safe if the object and others initially
      overlapping it do not need the overlap state because they will not trigger overlap notifications.
      
      Note that if 'bGenerateOverlapEventsDuringLevelStreaming' is true, overlaps are always updated in this case, but that flag
      determines whether the Begin/End overlap events are triggered.
      see: bGenerateOverlapEventsDuringLevelStreaming, DefaultUpdateOverlapsMethodDuringLevelStreaming, GetUpdateOverlapsMethodDuringLevelStreaming()
    """
    @property
    def blend_in_seconds(self) -> float:
        r"""
        (float):  [Read-Write] Seconds to blend from the player's camera into this one.
        """
        ...
    @blend_in_seconds.setter
    def blend_in_seconds(self, value: float) -> None:
        ...
    @property
    def blend_out_seconds(self) -> float:
        r"""
        (float):  [Read-Write] Seconds to blend back to the player's camera.
        """
        ...
    @blend_out_seconds.setter
    def blend_out_seconds(self, value: float) -> None:
        ...
    @property
    def blend_function(self) -> NarrativeInspectBlend:
        r"""
        (NarrativeInspectBlend):  [Read-Write]
        """
        ...
    @blend_function.setter
    def blend_function(self, value: NarrativeInspectBlend) -> None:
        ...
    @property
    def blend_exponent(self) -> float:
        r"""
        (float):  [Read-Write] Curve steepness for the ease functions (2-3 feels natural; ignored for Linear).
        """
        ...
    @blend_exponent.setter
    def blend_exponent(self, value: float) -> None:
        ...
    @property
    def lock_player_input(self) -> bool:
        r"""
        (bool):  [Read-Write] Block the player's movement and camera input while inspecting.
        """
        ...
    @lock_player_input.setter
    def lock_player_input(self, value: bool) -> None:
        ...
    @property
    def hide_pawn_while_inspecting(self) -> bool:
        r"""
        (bool):  [Read-Write] Hide the player's pawn once the blend-in has finished (useful when the camera looks back at it).
        """
        ...
    @hide_pawn_while_inspecting.setter
    def hide_pawn_while_inspecting(self, value: bool) -> None:
        ...
    @property
    def allow_look_around(self) -> bool:
        r"""
        (bool):  [Read-Write] Let the player nudge the view with the mouse / right stick, within the limits below.
        """
        ...
    @allow_look_around.setter
    def allow_look_around(self, value: bool) -> None:
        ...
    @property
    def look_yaw_limit(self) -> float:
        r"""
        (float):  [Read-Write] Maximum horizontal deviation from the camera's aim, in degrees each way.
        """
        ...
    @look_yaw_limit.setter
    def look_yaw_limit(self, value: float) -> None:
        ...
    @property
    def look_pitch_limit(self) -> float:
        r"""
        (float):  [Read-Write] Maximum vertical deviation from the camera's aim, in degrees each way.
        """
        ...
    @look_pitch_limit.setter
    def look_pitch_limit(self, value: float) -> None:
        ...
    @property
    def look_sensitivity(self) -> float:
        r"""
        (float):  [Read-Write] Degrees of camera motion per unit of mouse / stick input.
        """
        ...
    @look_sensitivity.setter
    def look_sensitivity(self, value: float) -> None:
        ...
    @property
    def look_smoothing(self) -> float:
        r"""
        (float):  [Read-Write] How quickly the view follows the input (higher = snappier).
        """
        ...
    @look_smoothing.setter
    def look_smoothing(self, value: float) -> None:
        ...
    @property
    def exit_keys(self) -> Array[Key]:
        r"""
        (Array[Key]):  [Read-Write] Keys that step back out of the inspect view.
        """
        ...
    @exit_keys.setter
    def exit_keys(self, value: Array[Key]) -> None:
        ...
    @property
    def show_exit_hint(self) -> bool:
        r"""
        (bool):  [Read-Write] Show a small "[E] Step back" hint along the bottom of the screen while inspecting.
        """
        ...
    @show_exit_hint.setter
    def show_exit_hint(self, value: bool) -> None:
        ...
    @property
    def exit_hint(self) -> Text:
        r"""
        (Text):  [Read-Write]
        """
        ...
    @exit_hint.setter
    def exit_hint(self, value: Text) -> None:
        ...
    @property
    def exit_arm_delay(self) -> float:
        r"""
        (float):  [Read-Write] Ignore exit presses for this long after entering, so the key that opened the view can't also close it.
        """
        ...
    @exit_arm_delay.setter
    def exit_arm_delay(self, value: float) -> None:
        ...
    @property
    def required_bool_key(self) -> Name:
        r"""
        (Name):  [Read-Write] If set, this Narrative State bool must be true before the view can be entered.
        """
        ...
    @required_bool_key.setter
    def required_bool_key(self, value: Name) -> None:
        ...
    @property
    def blocked_message(self) -> Text:
        r"""
        (Text):  [Read-Write] Shown by callers (see CanEnter) when the gate fails.
        """
        ...
    @blocked_message.setter
    def blocked_message(self, value: Text) -> None:
        ...
    @property
    def sets_bool_on_enter(self) -> Name:
        r"""
        (Name):  [Read-Write] Narrative State bool set to true when the view is entered (e.g. "inspected_window").
        """
        ...
    @sets_bool_on_enter.setter
    def sets_bool_on_enter(self, value: Name) -> None:
        ...
    @property
    def sets_bool_on_exit(self) -> Name:
        r"""
        (Name):  [Read-Write] Narrative State bool set to true when the view is left.
        """
        ...
    @sets_bool_on_exit.setter
    def sets_bool_on_exit(self, value: Name) -> None:
        ...
    @property
    def ambient_loop(self) -> SoundBase:
        r"""
        (SoundBase):  [Read-Write] Looping bed that fades in while this view is active (a river, wind, a crowd...).
        """
        ...
    @ambient_loop.setter
    def ambient_loop(self, value: SoundBase) -> None:
        ...
    @property
    def ambient_volume(self) -> float:
        r"""
        (float):  [Read-Write]
        """
        ...
    @ambient_volume.setter
    def ambient_volume(self, value: float) -> None:
        ...
    @property
    def ambient_low_pass_hz(self) -> float:
        r"""
        (float):  [Read-Write] Low-pass cutoff (Hz) that muffles the loop so it reads as distant, e.g. a river heard through a wall. 0 = off.
        """
        ...
    @ambient_low_pass_hz.setter
    def ambient_low_pass_hz(self, value: float) -> None:
        ...
    @property
    def ambient_fade_in_seconds(self) -> float:
        r"""
        (float):  [Read-Write]
        """
        ...
    @ambient_fade_in_seconds.setter
    def ambient_fade_in_seconds(self, value: float) -> None:
        ...
    @property
    def ambient_fade_out_seconds(self) -> float:
        r"""
        (float):  [Read-Write]
        """
        ...
    @ambient_fade_out_seconds.setter
    def ambient_fade_out_seconds(self, value: float) -> None:
        ...
    @property
    def random_sounds(self) -> Array[SoundBase]:
        r"""
        (Array[SoundBase]):  [Read-Write] Played at random intervals only while the loop is running (gulls over a river, a distant bell...).
        """
        ...
    @random_sounds.setter
    def random_sounds(self, value: Array[SoundBase]) -> None:
        ...
    @property
    def random_min_interval(self) -> float:
        r"""
        (float):  [Read-Write]
        """
        ...
    @random_min_interval.setter
    def random_min_interval(self, value: float) -> None:
        ...
    @property
    def random_max_interval(self) -> float:
        r"""
        (float):  [Read-Write]
        """
        ...
    @random_max_interval.setter
    def random_max_interval(self, value: float) -> None:
        ...
    @property
    def random_first_delay(self) -> float:
        r"""
        (float):  [Read-Write] Delay before the first random sound after entering.
        """
        ...
    @random_first_delay.setter
    def random_first_delay(self, value: float) -> None:
        ...
    @property
    def random_volume(self) -> float:
        r"""
        (float):  [Read-Write]
        """
        ...
    @random_volume.setter
    def random_volume(self, value: float) -> None:
        ...
    @property
    def random_low_pass_hz(self) -> float:
        r"""
        (float):  [Read-Write] Low-pass cutoff (Hz) for the random sounds, so they sound far off too. 0 = off.
        """
        ...
    @random_low_pass_hz.setter
    def random_low_pass_hz(self, value: float) -> None:
        ...
    @property
    def random_variation(self) -> float:
        r"""
        (float):  [Read-Write] Each play picks a volume/pitch within +/- this fraction so repeats don't sound identical.
        """
        ...
    @random_variation.setter
    def random_variation(self, value: float) -> None:
        ...
    @property
    def on_inspect_entered(self) -> OnNarrativeInspectEntered:
        r"""
        (OnNarrativeInspectEntered):  [Read-Write] Fired as the blend-in begins.
        """
        ...
    @on_inspect_entered.setter
    def on_inspect_entered(self, value: OnNarrativeInspectEntered) -> None:
        ...
    @property
    def on_inspect_exited(self) -> OnNarrativeInspectExited:
        r"""
        (OnNarrativeInspectExited):  [Read-Write] Fired once the player has their own camera back.
        """
        ...
    @on_inspect_exited.setter
    def on_inspect_exited(self, value: OnNarrativeInspectExited) -> None:
        ...
    @property
    def scene_root(self) -> SceneComponent:
        r"""
        (SceneComponent):  [Read-Only]
        """
        ...
    @property
    def camera(self) -> CameraComponent:
        r"""
        (CameraComponent):  [Read-Only]
        """
        ...
    def is_inspecting(self) -> bool:
        r"""
        x.is_inspecting() -> bool
        Is Inspecting
        
        Returns:
            bool:
        """
        ...
    def exit_inspect(self, force: bool = False) -> bool:
        r"""
        x.exit_inspect(force=False) -> bool
        Blend back to the player's camera. Ignored while the exit arm delay is still running unless bForce.
        
        Args:
            force (bool): 
        
        Returns:
            bool:
        """
        ...
    def enter_inspect(self, player_controller: PlayerController) -> bool:
        r"""
        x.enter_inspect(player_controller) -> bool
        Blend the given player's view into this camera. Returns false if already inspecting or the gate fails.
        
        Args:
            player_controller (PlayerController): 
        
        Returns:
            bool:
        """
        ...
    def can_enter(self) -> bool:
        r"""
        x.can_enter() -> bool
        ── API ───────────────────────────────────────────────────────────────────
        
        Returns:
            bool:
        """
        ...

class ConversationAsset(DataAsset):
    r"""
    NOTE: The shared Slate widget is a private static member of UDialogueRunnerComponent.
          There is no free-standing static here — that was a bug causing linker errors.
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: DialogueRunnerComponent.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``pages`` (Array[NB_DialoguePage]):  [Read-Write] All pages in this conversation. Each page contains lines, choices, and tags.
    - ``start_page_id`` (Name):  [Read-Write] Starting page ID. Leave empty for smart-start (automatic best-match).
    """
    @property
    def start_page_id(self) -> Name:
        r"""
        (Name):  [Read-Only] Starting page ID. Leave empty for smart-start (automatic best-match).
        """
        ...
    @property
    def pages(self) -> Array[NB_DialoguePage]:
        r"""
        (Array[NB_DialoguePage]):  [Read-Only] All pages in this conversation. Each page contains lines, choices, and tags.
        """
        ...

class NarrativeCinematicsComponent(ActorComponent):
    r"""
    Drop-in component that handles camera switching, blending, camera shake,
    and actor visibility toggling during dialogue. Place on any actor that
    also has a DialogueRunnerComponent (or assign one explicitly).
    
    Supports two modes simultaneously:
     1. Per-page — FNB_CinematicDirective fields on each dialogue page,
        fired automatically via OnCinematic.
     2. Event-driven — custom tags on lines/choices (camera=, show=, hide=,
        shake=, blend=) processed via OnTag.
    
    All key functions are virtual so you can subclass for custom behaviour.
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeCinematicsComponent.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``asset_user_data`` (Array[AssetUserData]):  [Read-Write] Array of user data stored with the component
    - ``auto_activate`` (bool):  [Read-Write] Whether the component is activated at creation or must be explicitly activated.
    - ``auto_revert_visibility`` (bool):  [Read-Write] Auto-revert visibility from the previous directive before applying the new one.
    - ``can_ever_affect_navigation`` (bool):  [Read-Write] Whether this component can potentially influence navigation
    - ``component_tags`` (Array[Name]):  [Read-Write] Array of tags that can be used for grouping and categorizing. Can also be accessed from scripting.
    - ``default_blend_time`` (float):  [Read-Write] Default blend time for event-driven 'camera=' tags.
    - ``default_shake_scale`` (float):  [Read-Write] Default shake scale for event-driven 'shake=' tags.
    - ``dialogue_runner`` (DialogueRunnerComponent):  [Read-Write] Leave empty to auto-find a DialogueRunnerComponent on this actor.
    - ``editable_when_inherited`` (bool):  [Read-Write] True if this component can be modified when it was inherited from a parent actor class
    - ``is_editor_only`` (bool):  [Read-Write] If true, the component will be excluded from non-editor builds
    - ``on_component_activated`` (ActorComponentActivatedSignature):  [Read-Write] Called when the component has been activated, with parameter indicating if it was from a reset
    - ``on_component_deactivated`` (ActorComponentDeactivateSignature):  [Read-Write] Called when the component has been deactivated
    - ``primary_component_tick`` (ActorComponentTickFunction):  [Read-Write] Main tick function for the Component
    - ``replicate_using_registered_sub_object_list`` (bool):  [Read-Write] When true the replication system will only replicate the registered subobjects list
      When false the replication system will instead call the virtual ReplicateSubObjects() function where the subobjects need to be manually replicated.
    - ``replicates`` (bool):  [Read-Write] Is this component currently replicating? Should the network code consider it for replication? Owning Actor must be replicating first!
    """
    @property
    def dialogue_runner(self) -> DialogueRunnerComponent:
        r"""
        (DialogueRunnerComponent):  [Read-Write] Leave empty to auto-find a DialogueRunnerComponent on this actor.
        """
        ...
    @dialogue_runner.setter
    def dialogue_runner(self, value: DialogueRunnerComponent) -> None:
        ...
    @property
    def default_blend_time(self) -> float:
        r"""
        (float):  [Read-Write] Default blend time for event-driven 'camera=' tags.
        """
        ...
    @default_blend_time.setter
    def default_blend_time(self, value: float) -> None:
        ...
    @property
    def default_shake_scale(self) -> float:
        r"""
        (float):  [Read-Write] Default shake scale for event-driven 'shake=' tags.
        """
        ...
    @default_shake_scale.setter
    def default_shake_scale(self, value: float) -> None:
        ...
    @property
    def auto_revert_visibility(self) -> bool:
        r"""
        (bool):  [Read-Write] Auto-revert visibility from the previous directive before applying the new one.
        """
        ...
    @auto_revert_visibility.setter
    def auto_revert_visibility(self, value: bool) -> None:
        ...
    def switch_camera(self, actor_tag: Name, blend_time: float) -> None:
        r"""
        x.switch_camera(actor_tag, blend_time) -> None
        Switch to a camera actor found by its tag, with the given blend time.
        
        Args:
            actor_tag (Name): 
            blend_time (float):
        """
        ...
    def set_actor_tag_visibility(self, actor_tag: Name, visible: bool) -> None:
        r"""
        x.set_actor_tag_visibility(actor_tag, visible) -> None
        Set visibility on all actors in the world that carry the given tag.
        
        Args:
            actor_tag (Name): 
            visible (bool):
        """
        ...
    def restore_default_camera(self) -> None:
        r"""
        x.restore_default_camera() -> None
        Restore the camera to the player's default view target.
        """
        ...
    def play_shake(self, shake_class: Class, scale: float) -> None:
        r"""
        x.play_shake(shake_class, scale) -> None
        Play a camera shake on the local player.
        
        Args:
            shake_class (type(Class)): 
            scale (float):
        """
        ...
    def handle_cinematic_directive(self, directive: NB_CinematicDirective) -> None:
        r"""
        x.handle_cinematic_directive(directive) -> None
        Called for each per-page cinematic directive. Orchestrates camera + visibility.
        
        Args:
            directive (NB_CinematicDirective):
        """
        ...

class DialogueStyle(DataAsset):
    r"""
    Dialogue UI style for the built-in Slate dialogue box.
    
    Assign one under Project Settings -> Plugins -> Narrative Bridge, or per-runner on
    the Dialogue Runner component. Every field has a working default, so an unassigned
    style renders the same plain box the plugin has always shown.
    
    Designed to cover 2D RPG textbox conventions (nine-slice frame, name plate,
    portrait slot, typewriter reveal) without excluding 3D projects, which use the
    same conventions more often than not.
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: DialogueStyle.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``choice_cursor_prefix`` (str):  [Read-Write] Prefix drawn before the highlighted choice, e.g. a pointer glyph.
    - ``choice_font`` (SlateFontInfo):  [Read-Write] Font for choice buttons.
    - ``choice_highlight_color`` (LinearColor):  [Read-Write] Colour for the choice currently highlighted by keyboard or gamepad.
    - ``choice_spacing`` (float):  [Read-Write] Vertical space between choices.
    - ``choice_text_color`` (LinearColor):  [Read-Write] Colour for an unselected choice.
    - ``content_padding`` (Margin):  [Read-Write] Space between the box frame and its contents.
    - ``default_background_color`` (LinearColor):  [Read-Write] Tint for the frame brush, or the flat fill colour when no frame texture is set.
    - ``default_font`` (SlateFontInfo):  [Read-Write] Font for the dialogue body text.
    - ``default_horizontal`` (DialogueBoxHorizontal):  [Read-Write] Horizontal alignment of the dialogue box on screen.
    - ``default_screen_position`` (DialogueBoxPosition):  [Read-Write] Vertical anchor of the dialogue box on screen.
    - ``default_text_color`` (LinearColor):  [Read-Write] Colour for the dialogue body text.
    - ``fixed_box_width`` (float):  [Read-Write] Fixed box width. 0 = size to content. A fixed width stops the box resizing between lines.
    - ``frame_brush`` (SlateBrush):  [Read-Write] Nine-slice frame for the dialogue box. Set Draw As = Box and fill in Margin for a classic RPG textbox. Leave empty for a flat colour.
    - ``min_box_height`` (float):  [Read-Write] Minimum box height. Stops one-word lines rendering as a thin sliver.
    - ``next_button_label`` (Text):  [Read-Write] Label on the advance control.
    - ``portrait_frame_brush`` (SlateBrush):  [Read-Write] Optional frame drawn behind the portrait.
    - ``portrait_placement`` (DialoguePortraitPlacement):  [Read-Write] Where the speaker portrait sits relative to the text. Portraits are set per-speaker in the Variable Registry.
    - ``portrait_size`` (Vector2D):  [Read-Write] Displayed size of the portrait, in slate units.
    - ``portrait_spacing`` (float):  [Read-Write] Space between the portrait and the text block.
    - ``screen_margin`` (Margin):  [Read-Write] Space between the screen edge and the dialogue box.
    - ``show_next_button`` (bool):  [Read-Write] Show the Next control. Turn off for games advanced purely by key press.
    - ``show_speaker_name`` (bool):  [Read-Write] Show the speaker's name above the line.
    - ``speaker_font`` (SlateFontInfo):  [Read-Write] Font for the speaker name.
    - ``speaker_plate_brush`` (SlateBrush):  [Read-Write] Optional nine-slice plate drawn behind the speaker name.
    - ``speaker_text_color`` (LinearColor):  [Read-Write] Colour for the speaker name.
    - ``typewriter_chars_per_second`` (float):  [Read-Write] Characters revealed per second.
    - ``typewriter_sound`` (SoundBase):  [Read-Write] Optional blip played as characters appear.
    - ``typewriter_sound_every_n_chars`` (int32):  [Read-Write] Play the typewriter sound at most once every N characters.
    - ``use_typewriter`` (bool):  [Read-Write] Reveal the line one character at a time. Advancing mid-reveal completes the line rather than skipping it.
    """
    @property
    def default_screen_position(self) -> DialogueBoxPosition:
        r"""
        (DialogueBoxPosition):  [Read-Write] Vertical anchor of the dialogue box on screen.
        """
        ...
    @default_screen_position.setter
    def default_screen_position(self, value: DialogueBoxPosition) -> None:
        ...
    @property
    def default_horizontal(self) -> DialogueBoxHorizontal:
        r"""
        (DialogueBoxHorizontal):  [Read-Write] Horizontal alignment of the dialogue box on screen.
        """
        ...
    @default_horizontal.setter
    def default_horizontal(self, value: DialogueBoxHorizontal) -> None:
        ...
    @property
    def screen_margin(self) -> Margin:
        r"""
        (Margin):  [Read-Write] Space between the screen edge and the dialogue box.
        """
        ...
    @screen_margin.setter
    def screen_margin(self, value: Margin) -> None:
        ...
    @property
    def content_padding(self) -> Margin:
        r"""
        (Margin):  [Read-Write] Space between the box frame and its contents.
        """
        ...
    @content_padding.setter
    def content_padding(self, value: Margin) -> None:
        ...
    @property
    def fixed_box_width(self) -> float:
        r"""
        (float):  [Read-Write] Fixed box width. 0 = size to content. A fixed width stops the box resizing between lines.
        """
        ...
    @fixed_box_width.setter
    def fixed_box_width(self, value: float) -> None:
        ...
    @property
    def min_box_height(self) -> float:
        r"""
        (float):  [Read-Write] Minimum box height. Stops one-word lines rendering as a thin sliver.
        """
        ...
    @min_box_height.setter
    def min_box_height(self, value: float) -> None:
        ...
    @property
    def frame_brush(self) -> SlateBrush:
        r"""
        (SlateBrush):  [Read-Write] Nine-slice frame for the dialogue box. Set Draw As = Box and fill in Margin for a classic RPG textbox. Leave empty for a flat colour.
        """
        ...
    @frame_brush.setter
    def frame_brush(self, value: SlateBrush) -> None:
        ...
    @property
    def default_background_color(self) -> LinearColor:
        r"""
        (LinearColor):  [Read-Write] Tint for the frame brush, or the flat fill colour when no frame texture is set.
        """
        ...
    @default_background_color.setter
    def default_background_color(self, value: LinearColor) -> None:
        ...
    @property
    def default_font(self) -> SlateFontInfo:
        r"""
        (SlateFontInfo):  [Read-Write] Font for the dialogue body text.
        """
        ...
    @default_font.setter
    def default_font(self, value: SlateFontInfo) -> None:
        ...
    @property
    def default_text_color(self) -> LinearColor:
        r"""
        (LinearColor):  [Read-Write] Colour for the dialogue body text.
        """
        ...
    @default_text_color.setter
    def default_text_color(self, value: LinearColor) -> None:
        ...
    @property
    def show_speaker_name(self) -> bool:
        r"""
        (bool):  [Read-Write] Show the speaker's name above the line.
        """
        ...
    @show_speaker_name.setter
    def show_speaker_name(self, value: bool) -> None:
        ...
    @property
    def speaker_font(self) -> SlateFontInfo:
        r"""
        (SlateFontInfo):  [Read-Write] Font for the speaker name.
        """
        ...
    @speaker_font.setter
    def speaker_font(self, value: SlateFontInfo) -> None:
        ...
    @property
    def speaker_text_color(self) -> LinearColor:
        r"""
        (LinearColor):  [Read-Write] Colour for the speaker name.
        """
        ...
    @speaker_text_color.setter
    def speaker_text_color(self, value: LinearColor) -> None:
        ...
    @property
    def speaker_plate_brush(self) -> SlateBrush:
        r"""
        (SlateBrush):  [Read-Write] Optional nine-slice plate drawn behind the speaker name.
        """
        ...
    @speaker_plate_brush.setter
    def speaker_plate_brush(self, value: SlateBrush) -> None:
        ...
    @property
    def portrait_placement(self) -> DialoguePortraitPlacement:
        r"""
        (DialoguePortraitPlacement):  [Read-Write] Where the speaker portrait sits relative to the text. Portraits are set per-speaker in the Variable Registry.
        """
        ...
    @portrait_placement.setter
    def portrait_placement(self, value: DialoguePortraitPlacement) -> None:
        ...
    @property
    def portrait_size(self) -> Vector2D:
        r"""
        (Vector2D):  [Read-Write] Displayed size of the portrait, in slate units.
        """
        ...
    @portrait_size.setter
    def portrait_size(self, value: Vector2D) -> None:
        ...
    @property
    def portrait_spacing(self) -> float:
        r"""
        (float):  [Read-Write] Space between the portrait and the text block.
        """
        ...
    @portrait_spacing.setter
    def portrait_spacing(self, value: float) -> None:
        ...
    @property
    def portrait_frame_brush(self) -> SlateBrush:
        r"""
        (SlateBrush):  [Read-Write] Optional frame drawn behind the portrait.
        """
        ...
    @portrait_frame_brush.setter
    def portrait_frame_brush(self, value: SlateBrush) -> None:
        ...
    @property
    def use_typewriter(self) -> bool:
        r"""
        (bool):  [Read-Write] Reveal the line one character at a time. Advancing mid-reveal completes the line rather than skipping it.
        """
        ...
    @use_typewriter.setter
    def use_typewriter(self, value: bool) -> None:
        ...
    @property
    def typewriter_chars_per_second(self) -> float:
        r"""
        (float):  [Read-Write] Characters revealed per second.
        """
        ...
    @typewriter_chars_per_second.setter
    def typewriter_chars_per_second(self, value: float) -> None:
        ...
    @property
    def typewriter_sound(self) -> SoundBase:
        r"""
        (SoundBase):  [Read-Write] Optional blip played as characters appear.
        """
        ...
    @typewriter_sound.setter
    def typewriter_sound(self, value: SoundBase) -> None:
        ...
    @property
    def typewriter_sound_every_n_chars(self) -> int:
        r"""
        (int32):  [Read-Write] Play the typewriter sound at most once every N characters.
        """
        ...
    @typewriter_sound_every_n_chars.setter
    def typewriter_sound_every_n_chars(self, value: int) -> None:
        ...
    @property
    def choice_font(self) -> SlateFontInfo:
        r"""
        (SlateFontInfo):  [Read-Write] Font for choice buttons.
        """
        ...
    @choice_font.setter
    def choice_font(self, value: SlateFontInfo) -> None:
        ...
    @property
    def choice_text_color(self) -> LinearColor:
        r"""
        (LinearColor):  [Read-Write] Colour for an unselected choice.
        """
        ...
    @choice_text_color.setter
    def choice_text_color(self, value: LinearColor) -> None:
        ...
    @property
    def choice_highlight_color(self) -> LinearColor:
        r"""
        (LinearColor):  [Read-Write] Colour for the choice currently highlighted by keyboard or gamepad.
        """
        ...
    @choice_highlight_color.setter
    def choice_highlight_color(self, value: LinearColor) -> None:
        ...
    @property
    def choice_cursor_prefix(self) -> str:
        r"""
        (str):  [Read-Write] Prefix drawn before the highlighted choice, e.g. a pointer glyph.
        """
        ...
    @choice_cursor_prefix.setter
    def choice_cursor_prefix(self, value: str) -> None:
        ...
    @property
    def choice_spacing(self) -> float:
        r"""
        (float):  [Read-Write] Vertical space between choices.
        """
        ...
    @choice_spacing.setter
    def choice_spacing(self, value: float) -> None:
        ...
    @property
    def show_next_button(self) -> bool:
        r"""
        (bool):  [Read-Write] Show the Next control. Turn off for games advanced purely by key press.
        """
        ...
    @show_next_button.setter
    def show_next_button(self, value: bool) -> None:
        ...
    @property
    def next_button_label(self) -> Text:
        r"""
        (Text):  [Read-Write] Label on the advance control.
        """
        ...
    @next_button_label.setter
    def next_button_label(self, value: Text) -> None:
        ...

class BarkBubbleComponent(SceneComponent):
    r"""
    Displays a speech bubble above an NPC when a bark fires or dialogue lines play.
    
    Add this as a sibling to a UBarkComponent on any actor. It automatically
    binds to OnBarkPlayed and (optionally) to DialogueRunnerComponent::OnLine
    to show NPC dialogue lines as overhead speech bubbles.
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: BarkBubbleComponent.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``absolute_location`` (bool):  [Read-Write] If RelativeLocation should be considered relative to the world, rather than the parent
    - ``absolute_rotation`` (bool):  [Read-Write] If RelativeRotation should be considered relative to the world, rather than the parent
    - ``absolute_scale`` (bool):  [Read-Write] If RelativeScale3D should be considered relative to the world, rather than the parent
    - ``asset_user_data`` (Array[AssetUserData]):  [Read-Write] Array of user data stored with the component
    - ``auto_activate`` (bool):  [Read-Write] Whether the component is activated at creation or must be explicitly activated.
    - ``background_color`` (LinearColor):  [Read-Write] Background color (with alpha for transparency).
    - ``bubble_socket_name`` (Name):  [Read-Write] Socket or bone name to attach the bubble to (e.g. "head"). Leave empty for actor origin + HeightOffset.
    - ``bubble_width`` (float):  [Read-Write] Max width of the bubble before text wraps.
    - ``can_ever_affect_navigation`` (bool):  [Read-Write] Whether this component can potentially influence navigation
    - ``clamp_to_viewport`` (bool):  [Read-Write] If true (default), the bubble is clamped to stay within the camera
      viewport so it never flies off-screen. Applies in screen-space mode.
    - ``component_tags`` (Array[Name]):  [Read-Write] Array of tags that can be used for grouping and categorizing. Can also be accessed from scripting.
    - ``detail_mode`` (DetailMode):  [Read-Write] If detail mode is >= system detail mode, primitive won't be rendered.
    - ``dialogue_line_duration`` (float):  [Read-Write] Duration for dialogue lines (may differ from bark duration).
      Set to 0 to use the same DisplayDuration as barks.
    - ``display_duration`` (float):  [Read-Write] How long the speech bubble stays visible (seconds).
    - ``editable_when_inherited`` (bool):  [Read-Write] True if this component can be modified when it was inherited from a parent actor class
    - ``face_camera`` (bool):  [Read-Write] If true, the bubble rotates to always face the active camera (billboard).
      Ideal for 3D games. Disable for 2D games or fixed-camera setups where
      the bubble should stay at a fixed orientation.
    - ``font_size`` (int32):  [Read-Write] Font size for the bark text.
    - ``height_offset`` (float):  [Read-Write] Vertical offset from the attach point.
    - ``hidden_in_game`` (bool):  [Read-Write] Whether to hide the primitive in game, if the primitive is Visible.
    - ``is_editor_only`` (bool):  [Read-Write] If true, the component will be excluded from non-editor builds
    - ``mobility`` (ComponentMobility):  [Read-Write] How often this component is allowed to move, used to make various optimizations. Only safe to set in constructor.
    - ``on_component_activated`` (ActorComponentActivatedSignature):  [Read-Write] Called when the component has been activated, with parameter indicating if it was from a reset
    - ``on_component_deactivated`` (ActorComponentDeactivateSignature):  [Read-Write] Called when the component has been deactivated
    - ``physics_volume_changed_delegate`` (PhysicsVolumeChanged):  [Read-Write] Delegate that will be called when PhysicsVolume has been changed *
    - ``primary_component_tick`` (ActorComponentTickFunction):  [Read-Write] Main tick function for the Component
    - ``relative_location`` (Vector):  [Read-Write] Location of the component relative to its parent
    - ``relative_rotation`` (Rotator):  [Read-Write] Rotation of the component relative to its parent
    - ``relative_scale3d`` (Vector):  [Read-Write] Non-uniform scaling of the component relative to its parent.
      Note that scaling is always applied in local space (no shearing etc)
    - ``replicate_using_registered_sub_object_list`` (bool):  [Read-Write] When true the replication system will only replicate the registered subobjects list
      When false the replication system will instead call the virtual ReplicateSubObjects() function where the subobjects need to be manually replicated.
    - ``replicates`` (bool):  [Read-Write] Is this component currently replicating? Should the network code consider it for replication? Owning Actor must be replicating first!
    - ``should_update_physics_volume`` (bool):  [Read-Write] Whether or not the cached PhysicsVolume this component overlaps should be updated when the component is moved.
      see: GetPhysicsVolume()
    - ``show_dialogue_lines`` (bool):  [Read-Write] If true, NPC dialogue lines from a sibling DialogueRunnerComponent
      are also displayed in this speech bubble (filtered by speaker name).
    - ``speaker_name`` (Name):  [Read-Write] The speaker name that this bubble represents.
      Only dialogue lines matching this speaker are shown.
      Leave empty to auto-detect from the actor's name.
    - ``text_color`` (LinearColor):  [Read-Write] Text color.
    - ``two_sided`` (bool):  [Read-Write] If true, the bubble renders double-sided so it is visible from behind.
      Useful for 2D games or fixed-camera setups where bFaceCamera is off.
    - ``use_attach_parent_bound`` (bool):  [Read-Write] If true, this component uses its parents bounds when attached.
      This can be a significant optimization with many components attached together.
    - ``use_world_space`` (bool):  [Read-Write] If true, the bubble renders in world space with proper depth occlusion.
      Characters and objects in front will obscure the bubble.
      If false (default), the bubble always renders on top in screen space.
    - ``viewport_edge_margin`` (float):  [Read-Write] Margin in pixels from the screen edge when clamping.
    - ``visible`` (bool):  [Read-Write] Whether to completely draw the primitive; if false, the primitive is not drawn, does not cast a shadow.
    """
    @property
    def display_duration(self) -> float:
        r"""
        (float):  [Read-Write] How long the speech bubble stays visible (seconds).
        """
        ...
    @display_duration.setter
    def display_duration(self, value: float) -> None:
        ...
    @property
    def height_offset(self) -> float:
        r"""
        (float):  [Read-Write] Vertical offset from the attach point.
        """
        ...
    @height_offset.setter
    def height_offset(self, value: float) -> None:
        ...
    @property
    def bubble_socket_name(self) -> Name:
        r"""
        (Name):  [Read-Write] Socket or bone name to attach the bubble to (e.g. "head"). Leave empty for actor origin + HeightOffset.
        """
        ...
    @bubble_socket_name.setter
    def bubble_socket_name(self, value: Name) -> None:
        ...
    @property
    def font_size(self) -> int:
        r"""
        (int32):  [Read-Write] Font size for the bark text.
        """
        ...
    @font_size.setter
    def font_size(self, value: int) -> None:
        ...
    @property
    def text_color(self) -> LinearColor:
        r"""
        (LinearColor):  [Read-Write] Text color.
        """
        ...
    @text_color.setter
    def text_color(self, value: LinearColor) -> None:
        ...
    @property
    def background_color(self) -> LinearColor:
        r"""
        (LinearColor):  [Read-Write] Background color (with alpha for transparency).
        """
        ...
    @background_color.setter
    def background_color(self, value: LinearColor) -> None:
        ...
    @property
    def bubble_width(self) -> float:
        r"""
        (float):  [Read-Write] Max width of the bubble before text wraps.
        """
        ...
    @bubble_width.setter
    def bubble_width(self, value: float) -> None:
        ...
    @property
    def clamp_to_viewport(self) -> bool:
        r"""
        (bool):  [Read-Write] If true (default), the bubble is clamped to stay within the camera
        viewport so it never flies off-screen. Applies in screen-space mode.
        """
        ...
    @clamp_to_viewport.setter
    def clamp_to_viewport(self, value: bool) -> None:
        ...
    @property
    def viewport_edge_margin(self) -> float:
        r"""
        (float):  [Read-Write] Margin in pixels from the screen edge when clamping.
        """
        ...
    @viewport_edge_margin.setter
    def viewport_edge_margin(self, value: float) -> None:
        ...
    @property
    def use_world_space(self) -> bool:
        r"""
        (bool):  [Read-Write] If true, the bubble renders in world space with proper depth occlusion.
        Characters and objects in front will obscure the bubble.
        If false (default), the bubble always renders on top in screen space.
        """
        ...
    @use_world_space.setter
    def use_world_space(self, value: bool) -> None:
        ...
    @property
    def face_camera(self) -> bool:
        r"""
        (bool):  [Read-Write] If true, the bubble rotates to always face the active camera (billboard).
        Ideal for 3D games. Disable for 2D games or fixed-camera setups where
        the bubble should stay at a fixed orientation.
        """
        ...
    @face_camera.setter
    def face_camera(self, value: bool) -> None:
        ...
    @property
    def two_sided(self) -> bool:
        r"""
        (bool):  [Read-Write] If true, the bubble renders double-sided so it is visible from behind.
        Useful for 2D games or fixed-camera setups where bFaceCamera is off.
        """
        ...
    @two_sided.setter
    def two_sided(self, value: bool) -> None:
        ...
    @property
    def show_dialogue_lines(self) -> bool:
        r"""
        (bool):  [Read-Write] If true, NPC dialogue lines from a sibling DialogueRunnerComponent
        are also displayed in this speech bubble (filtered by speaker name).
        """
        ...
    @show_dialogue_lines.setter
    def show_dialogue_lines(self, value: bool) -> None:
        ...
    @property
    def speaker_name(self) -> Name:
        r"""
        (Name):  [Read-Write] The speaker name that this bubble represents.
        Only dialogue lines matching this speaker are shown.
        Leave empty to auto-detect from the actor's name.
        """
        ...
    @speaker_name.setter
    def speaker_name(self, value: Name) -> None:
        ...
    @property
    def dialogue_line_duration(self) -> float:
        r"""
        (float):  [Read-Write] Duration for dialogue lines (may differ from bark duration).
        Set to 0 to use the same DisplayDuration as barks.
        """
        ...
    @dialogue_line_duration.setter
    def dialogue_line_duration(self, value: float) -> None:
        ...
    def show_bubble(self, text: Text, duration: float = 0.000000) -> None:
        r"""
        x.show_bubble(text, duration=0.000000) -> None
        Manually show a message in the bubble.
        
        Args:
            text (Text): 
            duration (float):
        """
        ...
    def hide_bubble(self) -> None:
        r"""
        x.hide_bubble() -> None
        Manually hide the bubble.
        """
        ...

class BarkComponent(ActorComponent):
    r"""
    Attach to any NPC actor to give it ambient bark dialogue.
    
    Barks fire automatically via proximity, narrative events, or manual calls.
    Barks are suppressed while any DialogueRunnerComponent on the same actor
    (or the player) is actively running a conversation.
    
    Bind OnBarkPlayed in Blueprint to display speech bubbles, subtitles, or
    trigger animations when a bark fires.
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: BarkComponent.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``asset_user_data`` (Array[AssetUserData]):  [Read-Write] Array of user data stored with the component
    - ``attenuation_overrides`` (SoundAttenuationSettings):  [Read-Write] Inline attenuation settings. Only used when bOverrideAttenuation is true.
    - ``auto_activate`` (bool):  [Read-Write] Whether the component is activated at creation or must be explicitly activated.
    - ``auto_play_sound`` (bool):  [Read-Write] If true, plays the entry's Sound automatically via PlaySoundAtLocation.
    - ``bark_attenuation`` (SoundAttenuation):  [Read-Write] Sound attenuation asset for bark audio. Controls how bark sounds
      fade with distance. Ignored if bOverrideAttenuation is true.
    - ``bark_sets`` (Array[BarkSet]):  [Read-Write] The bark set(s) this component draws from.
    - ``can_ever_affect_navigation`` (bool):  [Read-Write] Whether this component can potentially influence navigation
    - ``component_tags`` (Array[Name]):  [Read-Write] Array of tags that can be used for grouping and categorizing. Can also be accessed from scripting.
    - ``editable_when_inherited`` (bool):  [Read-Write] True if this component can be modified when it was inherited from a parent actor class
    - ``is_editor_only`` (bool):  [Read-Write] If true, the component will be excluded from non-editor builds
    - ``on_bark_played`` (OnBarkPlayed):  [Read-Write] Fires whenever a bark is successfully played.
      Bind this in Blueprint to show speech bubbles, subtitles, or trigger animations.
      The Info struct contains the text, optional sound, priority, and source actor.
    - ``on_component_activated`` (ActorComponentActivatedSignature):  [Read-Write] Called when the component has been activated, with parameter indicating if it was from a reset
    - ``on_component_deactivated`` (ActorComponentDeactivateSignature):  [Read-Write] Called when the component has been deactivated
    - ``override_attenuation`` (bool):  [Read-Write] If true, uses the inline AttenuationOverrides instead of BarkAttenuation asset.
    - ``primary_component_tick`` (ActorComponentTickFunction):  [Read-Write] Main tick function for the Component
    - ``proximity_check_interval`` (float):  [Read-Write] How often (seconds) to check player distance.
    - ``proximity_cooldown`` (float):  [Read-Write] Minimum seconds between proximity-triggered barks.
    - ``proximity_radius`` (float):  [Read-Write] Distance (in units) at which proximity barks trigger.
    - ``replicate_using_registered_sub_object_list`` (bool):  [Read-Write] When true the replication system will only replicate the registered subobjects list
      When false the replication system will instead call the virtual ReplicateSubObjects() function where the subobjects need to be manually replicated.
    - ``replicates`` (bool):  [Read-Write] Is this component currently replicating? Should the network code consider it for replication? Owning Actor must be replicating first!
    - ``suppress_during_dialogue`` (bool):  [Read-Write] If true, barks are suppressed while any DialogueRunnerComponent on this
      actor or the player's pawn is actively running a conversation.
    - ``use_proximity_trigger`` (bool):  [Read-Write] Enable automatic bark firing when the player enters proximity.
    """
    @property
    def bark_sets(self) -> Array[BarkSet]:
        r"""
        (Array[BarkSet]):  [Read-Write] The bark set(s) this component draws from.
        """
        ...
    @bark_sets.setter
    def bark_sets(self, value: Array[BarkSet]) -> None:
        ...
    @property
    def auto_play_sound(self) -> bool:
        r"""
        (bool):  [Read-Write] If true, plays the entry's Sound automatically via PlaySoundAtLocation.
        """
        ...
    @auto_play_sound.setter
    def auto_play_sound(self, value: bool) -> None:
        ...
    @property
    def bark_attenuation(self) -> SoundAttenuation:
        r"""
        (SoundAttenuation):  [Read-Write] Sound attenuation asset for bark audio. Controls how bark sounds
        fade with distance. Ignored if bOverrideAttenuation is true.
        """
        ...
    @bark_attenuation.setter
    def bark_attenuation(self, value: SoundAttenuation) -> None:
        ...
    @property
    def override_attenuation(self) -> bool:
        r"""
        (bool):  [Read-Write] If true, uses the inline AttenuationOverrides instead of BarkAttenuation asset.
        """
        ...
    @override_attenuation.setter
    def override_attenuation(self, value: bool) -> None:
        ...
    @property
    def attenuation_overrides(self) -> SoundAttenuationSettings:
        r"""
        (SoundAttenuationSettings):  [Read-Write] Inline attenuation settings. Only used when bOverrideAttenuation is true.
        """
        ...
    @attenuation_overrides.setter
    def attenuation_overrides(self, value: SoundAttenuationSettings) -> None:
        ...
    @property
    def use_proximity_trigger(self) -> bool:
        r"""
        (bool):  [Read-Write] Enable automatic bark firing when the player enters proximity.
        """
        ...
    @use_proximity_trigger.setter
    def use_proximity_trigger(self, value: bool) -> None:
        ...
    @property
    def proximity_radius(self) -> float:
        r"""
        (float):  [Read-Write] Distance (in units) at which proximity barks trigger.
        """
        ...
    @proximity_radius.setter
    def proximity_radius(self, value: float) -> None:
        ...
    @property
    def proximity_check_interval(self) -> float:
        r"""
        (float):  [Read-Write] How often (seconds) to check player distance.
        """
        ...
    @proximity_check_interval.setter
    def proximity_check_interval(self, value: float) -> None:
        ...
    @property
    def proximity_cooldown(self) -> float:
        r"""
        (float):  [Read-Write] Minimum seconds between proximity-triggered barks.
        """
        ...
    @proximity_cooldown.setter
    def proximity_cooldown(self, value: float) -> None:
        ...
    @property
    def suppress_during_dialogue(self) -> bool:
        r"""
        (bool):  [Read-Write] If true, barks are suppressed while any DialogueRunnerComponent on this
        actor or the player's pawn is actively running a conversation.
        """
        ...
    @suppress_during_dialogue.setter
    def suppress_during_dialogue(self, value: bool) -> None:
        ...
    @property
    def on_bark_played(self) -> OnBarkPlayed:
        r"""
        (OnBarkPlayed):  [Read-Write] Fires whenever a bark is successfully played.
        Bind this in Blueprint to show speech bubbles, subtitles, or trigger animations.
        The Info struct contains the text, optional sound, priority, and source actor.
        """
        ...
    @on_bark_played.setter
    def on_bark_played(self, value: OnBarkPlayed) -> None:
        ...
    def try_play_bark_with_tags(self, world_context_tags: GameplayTagContainer) -> Optional[Text]:
        r"""
        x.try_play_bark_with_tags(world_context_tags) -> Text or None
        Attempt to play a bark with explicit world context tags.
        
        Args:
            world_context_tags (GameplayTagContainer): 
        
        Returns:
            Text or None: 
        
            out_text (Text):
        """
        ...
    def try_play_bark(self) -> Optional[Text]:
        r"""
        x.try_play_bark() -> Text or None
        Attempt to play a bark. Automatically reads world context tags from NarrativeStateSubsystem.
        Returns false if suppressed by dialogue, no entry eligible, or on cooldown.
        
        Returns:
            Text or None: 
        
            out_text (Text):
        """
        ...
    def reset_all_barks(self) -> None:
        r"""
        x.reset_all_barks() -> None
        Resets all play counts and cooldowns across every assigned BarkSet.
        """
        ...
    def is_suppressed(self) -> bool:
        r"""
        x.is_suppressed() -> bool
        Returns true if barks are currently suppressed (dialogue is active).
        
        Returns:
            bool:
        """
        ...

class BarkSet(DataAsset):
    r"""
    Bark Set
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: BarkSet.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``context_tags`` (GameplayTagContainer):  [Read-Write] World context tags required for any entry in this set to be eligible.
    - ``entries`` (Array[NB_BarkEntry]):  [Read-Write]
    - ``speaker`` (Name):  [Read-Write] The speaker/character who delivers these barks. Used for TTS voice generation.
    - ``trigger_event_key`` (Name):  [Read-Write] If set, this bark set auto-fires when the NarrativeEventSubsystem
      broadcasts an event with this name. Leave None for manual-only barks.
    """
    @property
    def speaker(self) -> Name:
        r"""
        (Name):  [Read-Only] The speaker/character who delivers these barks. Used for TTS voice generation.
        """
        ...
    @property
    def context_tags(self) -> GameplayTagContainer:
        r"""
        (GameplayTagContainer):  [Read-Only] World context tags required for any entry in this set to be eligible.
        """
        ...
    @property
    def trigger_event_key(self) -> Name:
        r"""
        (Name):  [Read-Only] If set, this bark set auto-fires when the NarrativeEventSubsystem
        broadcasts an event with this name. Leave None for manual-only barks.
        """
        ...
    @property
    def entries(self) -> Array[NB_BarkEntry]:
        r"""
        (Array[NB_BarkEntry]):  [Read-Only]
        """
        ...

class DialogueUIManager(Object):
    r"""
    Blueprint-accessible wrapper around the Slate Dialogue UI.
    Handles showing/hiding and temporarily locking player input.
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: DialogueUIManager.h
    
    """
    def show_dialogue(self, runner: DialogueRunnerComponent) -> None:
        r"""
        x.show_dialogue(runner) -> None
        Show the dialogue panel and bind it to a Dialogue Runner component
        
        Args:
            runner (DialogueRunnerComponent):
        """
        ...
    def initialize(self, player_controller: PlayerController) -> None:
        r"""
        x.initialize(player_controller) -> None
        Initialize the UI manager with an owning PlayerController
        
        Args:
            player_controller (PlayerController):
        """
        ...
    def hide_dialogue(self) -> None:
        r"""
        x.hide_dialogue() -> None
        Hide the dialogue panel and clean up
        """
        ...

class NarrativeActionSubsystem(TickableWorldSubsystem):
    r"""
    Narrative Action Subsystem
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeActions.h
    
    """
    @classmethod
    def run_narrative_script(cls, world_context_object: Object, script: str, on_done: NarrativeActionsDone) -> None:
        r"""
        X.run_narrative_script(world_context_object, script, on_done) -> None
        ── Blueprint helpers ──
        
        Args:
            world_context_object (Object): 
            script (str): 
            on_done (NarrativeActionsDone):
        """
        ...
    @classmethod
    def play_animation_on_actor(cls, world_context_object: Object, who: Actor, animation: AnimationAsset, rate: float, event_name: Name, event_time: float, on_done: NarrativeActionsDone) -> None:
        r"""
        X.play_animation_on_actor(world_context_object, who, animation, rate, event_name, event_time, on_done) -> None
        Play a montage / sequence on Who's skeletal mesh; optionally fire a named narrative event at EventTime.
        
        Args:
            world_context_object (Object): 
            who (Actor): 
            animation (AnimationAsset): 
            rate (float): 
            event_name (Name): 
            event_time (float): 
            on_done (NarrativeActionsDone):
        """
        ...
    @classmethod
    def move_actor_to(cls, world_context_object: Object, who: Actor, target: Actor, radius: float, on_done: NarrativeActionsDone) -> None:
        r"""
        X.move_actor_to(world_context_object, who, target, radius, on_done) -> None
        Walk Who toward Target until within Radius (straight line; stops on timeout or when blocked).
        
        Args:
            world_context_object (Object): 
            who (Actor): 
            target (Actor): 
            radius (float): 
            on_done (NarrativeActionsDone):
        """
        ...
    @classmethod
    def is_busy(cls, world_context_object: Object) -> bool:
        r"""
        X.is_busy(world_context_object) -> bool
        True while any run is in progress.
        
        Args:
            world_context_object (Object): 
        
        Returns:
            bool:
        """
        ...
    @classmethod
    def face_actor_to(cls, world_context_object: Object, who: Actor, target: Actor, seconds: float, on_done: NarrativeActionsDone) -> None:
        r"""
        X.face_actor_to(world_context_object, who, target, seconds, on_done) -> None
        Turn Who to face (point at) Target.
        
        Args:
            world_context_object (Object): 
            who (Actor): 
            target (Actor): 
            seconds (float): 
            on_done (NarrativeActionsDone):
        """
        ...

class NarrativeDebugHUDComponent(ActorComponent):
    r"""
    NarrativeDebugHUDComponent
    
    Drop-in ActorComponent that overlays a tabbed debug panel showing:
      - Quest states   (active / completed / failed / abandoned)
      - Variable store  (bools, ints, floats, strings, gameplay tags)
      - Event log       (scrolling real-time feed of narrative events)
    
    Each panel can be toggled independently via Blueprint-exposed booleans.
    Attach to your PlayerController, HUD, or any actor — the widget is added
    to the first local player's viewport overlay.
    
    Designed as a base class: override the virtual Rebuild* helpers in C++,
    or subclass in Blueprint and bind to OnPanelRebuilt for custom styling.
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeDebugHUDComponent.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``asset_user_data`` (Array[AssetUserData]):  [Read-Write] Array of user data stored with the component
    - ``auto_activate`` (bool):  [Read-Write] Whether the component is activated at creation or must be explicitly activated.
    - ``background_opacity`` (float):  [Read-Write] Background opacity for the debug panel.
    - ``can_ever_affect_navigation`` (bool):  [Read-Write] Whether this component can potentially influence navigation
    - ``component_tags`` (Array[Name]):  [Read-Write] Array of tags that can be used for grouping and categorizing. Can also be accessed from scripting.
    - ``editable_when_inherited`` (bool):  [Read-Write] True if this component can be modified when it was inherited from a parent actor class
    - ``hud_visible`` (bool):  [Read-Write] Master visibility toggle. Turn off to hide the entire overlay.
    - ``is_editor_only`` (bool):  [Read-Write] If true, the component will be excluded from non-editor builds
    - ``max_event_log_entries`` (int32):  [Read-Write] Max number of events in the rolling log.
    - ``on_component_activated`` (ActorComponentActivatedSignature):  [Read-Write] Called when the component has been activated, with parameter indicating if it was from a reset
    - ``on_component_deactivated`` (ActorComponentDeactivateSignature):  [Read-Write] Called when the component has been deactivated
    - ``primary_component_tick`` (ActorComponentTickFunction):  [Read-Write] Main tick function for the Component
    - ``replicate_using_registered_sub_object_list`` (bool):  [Read-Write] When true the replication system will only replicate the registered subobjects list
      When false the replication system will instead call the virtual ReplicateSubObjects() function where the subobjects need to be manually replicated.
    - ``replicates`` (bool):  [Read-Write] Is this component currently replicating? Should the network code consider it for replication? Owning Actor must be replicating first!
    - ``show_events`` (bool):  [Read-Write] Enable the Event Log tab.
    - ``show_quests`` (bool):  [Read-Write] Enable the Quest States tab.
    - ``show_variables`` (bool):  [Read-Write] Enable the Variables tab (bools, ints, floats, strings, tags).
    """
    @property
    def show_quests(self) -> bool:
        r"""
        (bool):  [Read-Write] Enable the Quest States tab.
        """
        ...
    @show_quests.setter
    def show_quests(self, value: bool) -> None:
        ...
    @property
    def show_variables(self) -> bool:
        r"""
        (bool):  [Read-Write] Enable the Variables tab (bools, ints, floats, strings, tags).
        """
        ...
    @show_variables.setter
    def show_variables(self, value: bool) -> None:
        ...
    @property
    def show_events(self) -> bool:
        r"""
        (bool):  [Read-Write] Enable the Event Log tab.
        """
        ...
    @show_events.setter
    def show_events(self, value: bool) -> None:
        ...
    @property
    def max_event_log_entries(self) -> int:
        r"""
        (int32):  [Read-Write] Max number of events in the rolling log.
        """
        ...
    @max_event_log_entries.setter
    def max_event_log_entries(self, value: int) -> None:
        ...
    @property
    def hud_visible(self) -> bool:
        r"""
        (bool):  [Read-Write] Master visibility toggle. Turn off to hide the entire overlay.
        """
        ...
    @hud_visible.setter
    def hud_visible(self, value: bool) -> None:
        ...
    @property
    def background_opacity(self) -> float:
        r"""
        (float):  [Read-Write] Background opacity for the debug panel.
        """
        ...
    @background_opacity.setter
    def background_opacity(self, value: float) -> None:
        ...
    def set_hud_visible(self, visible: bool) -> None:
        r"""
        x.set_hud_visible(visible) -> None
        Toggle overall visibility.
        
        Args:
            visible (bool):
        """
        ...
    def refresh_hud(self) -> None:
        r"""
        x.refresh_hud() -> None
        Force a rebuild of all visible panels. Called automatically on data changes.
        """
        ...

class NarrativeEventSubsystem(GameInstanceSubsystem):
    r"""
    Game-instance subsystem that fans out named narrative events to any
    listener (Blueprint OnEvent binding, C++ AddDynamic, or a Python
    script that hooks the delegate via `unreal.NarrativeEventSubsystem`).
    
    Payload is a free-form `TMap<FName, FString>` so authors can attach
    whatever context each event needs without requiring a new USTRUCT.
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeEventSubsystem.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``on_event`` (OnNarrativeEvent):  [Read-Write] Fires every time `BroadcastEvent` is called. Bind in Blueprint
      (Event Graph → Assign On Event) or in C++ via AddDynamic.
    """
    @property
    def on_event(self) -> OnNarrativeEvent:
        r"""
        (OnNarrativeEvent):  [Read-Write] Fires every time `BroadcastEvent` is called. Bind in Blueprint
        (Event Graph → Assign On Event) or in C++ via AddDynamic.
        """
        ...
    @on_event.setter
    def on_event(self, value: OnNarrativeEvent) -> None:
        ...
    def broadcast_event(self, name: Name, payload: NB_EventPayload) -> None:
        r"""
        x.broadcast_event(name, payload) -> None
        Broadcast a named narrative event with a free-form payload.
        
        Args:
            name (Name): 
            payload (NB_EventPayload):
        """
        ...

class NarrativeGameContext(DataAsset):
    r"""
    The creative bible for your game/story.
    One global context is auto-detected. Multiple contexts are supported —
    the AI dialogue generator will offer a smart picker.
    
    Create via: Right-click in Content Browser → Narrative → Game Context
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeGameContext.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``characters`` (Array[NB_CharacterEntry]):  [Read-Write] ── Characters ────────────────────────────────────────────────────────────
    - ``events`` (Array[NB_EventEntry]):  [Read-Write] Key plot events and story beats — what happens and why it matters.
    - ``factions`` (Array[NB_FactionEntry]):  [Read-Write] ── Factions ──────────────────────────────────────────────────────────────
    - ``game_title`` (str):  [Read-Write] Name of your game or story.
    - ``genre`` (str):  [Read-Write] Genre — e.g. "Steampunk Spy Thriller", "High Fantasy", "Sci-Fi Western"
    - ``glossary`` (Array[NB_GlossaryEntry]):  [Read-Write] ── Glossary ──────────────────────────────────────────────────────────────
    - ``is_global`` (bool):  [Read-Write] Mark as global — auto-used when no context is explicitly selected.
    - ``key_lore`` (str):  [Read-Write] Key world rules the AI must respect — magic systems, tech levels,
      political structures, anything that affects how characters speak and act.
    - ``locations`` (Array[NB_LocationEntry]):  [Read-Write] Key locations in the world — places where scenes, events, and dialogue happen.
    - ``scenes`` (Array[NB_SceneEntry]):  [Read-Write] Self-contained dramatic units. Each scene carries enough context to
      generate a full game sequence: conversations, barks, quests, camera
      directives. The AI book processor extracts these automatically.
    - ``setting`` (str):  [Read-Write] Where and when the story takes place.
    - ``world_tone`` (NB_WorldTone):  [Read-Write] Overall tone of the world and its dialogue.
    """
    @property
    def setting(self) -> str:
        r"""
        (str):  [Read-Only] Where and when the story takes place.
        """
        ...

class NarrativeInspectSubsystem(WorldSubsystem):
    r"""
    Tracks the active inspect view for the world so game code (for example a player controller's
    Interact handler) can step out of it with the same key that is normally used to interact.
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeInspectCamera.h
    
    """
    @classmethod
    def request_exit(cls, world_context_object: Object) -> bool:
        r"""
        X.request_exit(world_context_object) -> bool
        If an inspect view is active, ask it to exit and return true so the caller can swallow the key
        press. Returns true even while the exit arm delay is running (the press is still consumed).
        
        Args:
            world_context_object (Object): 
        
        Returns:
            bool:
        """
        ...
    @classmethod
    def is_inspecting(cls, world_context_object: Object) -> bool:
        r"""
        X.is_inspecting(world_context_object) -> bool
        True while any inspect camera is active (entering, held or blending out).
        
        Args:
            world_context_object (Object): 
        
        Returns:
            bool:
        """
        ...

class NarrativeLevelTransition(Actor):
    r"""
    Level transition volume. Walk the player into it and, if the optional gate passes, travel to
    another level and arrive at a PlayerStart whose "Player Start Tag" matches TargetSpawnTag.
    
     - Place one in each level at every exit (door, road edge, airship ramp...).
     - Pair it with an APlayerStart in the destination level; set that PlayerStart's tag to the
       same value as TargetSpawnTag (e.g. "FromFarmhouseDoor").
     - Optional gate: RequiredBoolKey is read from UNarrativeStateSubsystem (the same store that
       quest items / pickups write to), so a quest can lock an exit until its flag is set.
    
    Works for any number of levels - there is no central table to maintain.
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeLevelTransition.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``actor_guid`` (Guid):  [Read-Write] The GUID for this actor.
      
      Note: Don't use VisibleAnywhere here to avoid getting the CPF_Edit flag and get this property reset when resetting to defaults.
            See FActorDetails::AddActorCategory and EditorUtilities::CopySingleProperty for details.
    - ``allow_tick_before_begin_play`` (bool):  [Read-Write] Whether we allow this Actor to tick before it receives the BeginPlay event.
      Normally we don't tick actors until after BeginPlay; this setting allows this behavior to be overridden.
      This Actor must be able to tick for this setting to be relevant.
    - ``always_relevant`` (bool):  [Read-Write] Always relevant for network (overrides bOnlyRelevantToOwner).
    - ``arm_delay_seconds`` (float):  [Read-Write] Ignore overlaps for this long after BeginPlay so spawning inside a volume can't ping-pong.
    - ``async_physics_tick_enabled`` (bool):  [Read-Write] Whether to use use the async physics tick with this actor.
    - ``auto_destroy_when_finished`` (bool):  [Read-Write] If true then destroy self when "finished", meaning all relevant components report that they are done and no timelines or timers are in flight.
    - ``auto_receive_input`` (AutoReceiveInput):  [Read-Write] Automatically registers this actor to receive input from a player.
    - ``block_input`` (bool):  [Read-Write] If true, all input on the stack below this actor will not be considered
    - ``blocked_message`` (Text):  [Read-Write] Shown when the player walks into a locked exit.
    - ``call_pre_replication`` (bool):  [Read-Write]
    - ``call_pre_replication_for_replay`` (bool):  [Read-Write]
    - ``can_be_damaged`` (bool):  [Read-Write] Whether this actor can take damage. Must be true for damage events (e.g. ReceiveDamage()) to be called.
      see: https://www.unrealengine.com/blog/damage-in-ue4
      see: TakeDamage(), ReceiveDamage()
    - ``can_be_in_cluster`` (bool):  [Read-Write] If true, this actor can be put inside of a GC Cluster to improve Garbage Collection performance
    - ``content_bundle_guid`` (Guid):  [Read-Write] The GUID for this actor's content bundle.
    - ``custom_time_dilation`` (float):  [Read-Write] Allow each actor to run at a different time speed. The DeltaTime for a frame is multiplied by the global TimeDilation (in WorldSettings) and this CustomTimeDilation for this actor's tick.
    - ``data_layer_assets`` (Array[DataLayerAsset]):  [Read-Write]
    - ``data_layers`` (Array[ActorDataLayer]):  [Read-Only] DataLayers the actor belongs to.
    - ``debug_label`` (str):  [Read-Write] Optional label, used in logs and the debug text.
    - ``default_update_overlaps_method_during_level_streaming`` (ActorUpdateOverlapsMethod):  [Read-Only] Default value taken from config file for this class when 'UseConfigDefault' is chosen for
      'UpdateOverlapsMethodDuringLevelStreaming'. This allows a default to be chosen per class in the matching config.
      For example, for Actor it could be specified in DefaultEngine.ini as:
      
      [/Script/Engine.Actor]
      DefaultUpdateOverlapsMethodDuringLevelStreaming = OnlyUpdateMovable
      
      Another subclass could set their default to something different, such as:
      
      [/Script/Engine.BlockingVolume]
      DefaultUpdateOverlapsMethodDuringLevelStreaming = NeverUpdate
      see: UpdateOverlapsMethodDuringLevelStreaming
    - ``enable_auto_lod_generation`` (bool):  [Read-Write] Whether this actor should be considered or not during HLOD generation.
    - ``enabled`` (bool):  [Read-Write] Master switch - lets Blueprints/Sequencer unlock an exit at the right story beat.
    - ``fade_seconds`` (float):  [Read-Write] Seconds the camera fades to black before travelling.
    - ``find_camera_component_when_view_target`` (bool):  [Read-Write] If true, this actor should search for an owned camera component to view through when used as a view target.
    - ``generate_overlap_events_during_level_streaming`` (bool):  [Read-Write] If true, this actor will generate overlap Begin/End events when spawned as part of level streaming, which includes initial level load.
      You might enable this is in the case where a streaming level loads around an actor and you want Begin/End overlap events to trigger.
      see: UpdateOverlapsMethodDuringLevelStreaming
    - ``hidden`` (bool):  [Read-Write] Allows us to only see this Actor in the Editor, and not in the actual game.
      see: SetActorHiddenInGame()
    - ``hlod_layer`` (HLODLayer):  [Read-Write] The UHLODLayer in which this actor should be included.
    - ``ignores_origin_shifting`` (bool):  [Read-Write] Whether this actor should not be affected by world origin shifting.
    - ``initial_life_span`` (float):  [Read-Write] How long this Actor lives before dying, 0=forever. Note this is the INITIAL value and should not be modified once play has begun.
    - ``input_priority`` (int32):  [Read-Write] The priority of this input component when pushed in to the stack.
    - ``instigator`` (Pawn):  [Read-Write] Pawn responsible for damage and other gameplay events caused by this actor.
    - ``is_editor_only_actor`` (bool):  [Read-Write] Whether this actor is editor-only. Use with care, as if this actor is referenced by anything else that reference will be NULL in cooked builds
    - ``is_spatially_loaded`` (bool):  [Read-Write] Determine if this actor is spatially loaded when placed in a partitioned world.
           If true, this actor will be loaded when in the range of any streaming sources and if (1) in no data layers, or (2) one or more of its data layers are enabled.
           If false, this actor will be loaded if (1) in no data layers, or (2) one or more of its data layers are enabled.
    - ``layers`` (Array[Name]):  [Read-Write] Layers the actor belongs to.  This is outside of the editoronly data to allow hiding of LD-specified layers at runtime for profiling.
    - ``min_net_update_frequency`` (float):  [Read-Write] Used to determine what rate to throttle down to when replicated properties are changing infrequently
    - ``net_cull_distance_squared`` (float):  [Read-Write] Square of the max distance from the client's viewpoint that this actor is relevant and will be replicated.
    - ``net_dormancy`` (NetDormancy):  [Read-Write] Dormancy setting for actor to take itself off of the replication list without being destroyed on clients.
    - ``net_load_on_client`` (bool):  [Read-Write] This actor will be loaded on network clients during map load
    - ``net_priority`` (float):  [Read-Write] Priority for this actor when checking for replication in a low bandwidth or saturated situation, higher priority means it is more likely to replicate
    - ``net_update_frequency`` (float):  [Read-Write] How often (per second) this actor will be considered for replication, used to determine NetUpdateTime
    - ``net_use_owner_relevancy`` (bool):  [Read-Write] If actor has valid Owner, call Owner's IsNetRelevantFor and GetNetPriority
    - ``on_actor_begin_overlap`` (ActorBeginOverlapSignature):  [Read-Write] Called when another actor begins to overlap this actor, for example a player walking into a trigger.
      For events when objects have a blocking collision, for example a player hitting a wall, see 'Hit' events.
      note: Components on both this and the other Actor must have bGenerateOverlapEvents set to true to generate overlap events.
    - ``on_actor_end_overlap`` (ActorEndOverlapSignature):  [Read-Write] Called when another actor stops overlapping this actor.
      note: Components on both this and the other Actor must have bGenerateOverlapEvents set to true to generate overlap events.
    - ``on_actor_hit`` (ActorHitSignature):  [Read-Write] Called when this Actor hits (or is hit by) something solid. This could happen due to things like Character movement, using Set Location with 'sweep' enabled, or physics simulation.
      For events when objects overlap (e.g. walking into a trigger) see the 'Overlap' event.
      note: For collisions during physics simulation to generate hit events, 'Simulation Generates Hit Events' must be enabled.
    - ``on_begin_cursor_over`` (ActorBeginCursorOverSignature):  [Read-Write] Called when the mouse cursor is moved over this actor if mouse over events are enabled in the player controller.
    - ``on_clicked`` (ActorOnClickedSignature):  [Read-Write] Called when the left mouse button is clicked while the mouse is over this actor and click events are enabled in the player controller.
    - ``on_destroyed`` (ActorDestroyedSignature):  [Read-Write] Event triggered when the actor has been explicitly destroyed.
    - ``on_end_cursor_over`` (ActorEndCursorOverSignature):  [Read-Write] Called when the mouse cursor is moved off this actor if mouse over events are enabled in the player controller.
    - ``on_end_play`` (ActorEndPlaySignature):  [Read-Write] Event triggered when the actor is being deleted or removed from a level.
    - ``on_input_touch_begin`` (ActorOnInputTouchBeginSignature):  [Read-Write] Called when a touch input is received over this actor when touch events are enabled in the player controller.
    - ``on_input_touch_end`` (ActorOnInputTouchEndSignature):  [Read-Write] Called when a touch input is received over this component when touch events are enabled in the player controller.
    - ``on_input_touch_enter`` (ActorBeginTouchOverSignature):  [Read-Write] Called when a finger is moved over this actor when touch over events are enabled in the player controller.
    - ``on_input_touch_leave`` (ActorEndTouchOverSignature):  [Read-Write] Called when a finger is moved off this actor when touch over events are enabled in the player controller.
    - ``on_released`` (ActorOnReleasedSignature):  [Read-Write] Called when the left mouse button is released while the mouse is over this actor and click events are enabled in the player controller.
    - ``on_take_any_damage`` (TakeAnyDamageSignature):  [Read-Write] Called when the actor is damaged in any way.
    - ``on_take_point_damage`` (TakePointDamageSignature):  [Read-Write] Called when the actor is damaged by point damage.
    - ``on_take_radial_damage`` (TakeRadialDamageSignature):  [Read-Write] Called when the actor is damaged by radial damage.
    - ``on_transition_blocked`` (OnNarrativeTransitionBlocked):  [Read-Write]
    - ``on_transition_started`` (OnNarrativeTransitionStarted):  [Read-Write] ── Events ────────────────────────────────────────────────────────────────
    - ``only_relevant_to_owner`` (bool):  [Read-Write] If true, this actor is only relevant to its owner. If this flag is changed during play, all non-owner channels would need to be explicitly closed.
    - ``optimize_bp_component_data`` (bool):  [Read-Write] Whether to cook additional data to speed up spawn events at runtime for any Blueprint classes based on this Actor. This option may slightly increase memory usage in a cooked build.
    - ``pivot_offset`` (Vector):  [Read-Write] Local space pivot offset for the actor, only used in the editor
    - ``player_only`` (bool):  [Read-Write] Only player-controlled pawns trigger the transition.
    - ``primary_actor_tick`` (ActorTickFunction):  [Read-Write] Primary Actor tick function, which calls TickActor().
      Tick functions can be configured to control whether ticking is enabled, at what time during a frame the update occurs, and to set up tick dependencies.
      see: https://docs.unrealengine.com/API/Runtime/Engine/Engine/FTickFunction
      see: AddTickPrerequisiteActor(), AddTickPrerequisiteComponent()
    - ``relevant_for_level_bounds`` (bool):  [Read-Write] If true, this actor's component's bounds will be included in the level's
      bounding box unless the Actor's class has overridden IsLevelBoundsRelevant
    - ``remote_role`` (NetRole):  [Read-Only] Describes how much control the remote machine has over the actor.
    - ``replay_rewindable`` (bool):  [Read-Write] If true, this actor will only be destroyed during scrubbing if the replay is set to a time before the actor existed.
      Otherwise, RewindForReplay will be called if we detect the actor needs to be reset.
      Note, this Actor must not be destroyed by gamecode, and RollbackViaDeletion may not be used.
    - ``replicate_movement`` (bool):  [Read-Write] If true, replicate movement/location related properties.
      Actor must also be set to replicate.
      see: SetReplicates()
      see: https://docs.unrealengine.com/InteractiveExperiences/Networking/Actors
    - ``replicate_using_registered_sub_object_list`` (bool):  [Read-Write] When true the replication system will only replicate the registered subobjects and the replicated actor components list
      When false the replication system will instead call the virtual ReplicateSubobjects() function where the subobjects and actor components need to be manually replicated.
    - ``replicated_movement`` (RepMovement):  [Read-Write] Used for replication of our RootComponent's position and velocity
    - ``replicates`` (bool):  [Read-Write] If true, this actor will replicate to remote machines
      see: SetReplicates()
    - ``required_bool_key`` (Name):  [Read-Write] Narrative State bool that must be true (e.g. a quest-complete flag). Leave empty for an always-open exit.
    - ``role`` (NetRole):  [Read-Only] Describes how much control the local machine has over the actor.
    - ``root_component`` (SceneComponent):  [Read-Write] The component that defines the transform (location, rotation, scale) of this Actor in the world, all other components must be attached to this one somehow
    - ``runtime_grid`` (Name):  [Read-Write] Determine in which partition grid this actor will be placed in the partition (if the world is partitioned).
      If None, the decision will be left to the partition.
    - ``spawn_collision_handling_method`` (SpawnActorCollisionHandlingMethod):  [Read-Write] Controls how to handle spawning this actor in a situation where it's colliding with something else. "Default" means AlwaysSpawn here.
    - ``sprite_scale`` (float):  [Read-Write] The scale to apply to any billboard components in editor builds (happens in any WITH_EDITOR build, including non-cooked games).
    - ``tags`` (Array[Name]):  [Read-Write] Array of tags that can be used for grouping and categorizing.
    - ``target_level`` (World):  [Read-Write] Level to load when the player enters this volume.
    - ``target_spawn_tag`` (Name):  [Read-Write] Matches the 'Player Start Tag' of a PlayerStart in the target level.
    - ``trigger`` (BoxComponent):  [Read-Only]
    - ``update_overlaps_method_during_level_streaming`` (ActorUpdateOverlapsMethod):  [Read-Write] Condition for calling UpdateOverlaps() to initialize overlap state when loaded in during level streaming.
      If set to 'UseConfigDefault', the default specified in ini (displayed in 'DefaultUpdateOverlapsMethodDuringLevelStreaming') will be used.
      If overlaps are not initialized, this actor and attached components will not have an initial state of what objects are touching it,
      and overlap events may only come in once one of those objects update overlaps themselves (for example when moving).
      However if an object touching it *does* initialize state, both objects will know about their touching state with each other.
      This can be a potentially large performance savings during level loading and streaming, and is safe if the object and others initially
      overlapping it do not need the overlap state because they will not trigger overlap notifications.
      
      Note that if 'bGenerateOverlapEventsDuringLevelStreaming' is true, overlaps are always updated in this case, but that flag
      determines whether the Begin/End overlap events are triggered.
      see: bGenerateOverlapEventsDuringLevelStreaming, DefaultUpdateOverlapsMethodDuringLevelStreaming, GetUpdateOverlapsMethodDuringLevelStreaming()
    """
    @property
    def target_level(self) -> World:
        r"""
        (World):  [Read-Write] Level to load when the player enters this volume.
        """
        ...
    @target_level.setter
    def target_level(self, value: World) -> None:
        ...
    @property
    def target_spawn_tag(self) -> Name:
        r"""
        (Name):  [Read-Write] Matches the 'Player Start Tag' of a PlayerStart in the target level.
        """
        ...
    @target_spawn_tag.setter
    def target_spawn_tag(self, value: Name) -> None:
        ...
    @property
    def required_bool_key(self) -> Name:
        r"""
        (Name):  [Read-Write] Narrative State bool that must be true (e.g. a quest-complete flag). Leave empty for an always-open exit.
        """
        ...
    @required_bool_key.setter
    def required_bool_key(self, value: Name) -> None:
        ...
    @property
    def blocked_message(self) -> Text:
        r"""
        (Text):  [Read-Write] Shown when the player walks into a locked exit.
        """
        ...
    @blocked_message.setter
    def blocked_message(self, value: Text) -> None:
        ...
    @property
    def enabled(self) -> bool:
        r"""
        (bool):  [Read-Write] Master switch - lets Blueprints/Sequencer unlock an exit at the right story beat.
        """
        ...
    @enabled.setter
    def enabled(self, value: bool) -> None:
        ...
    @property
    def fade_seconds(self) -> float:
        r"""
        (float):  [Read-Write] Seconds the camera fades to black before travelling.
        """
        ...
    @fade_seconds.setter
    def fade_seconds(self, value: float) -> None:
        ...
    @property
    def arm_delay_seconds(self) -> float:
        r"""
        (float):  [Read-Write] Ignore overlaps for this long after BeginPlay so spawning inside a volume can't ping-pong.
        """
        ...
    @arm_delay_seconds.setter
    def arm_delay_seconds(self, value: float) -> None:
        ...
    @property
    def player_only(self) -> bool:
        r"""
        (bool):  [Read-Write] Only player-controlled pawns trigger the transition.
        """
        ...
    @player_only.setter
    def player_only(self, value: bool) -> None:
        ...
    @property
    def debug_label(self) -> str:
        r"""
        (str):  [Read-Write] Optional label, used in logs and the debug text.
        """
        ...
    @debug_label.setter
    def debug_label(self, value: str) -> None:
        ...
    @property
    def on_transition_started(self) -> OnNarrativeTransitionStarted:
        r"""
        (OnNarrativeTransitionStarted):  [Read-Write] ── Events ────────────────────────────────────────────────────────────────
        """
        ...
    @on_transition_started.setter
    def on_transition_started(self, value: OnNarrativeTransitionStarted) -> None:
        ...
    @property
    def on_transition_blocked(self) -> OnNarrativeTransitionBlocked:
        r"""
        (OnNarrativeTransitionBlocked):  [Read-Write]
        """
        ...
    @on_transition_blocked.setter
    def on_transition_blocked(self, value: OnNarrativeTransitionBlocked) -> None:
        ...
    @property
    def trigger(self) -> BoxComponent:
        r"""
        (BoxComponent):  [Read-Only]
        """
        ...
    def trigger_transition(self, instigator_pawn: Pawn) -> bool:
        r"""
        x.trigger_transition(instigator_pawn) -> bool
        Attempt the transition now (also what the overlap calls). Returns true if travel began.
        
        Args:
            instigator_pawn (Pawn): 
        
        Returns:
            bool:
        """
        ...
    @classmethod
    def travel_to_level(cls, world_context_object: Object, target_level: World, spawn_tag: Name) -> None:
        r"""
        X.travel_to_level(world_context_object, target_level, spawn_tag) -> None
        Travel directly (no gate, no fade). Handy from Blueprints / Sequencer event tracks.
        
        Args:
            world_context_object (Object): 
            target_level (World): 
            spawn_tag (Name):
        """
        ...
    def can_transition(self) -> bool:
        r"""
        x.can_transition() -> bool
        True when enabled, a target is set and the gate (if any) passes.
        
        Returns:
            bool:
        """
        ...

class NarrativeQuestSubsystem(GameInstanceSubsystem):
    r"""
    Central quest manager for NarrativeCore.
    Tracks simple quest start / complete / fail / abandon lifecycle events.
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeQuestSubsystem.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``quest_states`` (Map[Name, QuestRuntimeState]):  [Read-Only] Map of active quest states keyed by quest ID
    """
    def start_quest(self, quest_id: Name) -> None:
        r"""
        x.start_quest(quest_id) -> None
        Starts (or restarts) a quest by id
        
        Args:
            quest_id (Name):
        """
        ...
    def get_tracked_quest_ids(self) -> Array[Name]:
        r"""
        x.get_tracked_quest_ids() -> Array[Name]
        Returns the IDs of every quest currently tracked by the subsystem.
        
        Returns:
            Array[Name]:
        """
        ...
    def get_quest_state_map(self) -> Map[Name, QuestRuntimeState]:
        r"""
        x.get_quest_state_map() -> Map[Name, QuestRuntimeState]
        Returns a copy of every tracked quest's runtime state, keyed by quest ID.
        
        Returns:
            Map[Name, QuestRuntimeState]:
        """
        ...
    def get_quest_state(self, quest_id: Name) -> QuestStageState:
        r"""
        x.get_quest_state(quest_id) -> QuestStageState
        Retrieve current status
        
        Args:
            quest_id (Name): 
        
        Returns:
            QuestStageState:
        """
        ...
    def fail_quest(self, quest_id: Name) -> None:
        r"""
        x.fail_quest(quest_id) -> None
        Marks the quest failed
        
        Args:
            quest_id (Name):
        """
        ...
    def complete_quest(self, quest_id: Name) -> None:
        r"""
        x.complete_quest(quest_id) -> None
        Marks the quest complete
        
        Args:
            quest_id (Name):
        """
        ...
    def abandon_quest(self, quest_id: Name) -> None:
        r"""
        x.abandon_quest(quest_id) -> None
        Abandons / cancels a quest
        
        Args:
            quest_id (Name):
        """
        ...

class NarrativeReplicator(Actor):
    r"""
    Narrative Replicator
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeReplicator.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``actor_guid`` (Guid):  [Read-Write] The GUID for this actor.
      
      Note: Don't use VisibleAnywhere here to avoid getting the CPF_Edit flag and get this property reset when resetting to defaults.
            See FActorDetails::AddActorCategory and EditorUtilities::CopySingleProperty for details.
    - ``allow_tick_before_begin_play`` (bool):  [Read-Write] Whether we allow this Actor to tick before it receives the BeginPlay event.
      Normally we don't tick actors until after BeginPlay; this setting allows this behavior to be overridden.
      This Actor must be able to tick for this setting to be relevant.
    - ``always_relevant`` (bool):  [Read-Write] Always relevant for network (overrides bOnlyRelevantToOwner).
    - ``async_physics_tick_enabled`` (bool):  [Read-Write] Whether to use use the async physics tick with this actor.
    - ``auto_destroy_when_finished`` (bool):  [Read-Write] If true then destroy self when "finished", meaning all relevant components report that they are done and no timelines or timers are in flight.
    - ``auto_receive_input`` (AutoReceiveInput):  [Read-Write] Automatically registers this actor to receive input from a player.
    - ``block_input`` (bool):  [Read-Write] If true, all input on the stack below this actor will not be considered
    - ``call_pre_replication`` (bool):  [Read-Write]
    - ``call_pre_replication_for_replay`` (bool):  [Read-Write]
    - ``can_be_damaged`` (bool):  [Read-Write] Whether this actor can take damage. Must be true for damage events (e.g. ReceiveDamage()) to be called.
      see: https://www.unrealengine.com/blog/damage-in-ue4
      see: TakeDamage(), ReceiveDamage()
    - ``can_be_in_cluster`` (bool):  [Read-Write] If true, this actor can be put inside of a GC Cluster to improve Garbage Collection performance
    - ``content_bundle_guid`` (Guid):  [Read-Write] The GUID for this actor's content bundle.
    - ``custom_time_dilation`` (float):  [Read-Write] Allow each actor to run at a different time speed. The DeltaTime for a frame is multiplied by the global TimeDilation (in WorldSettings) and this CustomTimeDilation for this actor's tick.
    - ``data_layer_assets`` (Array[DataLayerAsset]):  [Read-Write]
    - ``data_layers`` (Array[ActorDataLayer]):  [Read-Only] DataLayers the actor belongs to.
    - ``default_update_overlaps_method_during_level_streaming`` (ActorUpdateOverlapsMethod):  [Read-Only] Default value taken from config file for this class when 'UseConfigDefault' is chosen for
      'UpdateOverlapsMethodDuringLevelStreaming'. This allows a default to be chosen per class in the matching config.
      For example, for Actor it could be specified in DefaultEngine.ini as:
      
      [/Script/Engine.Actor]
      DefaultUpdateOverlapsMethodDuringLevelStreaming = OnlyUpdateMovable
      
      Another subclass could set their default to something different, such as:
      
      [/Script/Engine.BlockingVolume]
      DefaultUpdateOverlapsMethodDuringLevelStreaming = NeverUpdate
      see: UpdateOverlapsMethodDuringLevelStreaming
    - ``enable_auto_lod_generation`` (bool):  [Read-Write] Whether this actor should be considered or not during HLOD generation.
    - ``find_camera_component_when_view_target`` (bool):  [Read-Write] If true, this actor should search for an owned camera component to view through when used as a view target.
    - ``generate_overlap_events_during_level_streaming`` (bool):  [Read-Write] If true, this actor will generate overlap Begin/End events when spawned as part of level streaming, which includes initial level load.
      You might enable this is in the case where a streaming level loads around an actor and you want Begin/End overlap events to trigger.
      see: UpdateOverlapsMethodDuringLevelStreaming
    - ``hidden`` (bool):  [Read-Write] Allows us to only see this Actor in the Editor, and not in the actual game.
      see: SetActorHiddenInGame()
    - ``hlod_layer`` (HLODLayer):  [Read-Write] The UHLODLayer in which this actor should be included.
    - ``ignores_origin_shifting`` (bool):  [Read-Write] Whether this actor should not be affected by world origin shifting.
    - ``initial_life_span`` (float):  [Read-Write] How long this Actor lives before dying, 0=forever. Note this is the INITIAL value and should not be modified once play has begun.
    - ``input_priority`` (int32):  [Read-Write] The priority of this input component when pushed in to the stack.
    - ``instigator`` (Pawn):  [Read-Write] Pawn responsible for damage and other gameplay events caused by this actor.
    - ``is_editor_only_actor`` (bool):  [Read-Write] Whether this actor is editor-only. Use with care, as if this actor is referenced by anything else that reference will be NULL in cooked builds
    - ``is_spatially_loaded`` (bool):  [Read-Write] Determine if this actor is spatially loaded when placed in a partitioned world.
           If true, this actor will be loaded when in the range of any streaming sources and if (1) in no data layers, or (2) one or more of its data layers are enabled.
           If false, this actor will be loaded if (1) in no data layers, or (2) one or more of its data layers are enabled.
    - ``layers`` (Array[Name]):  [Read-Write] Layers the actor belongs to.  This is outside of the editoronly data to allow hiding of LD-specified layers at runtime for profiling.
    - ``min_net_update_frequency`` (float):  [Read-Write] Used to determine what rate to throttle down to when replicated properties are changing infrequently
    - ``net_cull_distance_squared`` (float):  [Read-Write] Square of the max distance from the client's viewpoint that this actor is relevant and will be replicated.
    - ``net_dormancy`` (NetDormancy):  [Read-Write] Dormancy setting for actor to take itself off of the replication list without being destroyed on clients.
    - ``net_load_on_client`` (bool):  [Read-Write] This actor will be loaded on network clients during map load
    - ``net_priority`` (float):  [Read-Write] Priority for this actor when checking for replication in a low bandwidth or saturated situation, higher priority means it is more likely to replicate
    - ``net_update_frequency`` (float):  [Read-Write] How often (per second) this actor will be considered for replication, used to determine NetUpdateTime
    - ``net_use_owner_relevancy`` (bool):  [Read-Write] If actor has valid Owner, call Owner's IsNetRelevantFor and GetNetPriority
    - ``on_actor_begin_overlap`` (ActorBeginOverlapSignature):  [Read-Write] Called when another actor begins to overlap this actor, for example a player walking into a trigger.
      For events when objects have a blocking collision, for example a player hitting a wall, see 'Hit' events.
      note: Components on both this and the other Actor must have bGenerateOverlapEvents set to true to generate overlap events.
    - ``on_actor_end_overlap`` (ActorEndOverlapSignature):  [Read-Write] Called when another actor stops overlapping this actor.
      note: Components on both this and the other Actor must have bGenerateOverlapEvents set to true to generate overlap events.
    - ``on_actor_hit`` (ActorHitSignature):  [Read-Write] Called when this Actor hits (or is hit by) something solid. This could happen due to things like Character movement, using Set Location with 'sweep' enabled, or physics simulation.
      For events when objects overlap (e.g. walking into a trigger) see the 'Overlap' event.
      note: For collisions during physics simulation to generate hit events, 'Simulation Generates Hit Events' must be enabled.
    - ``on_begin_cursor_over`` (ActorBeginCursorOverSignature):  [Read-Write] Called when the mouse cursor is moved over this actor if mouse over events are enabled in the player controller.
    - ``on_clicked`` (ActorOnClickedSignature):  [Read-Write] Called when the left mouse button is clicked while the mouse is over this actor and click events are enabled in the player controller.
    - ``on_destroyed`` (ActorDestroyedSignature):  [Read-Write] Event triggered when the actor has been explicitly destroyed.
    - ``on_end_cursor_over`` (ActorEndCursorOverSignature):  [Read-Write] Called when the mouse cursor is moved off this actor if mouse over events are enabled in the player controller.
    - ``on_end_play`` (ActorEndPlaySignature):  [Read-Write] Event triggered when the actor is being deleted or removed from a level.
    - ``on_input_touch_begin`` (ActorOnInputTouchBeginSignature):  [Read-Write] Called when a touch input is received over this actor when touch events are enabled in the player controller.
    - ``on_input_touch_end`` (ActorOnInputTouchEndSignature):  [Read-Write] Called when a touch input is received over this component when touch events are enabled in the player controller.
    - ``on_input_touch_enter`` (ActorBeginTouchOverSignature):  [Read-Write] Called when a finger is moved over this actor when touch over events are enabled in the player controller.
    - ``on_input_touch_leave`` (ActorEndTouchOverSignature):  [Read-Write] Called when a finger is moved off this actor when touch over events are enabled in the player controller.
    - ``on_released`` (ActorOnReleasedSignature):  [Read-Write] Called when the left mouse button is released while the mouse is over this actor and click events are enabled in the player controller.
    - ``on_take_any_damage`` (TakeAnyDamageSignature):  [Read-Write] Called when the actor is damaged in any way.
    - ``on_take_point_damage`` (TakePointDamageSignature):  [Read-Write] Called when the actor is damaged by point damage.
    - ``on_take_radial_damage`` (TakeRadialDamageSignature):  [Read-Write] Called when the actor is damaged by radial damage.
    - ``only_relevant_to_owner`` (bool):  [Read-Write] If true, this actor is only relevant to its owner. If this flag is changed during play, all non-owner channels would need to be explicitly closed.
    - ``optimize_bp_component_data`` (bool):  [Read-Write] Whether to cook additional data to speed up spawn events at runtime for any Blueprint classes based on this Actor. This option may slightly increase memory usage in a cooked build.
    - ``pivot_offset`` (Vector):  [Read-Write] Local space pivot offset for the actor, only used in the editor
    - ``primary_actor_tick`` (ActorTickFunction):  [Read-Write] Primary Actor tick function, which calls TickActor().
      Tick functions can be configured to control whether ticking is enabled, at what time during a frame the update occurs, and to set up tick dependencies.
      see: https://docs.unrealengine.com/API/Runtime/Engine/Engine/FTickFunction
      see: AddTickPrerequisiteActor(), AddTickPrerequisiteComponent()
    - ``relevant_for_level_bounds`` (bool):  [Read-Write] If true, this actor's component's bounds will be included in the level's
      bounding box unless the Actor's class has overridden IsLevelBoundsRelevant
    - ``remote_role`` (NetRole):  [Read-Only] Describes how much control the remote machine has over the actor.
    - ``replay_rewindable`` (bool):  [Read-Write] If true, this actor will only be destroyed during scrubbing if the replay is set to a time before the actor existed.
      Otherwise, RewindForReplay will be called if we detect the actor needs to be reset.
      Note, this Actor must not be destroyed by gamecode, and RollbackViaDeletion may not be used.
    - ``replicate_movement`` (bool):  [Read-Write] If true, replicate movement/location related properties.
      Actor must also be set to replicate.
      see: SetReplicates()
      see: https://docs.unrealengine.com/InteractiveExperiences/Networking/Actors
    - ``replicate_using_registered_sub_object_list`` (bool):  [Read-Write] When true the replication system will only replicate the registered subobjects and the replicated actor components list
      When false the replication system will instead call the virtual ReplicateSubobjects() function where the subobjects and actor components need to be manually replicated.
    - ``replicated_movement`` (RepMovement):  [Read-Write] Used for replication of our RootComponent's position and velocity
    - ``replicates`` (bool):  [Read-Write] If true, this actor will replicate to remote machines
      see: SetReplicates()
    - ``role`` (NetRole):  [Read-Only] Describes how much control the local machine has over the actor.
    - ``root_component`` (SceneComponent):  [Read-Write] The component that defines the transform (location, rotation, scale) of this Actor in the world, all other components must be attached to this one somehow
    - ``runtime_grid`` (Name):  [Read-Write] Determine in which partition grid this actor will be placed in the partition (if the world is partitioned).
      If None, the decision will be left to the partition.
    - ``spawn_collision_handling_method`` (SpawnActorCollisionHandlingMethod):  [Read-Write] Controls how to handle spawning this actor in a situation where it's colliding with something else. "Default" means AlwaysSpawn here.
    - ``sprite_scale`` (float):  [Read-Write] The scale to apply to any billboard components in editor builds (happens in any WITH_EDITOR build, including non-cooked games).
    - ``tags`` (Array[Name]):  [Read-Write] Array of tags that can be used for grouping and categorizing.
    - ``update_overlaps_method_during_level_streaming`` (ActorUpdateOverlapsMethod):  [Read-Write] Condition for calling UpdateOverlaps() to initialize overlap state when loaded in during level streaming.
      If set to 'UseConfigDefault', the default specified in ini (displayed in 'DefaultUpdateOverlapsMethodDuringLevelStreaming') will be used.
      If overlaps are not initialized, this actor and attached components will not have an initial state of what objects are touching it,
      and overlap events may only come in once one of those objects update overlaps themselves (for example when moving).
      However if an object touching it *does* initialize state, both objects will know about their touching state with each other.
      This can be a potentially large performance savings during level loading and streaming, and is safe if the object and others initially
      overlapping it do not need the overlap state because they will not trigger overlap notifications.
      
      Note that if 'bGenerateOverlapEventsDuringLevelStreaming' is true, overlaps are always updated in this case, but that flag
      determines whether the Begin/End overlap events are triggered.
      see: bGenerateOverlapEventsDuringLevelStreaming, DefaultUpdateOverlapsMethodDuringLevelStreaming, GetUpdateOverlapsMethodDuringLevelStreaming()
    """
    def server_set_int(self, key: Name, value: int) -> None:
        r"""
        x.server_set_int(key, value) -> None
        Server Set Int
        
        Args:
            key (Name): 
            value (int32):
        """
        ...
    def server_set_bool(self, key: Name, value: bool) -> None:
        r"""
        x.server_set_bool(key, value) -> None
        Server authority mutations
        
        Args:
            key (Name): 
            value (bool):
        """
        ...
    def server_remove_tag(self, tag: GameplayTag) -> None:
        r"""
        x.server_remove_tag(tag) -> None
        Server Remove Tag
        
        Args:
            tag (GameplayTag):
        """
        ...
    def server_add_tag(self, tag: GameplayTag) -> None:
        r"""
        x.server_add_tag(tag) -> None
        Server Add Tag
        
        Args:
            tag (GameplayTag):
        """
        ...

class NarrativeShotVolume(Actor):
    r"""
    Trigger volume that gives the player this shot while they stand inside it. Overlap neighbouring volumes a
    little so the hand-over is clean; when several volumes overlap the highest Priority wins, then the newest.
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeShotCamera.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``actor_guid`` (Guid):  [Read-Write] The GUID for this actor.
      
      Note: Don't use VisibleAnywhere here to avoid getting the CPF_Edit flag and get this property reset when resetting to defaults.
            See FActorDetails::AddActorCategory and EditorUtilities::CopySingleProperty for details.
    - ``allow_tick_before_begin_play`` (bool):  [Read-Write] Whether we allow this Actor to tick before it receives the BeginPlay event.
      Normally we don't tick actors until after BeginPlay; this setting allows this behavior to be overridden.
      This Actor must be able to tick for this setting to be relevant.
    - ``always_relevant`` (bool):  [Read-Write] Always relevant for network (overrides bOnlyRelevantToOwner).
    - ``async_physics_tick_enabled`` (bool):  [Read-Write] Whether to use use the async physics tick with this actor.
    - ``auto_destroy_when_finished`` (bool):  [Read-Write] If true then destroy self when "finished", meaning all relevant components report that they are done and no timelines or timers are in flight.
    - ``auto_receive_input`` (AutoReceiveInput):  [Read-Write] Automatically registers this actor to receive input from a player.
    - ``block_input`` (bool):  [Read-Write] If true, all input on the stack below this actor will not be considered
    - ``box`` (BoxComponent):  [Read-Only]
    - ``call_pre_replication`` (bool):  [Read-Write]
    - ``call_pre_replication_for_replay`` (bool):  [Read-Write]
    - ``can_be_damaged`` (bool):  [Read-Write] Whether this actor can take damage. Must be true for damage events (e.g. ReceiveDamage()) to be called.
      see: https://www.unrealengine.com/blog/damage-in-ue4
      see: TakeDamage(), ReceiveDamage()
    - ``can_be_in_cluster`` (bool):  [Read-Write] If true, this actor can be put inside of a GC Cluster to improve Garbage Collection performance
    - ``content_bundle_guid`` (Guid):  [Read-Write] The GUID for this actor's content bundle.
    - ``custom_time_dilation`` (float):  [Read-Write] Allow each actor to run at a different time speed. The DeltaTime for a frame is multiplied by the global TimeDilation (in WorldSettings) and this CustomTimeDilation for this actor's tick.
    - ``data_layer_assets`` (Array[DataLayerAsset]):  [Read-Write]
    - ``data_layers`` (Array[ActorDataLayer]):  [Read-Only] DataLayers the actor belongs to.
    - ``default_update_overlaps_method_during_level_streaming`` (ActorUpdateOverlapsMethod):  [Read-Only] Default value taken from config file for this class when 'UseConfigDefault' is chosen for
      'UpdateOverlapsMethodDuringLevelStreaming'. This allows a default to be chosen per class in the matching config.
      For example, for Actor it could be specified in DefaultEngine.ini as:
      
      [/Script/Engine.Actor]
      DefaultUpdateOverlapsMethodDuringLevelStreaming = OnlyUpdateMovable
      
      Another subclass could set their default to something different, such as:
      
      [/Script/Engine.BlockingVolume]
      DefaultUpdateOverlapsMethodDuringLevelStreaming = NeverUpdate
      see: UpdateOverlapsMethodDuringLevelStreaming
    - ``enable_auto_lod_generation`` (bool):  [Read-Write] Whether this actor should be considered or not during HLOD generation.
    - ``find_camera_component_when_view_target`` (bool):  [Read-Write] If true, this actor should search for an owned camera component to view through when used as a view target.
    - ``generate_overlap_events_during_level_streaming`` (bool):  [Read-Write] If true, this actor will generate overlap Begin/End events when spawned as part of level streaming, which includes initial level load.
      You might enable this is in the case where a streaming level loads around an actor and you want Begin/End overlap events to trigger.
      see: UpdateOverlapsMethodDuringLevelStreaming
    - ``hidden`` (bool):  [Read-Write] Allows us to only see this Actor in the Editor, and not in the actual game.
      see: SetActorHiddenInGame()
    - ``hlod_layer`` (HLODLayer):  [Read-Write] The UHLODLayer in which this actor should be included.
    - ``ignores_origin_shifting`` (bool):  [Read-Write] Whether this actor should not be affected by world origin shifting.
    - ``initial_life_span`` (float):  [Read-Write] How long this Actor lives before dying, 0=forever. Note this is the INITIAL value and should not be modified once play has begun.
    - ``input_priority`` (int32):  [Read-Write] The priority of this input component when pushed in to the stack.
    - ``instigator`` (Pawn):  [Read-Write] Pawn responsible for damage and other gameplay events caused by this actor.
    - ``is_editor_only_actor`` (bool):  [Read-Write] Whether this actor is editor-only. Use with care, as if this actor is referenced by anything else that reference will be NULL in cooked builds
    - ``is_spatially_loaded`` (bool):  [Read-Write] Determine if this actor is spatially loaded when placed in a partitioned world.
           If true, this actor will be loaded when in the range of any streaming sources and if (1) in no data layers, or (2) one or more of its data layers are enabled.
           If false, this actor will be loaded if (1) in no data layers, or (2) one or more of its data layers are enabled.
    - ``layers`` (Array[Name]):  [Read-Write] Layers the actor belongs to.  This is outside of the editoronly data to allow hiding of LD-specified layers at runtime for profiling.
    - ``min_net_update_frequency`` (float):  [Read-Write] Used to determine what rate to throttle down to when replicated properties are changing infrequently
    - ``net_cull_distance_squared`` (float):  [Read-Write] Square of the max distance from the client's viewpoint that this actor is relevant and will be replicated.
    - ``net_dormancy`` (NetDormancy):  [Read-Write] Dormancy setting for actor to take itself off of the replication list without being destroyed on clients.
    - ``net_load_on_client`` (bool):  [Read-Write] This actor will be loaded on network clients during map load
    - ``net_priority`` (float):  [Read-Write] Priority for this actor when checking for replication in a low bandwidth or saturated situation, higher priority means it is more likely to replicate
    - ``net_update_frequency`` (float):  [Read-Write] How often (per second) this actor will be considered for replication, used to determine NetUpdateTime
    - ``net_use_owner_relevancy`` (bool):  [Read-Write] If actor has valid Owner, call Owner's IsNetRelevantFor and GetNetPriority
    - ``on_actor_begin_overlap`` (ActorBeginOverlapSignature):  [Read-Write] Called when another actor begins to overlap this actor, for example a player walking into a trigger.
      For events when objects have a blocking collision, for example a player hitting a wall, see 'Hit' events.
      note: Components on both this and the other Actor must have bGenerateOverlapEvents set to true to generate overlap events.
    - ``on_actor_end_overlap`` (ActorEndOverlapSignature):  [Read-Write] Called when another actor stops overlapping this actor.
      note: Components on both this and the other Actor must have bGenerateOverlapEvents set to true to generate overlap events.
    - ``on_actor_hit`` (ActorHitSignature):  [Read-Write] Called when this Actor hits (or is hit by) something solid. This could happen due to things like Character movement, using Set Location with 'sweep' enabled, or physics simulation.
      For events when objects overlap (e.g. walking into a trigger) see the 'Overlap' event.
      note: For collisions during physics simulation to generate hit events, 'Simulation Generates Hit Events' must be enabled.
    - ``on_begin_cursor_over`` (ActorBeginCursorOverSignature):  [Read-Write] Called when the mouse cursor is moved over this actor if mouse over events are enabled in the player controller.
    - ``on_clicked`` (ActorOnClickedSignature):  [Read-Write] Called when the left mouse button is clicked while the mouse is over this actor and click events are enabled in the player controller.
    - ``on_destroyed`` (ActorDestroyedSignature):  [Read-Write] Event triggered when the actor has been explicitly destroyed.
    - ``on_end_cursor_over`` (ActorEndCursorOverSignature):  [Read-Write] Called when the mouse cursor is moved off this actor if mouse over events are enabled in the player controller.
    - ``on_end_play`` (ActorEndPlaySignature):  [Read-Write] Event triggered when the actor is being deleted or removed from a level.
    - ``on_input_touch_begin`` (ActorOnInputTouchBeginSignature):  [Read-Write] Called when a touch input is received over this actor when touch events are enabled in the player controller.
    - ``on_input_touch_end`` (ActorOnInputTouchEndSignature):  [Read-Write] Called when a touch input is received over this component when touch events are enabled in the player controller.
    - ``on_input_touch_enter`` (ActorBeginTouchOverSignature):  [Read-Write] Called when a finger is moved over this actor when touch over events are enabled in the player controller.
    - ``on_input_touch_leave`` (ActorEndTouchOverSignature):  [Read-Write] Called when a finger is moved off this actor when touch over events are enabled in the player controller.
    - ``on_released`` (ActorOnReleasedSignature):  [Read-Write] Called when the left mouse button is released while the mouse is over this actor and click events are enabled in the player controller.
    - ``on_take_any_damage`` (TakeAnyDamageSignature):  [Read-Write] Called when the actor is damaged in any way.
    - ``on_take_point_damage`` (TakePointDamageSignature):  [Read-Write] Called when the actor is damaged by point damage.
    - ``on_take_radial_damage`` (TakeRadialDamageSignature):  [Read-Write] Called when the actor is damaged by radial damage.
    - ``only_relevant_to_owner`` (bool):  [Read-Write] If true, this actor is only relevant to its owner. If this flag is changed during play, all non-owner channels would need to be explicitly closed.
    - ``optimize_bp_component_data`` (bool):  [Read-Write] Whether to cook additional data to speed up spawn events at runtime for any Blueprint classes based on this Actor. This option may slightly increase memory usage in a cooked build.
    - ``pivot_offset`` (Vector):  [Read-Write] Local space pivot offset for the actor, only used in the editor
    - ``primary_actor_tick`` (ActorTickFunction):  [Read-Write] Primary Actor tick function, which calls TickActor().
      Tick functions can be configured to control whether ticking is enabled, at what time during a frame the update occurs, and to set up tick dependencies.
      see: https://docs.unrealengine.com/API/Runtime/Engine/Engine/FTickFunction
      see: AddTickPrerequisiteActor(), AddTickPrerequisiteComponent()
    - ``priority`` (int32):  [Read-Write]
    - ``relevant_for_level_bounds`` (bool):  [Read-Write] If true, this actor's component's bounds will be included in the level's
      bounding box unless the Actor's class has overridden IsLevelBoundsRelevant
    - ``remote_role`` (NetRole):  [Read-Only] Describes how much control the remote machine has over the actor.
    - ``replay_rewindable`` (bool):  [Read-Write] If true, this actor will only be destroyed during scrubbing if the replay is set to a time before the actor existed.
      Otherwise, RewindForReplay will be called if we detect the actor needs to be reset.
      Note, this Actor must not be destroyed by gamecode, and RollbackViaDeletion may not be used.
    - ``replicate_movement`` (bool):  [Read-Write] If true, replicate movement/location related properties.
      Actor must also be set to replicate.
      see: SetReplicates()
      see: https://docs.unrealengine.com/InteractiveExperiences/Networking/Actors
    - ``replicate_using_registered_sub_object_list`` (bool):  [Read-Write] When true the replication system will only replicate the registered subobjects and the replicated actor components list
      When false the replication system will instead call the virtual ReplicateSubobjects() function where the subobjects and actor components need to be manually replicated.
    - ``replicated_movement`` (RepMovement):  [Read-Write] Used for replication of our RootComponent's position and velocity
    - ``replicates`` (bool):  [Read-Write] If true, this actor will replicate to remote machines
      see: SetReplicates()
    - ``required_bool_key`` (Name):  [Read-Write] If set, this Narrative State bool must be true for the volume to apply (e.g. only show the ambush angle after the key was taken).
    - ``role`` (NetRole):  [Read-Only] Describes how much control the local machine has over the actor.
    - ``root_component`` (SceneComponent):  [Read-Write] The component that defines the transform (location, rotation, scale) of this Actor in the world, all other components must be attached to this one somehow
    - ``runtime_grid`` (Name):  [Read-Write] Determine in which partition grid this actor will be placed in the partition (if the world is partitioned).
      If None, the decision will be left to the partition.
    - ``shot`` (NarrativeShotCamera):  [Read-Write]
    - ``spawn_collision_handling_method`` (SpawnActorCollisionHandlingMethod):  [Read-Write] Controls how to handle spawning this actor in a situation where it's colliding with something else. "Default" means AlwaysSpawn here.
    - ``sprite_scale`` (float):  [Read-Write] The scale to apply to any billboard components in editor builds (happens in any WITH_EDITOR build, including non-cooked games).
    - ``tags`` (Array[Name]):  [Read-Write] Array of tags that can be used for grouping and categorizing.
    - ``update_overlaps_method_during_level_streaming`` (ActorUpdateOverlapsMethod):  [Read-Write] Condition for calling UpdateOverlaps() to initialize overlap state when loaded in during level streaming.
      If set to 'UseConfigDefault', the default specified in ini (displayed in 'DefaultUpdateOverlapsMethodDuringLevelStreaming') will be used.
      If overlaps are not initialized, this actor and attached components will not have an initial state of what objects are touching it,
      and overlap events may only come in once one of those objects update overlaps themselves (for example when moving).
      However if an object touching it *does* initialize state, both objects will know about their touching state with each other.
      This can be a potentially large performance savings during level loading and streaming, and is safe if the object and others initially
      overlapping it do not need the overlap state because they will not trigger overlap notifications.
      
      Note that if 'bGenerateOverlapEventsDuringLevelStreaming' is true, overlaps are always updated in this case, but that flag
      determines whether the Begin/End overlap events are triggered.
      see: bGenerateOverlapEventsDuringLevelStreaming, DefaultUpdateOverlapsMethodDuringLevelStreaming, GetUpdateOverlapsMethodDuringLevelStreaming()
    """
    @property
    def shot(self) -> NarrativeShotCamera:
        r"""
        (NarrativeShotCamera):  [Read-Write]
        """
        ...
    @shot.setter
    def shot(self, value: NarrativeShotCamera) -> None:
        ...
    @property
    def priority(self) -> int:
        r"""
        (int32):  [Read-Write]
        """
        ...
    @priority.setter
    def priority(self, value: int) -> None:
        ...
    @property
    def required_bool_key(self) -> Name:
        r"""
        (Name):  [Read-Write] If set, this Narrative State bool must be true for the volume to apply (e.g. only show the ambush angle after the key was taken).
        """
        ...
    @required_bool_key.setter
    def required_bool_key(self, value: Name) -> None:
        ...
    @property
    def box(self) -> BoxComponent:
        r"""
        (BoxComponent):  [Read-Only]
        """
        ...

class NarrativeShotSubsystem(WorldSubsystem):
    r"""
    Keeps track of which shot owns the view and blends between them.
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeShotCamera.h
    
    """
    @classmethod
    def is_shot_active(cls, world_context_object: Object) -> bool:
        r"""
        X.is_shot_active(world_context_object) -> bool
        Is Shot Active
        
        Args:
            world_context_object (Object): 
        
        Returns:
            bool:
        """
        ...
    @classmethod
    def get_active_shot(cls, world_context_object: Object) -> NarrativeShotCamera:
        r"""
        X.get_active_shot(world_context_object) -> NarrativeShotCamera
        Get Active Shot
        
        Args:
            world_context_object (Object): 
        
        Returns:
            NarrativeShotCamera:
        """
        ...

class NarrativeStateSubsystem(GameInstanceSubsystem):
    r"""
    Game-instance subsystem that stores all narrative world state.
    Access via Get Game Instance → Get Subsystem (NarrativeStateSubsystem).
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeStateSubsystem.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``facts`` (NB_Facts):  [Read-Write] ── Raw Facts ────────────────────────────────────────────────────────────
    - ``on_changed`` (OnNarrativeChanged):  [Read-Write] ── Events ────────────────────────────────────────────────────────────────
    - ``tags`` (GameplayTagContainer):  [Read-Write] ── Gameplay Tags ─────────────────────────────────────────────────────────
    """
    @property
    def tags(self) -> GameplayTagContainer:
        r"""
        (GameplayTagContainer):  [Read-Only] ── Gameplay Tags ─────────────────────────────────────────────────────────
        """
        ...
    @property
    def facts(self) -> NB_Facts:
        r"""
        (NB_Facts):  [Read-Only] ── Raw Facts ────────────────────────────────────────────────────────────
        """
        ...
    @property
    def on_changed(self) -> OnNarrativeChanged:
        r"""
        (OnNarrativeChanged):  [Read-Write] ── Events ────────────────────────────────────────────────────────────────
        """
        ...
    @on_changed.setter
    def on_changed(self, value: OnNarrativeChanged) -> None:
        ...
    def set_str(self, key: Name, value: str) -> None:
        r"""
        x.set_str(key, value) -> None
        Set a named string in the narrative state store.
        
        Args:
            key (Name): 
            value (str):
        """
        ...
    def set_int(self, key: Name, value: int) -> None:
        r"""
        x.set_int(key, value) -> None
        Set a named integer in the narrative state store.
        
        Args:
            key (Name): 
            value (int32):
        """
        ...
    def set_float(self, key: Name, value: float) -> None:
        r"""
        x.set_float(key, value) -> None
        Set a named float in the narrative state store.
        
        Args:
            key (Name): 
            value (float):
        """
        ...
    def set_bool(self, key: Name, value: bool) -> None:
        r"""
        x.set_bool(key, value) -> None
        Set a named boolean in the narrative state store.
        
        Args:
            key (Name): 
            value (bool):
        """
        ...
    def seed_from_registries(self) -> None:
        r"""
        x.seed_from_registries() -> None
        Seed default values from all Variable Registry assets. Called automatically at game start.
        """
        ...
    def save_state(self, slot_name: str = "NarrativeSave", user_index: int = 0) -> bool:
        r"""
        x.save_state(slot_name="NarrativeSave", user_index=0) -> bool
        Save all narrative state to a named slot.
        
        Args:
            slot_name (str): 
            user_index (int32): 
        
        Returns:
            bool:
        """
        ...
    def remove_tag(self, tag: GameplayTag) -> None:
        r"""
        x.remove_tag(tag) -> None
        Remove a gameplay tag from the narrative state.
        
        Args:
            tag (GameplayTag):
        """
        ...
    def load_state(self, slot_name: str = "NarrativeSave", user_index: int = 0) -> bool:
        r"""
        x.load_state(slot_name="NarrativeSave", user_index=0) -> bool
        Load narrative state from a named slot, replacing current state.
        
        Args:
            slot_name (str): 
            user_index (int32): 
        
        Returns:
            bool:
        """
        ...
    def has_tag(self, tag: GameplayTag) -> bool:
        r"""
        x.has_tag(tag) -> bool
        Returns true if the narrative tag container has this tag.
        
        Args:
            tag (GameplayTag): 
        
        Returns:
            bool:
        """
        ...
    def get_str(self, key: Name) -> str:
        r"""
        x.get_str(key) -> str
        Get a named string. Returns empty string if not set.
        
        Args:
            key (Name): 
        
        Returns:
            str:
        """
        ...
    def get_int(self, key: Name) -> int:
        r"""
        x.get_int(key) -> int32
        Get a named integer. Returns 0 if not set.
        
        Args:
            key (Name): 
        
        Returns:
            int32:
        """
        ...
    def get_float(self, key: Name) -> float:
        r"""
        x.get_float(key) -> float
        Get a named float. Returns 0.0 if not set.
        
        Args:
            key (Name): 
        
        Returns:
            float:
        """
        ...
    def get_bool(self, key: Name) -> bool:
        r"""
        x.get_bool(key) -> bool
        Get a named boolean. Returns false if not set.
        
        Args:
            key (Name): 
        
        Returns:
            bool:
        """
        ...
    def evaluate_simple(self, expr: str) -> bool:
        r"""
        x.evaluate_simple(expr) -> bool
        Evaluate a condition expression. Same syntax as dialogue require tags.
        
        Args:
            expr (str): 
        
        Returns:
            bool:
        """
        ...
    def does_save_exist(self, slot_name: str = "NarrativeSave", user_index: int = 0) -> bool:
        r"""
        x.does_save_exist(slot_name="NarrativeSave", user_index=0) -> bool
        Returns true if a narrative save exists in this slot.
        
        Args:
            slot_name (str): 
            user_index (int32): 
        
        Returns:
            bool:
        """
        ...
    def clear_state(self) -> None:
        r"""
        x.clear_state() -> None
        Clear all runtime narrative state. Does not delete save files.
        """
        ...
    def add_tag(self, tag: GameplayTag) -> None:
        r"""
        x.add_tag(tag) -> None
        Add a gameplay tag to the narrative state.
        
        Args:
            tag (GameplayTag):
        """
        ...

class NarrativeTagEventListenerComponent(ActorComponent):
    r"""
    Add this component to any actor that needs to respond to dialogue tag events.
    
    Set EventTag to the tag key you want to listen for (e.g. "DropCube").
    Leave EventTag as None to receive ALL tags from any runner in the world.
    
    Bind the OnTagTriggered event in Blueprint to respond.
    
    Spawn-order safe: binds immediately to existing runners and re-scans on
    the next tick so actors in the same frame are always caught regardless of
    BeginPlay order.
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeTagEventListenerComponent.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``asset_user_data`` (Array[AssetUserData]):  [Read-Write] Array of user data stored with the component
    - ``auto_activate`` (bool):  [Read-Write] Whether the component is activated at creation or must be explicitly activated.
    - ``can_ever_affect_navigation`` (bool):  [Read-Write] Whether this component can potentially influence navigation
    - ``component_tags`` (Array[Name]):  [Read-Write] Array of tags that can be used for grouping and categorizing. Can also be accessed from scripting.
    - ``editable_when_inherited`` (bool):  [Read-Write] True if this component can be modified when it was inherited from a parent actor class
    - ``event_tag`` (Name):  [Read-Write] The tag key this component listens for (e.g. "DropCube", "UnlockGate").
      Leave as None to receive every tag from every runner — useful for
      debug actors or catch-all event routers.
    - ``is_editor_only`` (bool):  [Read-Write] If true, the component will be excluded from non-editor builds
    - ``on_component_activated`` (ActorComponentActivatedSignature):  [Read-Write] Called when the component has been activated, with parameter indicating if it was from a reset
    - ``on_component_deactivated`` (ActorComponentDeactivateSignature):  [Read-Write] Called when the component has been deactivated
    - ``on_tag_triggered`` (DialogueTagTriggeredSignature):  [Read-Write] Fires when a matching tag is received. Bind this in Blueprint.
    - ``primary_component_tick`` (ActorComponentTickFunction):  [Read-Write] Main tick function for the Component
    - ``replicate_using_registered_sub_object_list`` (bool):  [Read-Write] When true the replication system will only replicate the registered subobjects list
      When false the replication system will instead call the virtual ReplicateSubObjects() function where the subobjects need to be manually replicated.
    - ``replicates`` (bool):  [Read-Write] Is this component currently replicating? Should the network code consider it for replication? Owning Actor must be replicating first!
    """
    @property
    def event_tag(self) -> Name:
        r"""
        (Name):  [Read-Write] The tag key this component listens for (e.g. "DropCube", "UnlockGate").
        Leave as None to receive every tag from every runner — useful for
        debug actors or catch-all event routers.
        """
        ...
    @event_tag.setter
    def event_tag(self, value: Name) -> None:
        ...
    @property
    def on_tag_triggered(self) -> DialogueTagTriggeredSignature:
        r"""
        (DialogueTagTriggeredSignature):  [Read-Write] Fires when a matching tag is received. Bind this in Blueprint.
        """
        ...
    @on_tag_triggered.setter
    def on_tag_triggered(self, value: DialogueTagTriggeredSignature) -> None:
        ...
    def bind_to_runner(self, runner: DialogueRunnerComponent) -> None:
        r"""
        x.bind_to_runner(runner) -> None
        Manually bind this listener to a specific runner.
        Useful when a runner is spawned dynamically after BeginPlay.
        Safe to call multiple times — will not double-bind.
        
        Args:
            runner (DialogueRunnerComponent):
        """
        ...

class NarrativeTriggerComponent(BoxComponent):
    r"""
    A trigger volume that can modify quest states or start dialogues when overlapped.
    Can be added manually to actors in the level or generated by the Quest Spatial Editor.
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeTriggerComponent.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``absolute_location`` (bool):  [Read-Write] If RelativeLocation should be considered relative to the world, rather than the parent
    - ``absolute_rotation`` (bool):  [Read-Write] If RelativeRotation should be considered relative to the world, rather than the parent
    - ``absolute_scale`` (bool):  [Read-Write] If RelativeScale3D should be considered relative to the world, rather than the parent
    - ``affect_distance_field_lighting`` (bool):  [Read-Write] Controls whether the primitive should affect dynamic distance field lighting methods.  This flag is only used if CastShadow is true. *
    - ``affect_dynamic_indirect_lighting`` (bool):  [Read-Write] Controls whether the primitive should influence indirect lighting.
    - ``affect_indirect_lighting_while_hidden`` (bool):  [Read-Write] Controls whether the primitive should affect indirect lighting when hidden. This flag is only used if bAffectDynamicIndirectLighting is true.
    - ``allow_cull_distance_volume`` (bool):  [Read-Write] Whether to accept cull distance volumes to modify cached cull distance.
    - ``always_create_physics_state`` (bool):  [Read-Write] Indicates if we'd like to create physics state all the time (for collision and simulation).
      If you set this to false, it still will create physics state if collision or simulation activated.
      This can help performance if you'd like to avoid overhead of creating physics state when triggers
    - ``apply_impulse_on_damage`` (bool):  [Read-Write] True for damage to this component to apply physics impulse, false to opt out of these impulses.
    - ``area_class_override`` (type(Class)):  [Read-Write] Navigation area type override, null / none = no change to nav mesh.
      bDynamicObstacle must be true and bUseSystemDefaultAreaClass false to use this.
    - ``asset_user_data`` (Array[AssetUserData]):  [Read-Write] Array of user data stored with the component
    - ``auto_activate`` (bool):  [Read-Write] Whether the component is activated at creation or must be explicitly activated.
    - ``body_instance`` (BodyInstance):  [Read-Write] Physics scene information for this component, holds a single rigid body with multiple shapes.
    - ``bounds_scale`` (float):  [Read-Write] Scales the bounds of the object.
      This is useful when using World Position Offset to animate the vertices of the object outside of its bounds.
      Warning: Increasing the bounds of an object will reduce performance and shadow quality!
      Currently only used by StaticMeshComponent and SkeletalMeshComponent.
    - ``box_extent`` (Vector):  [Read-Write] The extents (radii dimensions) of the box *
    - ``cached_max_draw_distance`` (float):  [Read-Only] The distance to cull this primitive at.
      A CachedMaxDrawDistance of 0 indicates that the primitive should not be culled by distance.
    - ``can_character_step_up_on`` (CanBeCharacterBase):  [Read-Write] Determine whether a Character can step up onto this component.
      This controls whether they can try to step up on it when they bump in to it, not whether they can walk on it after landing on it.
      see: FWalkableSlopeOverride
    - ``can_ever_affect_navigation`` (bool):  [Read-Write] Whether this component can potentially influence navigation
    - ``cast_cinematic_shadow`` (bool):  [Read-Write] Whether this component should cast shadows from lights that have bCastShadowsFromCinematicObjectsOnly enabled.
      This is useful for characters in a cinematic with special cinematic lights, where the cost of shadowmap rendering of the environment is undesired.
    - ``cast_contact_shadow`` (bool):  [Read-Write] Whether the object should cast contact shadows.
      This flag is only used if CastShadow is true.
    - ``cast_dynamic_shadow`` (bool):  [Read-Write] Controls whether the primitive should cast shadows in the case of non precomputed shadowing.  This flag is only used if CastShadow is true. *
    - ``cast_far_shadow`` (bool):  [Read-Write] When enabled, the component will be rendering into the far shadow cascades (only for directional lights).
    - ``cast_hidden_shadow`` (bool):  [Read-Write] If true, the primitive will cast shadows even if bHidden is true.
      Controls whether the primitive should cast shadows when hidden.
      This flag is only used if CastShadow is true.
    - ``cast_inset_shadow`` (bool):  [Read-Write] Whether this component should create a per-object shadow that gives higher effective shadow resolution.
      Useful for cinematic character shadowing. Assumed to be enabled if bSelfShadowOnly is enabled.
    - ``cast_shadow`` (bool):  [Read-Write] Controls whether the primitive component should cast a shadow or not.
    - ``cast_shadow_as_two_sided`` (bool):  [Read-Write] Whether this primitive should cast dynamic shadows as if it were a two sided material.
    - ``cast_static_shadow`` (bool):  [Read-Write] Whether the object should cast a static shadow from shadow casting lights.  This flag is only used if CastShadow is true.
    - ``cast_volumetric_translucent_shadow`` (bool):  [Read-Write] Whether the object should cast a volumetric translucent shadow.
      Volumetric translucent shadows are useful for primitives with smoothly changing opacity like particles representing a volume,
      But have artifacts when used on highly opaque surfaces.
    - ``component_tags`` (Array[Name]):  [Read-Write] Array of tags that can be used for grouping and categorizing. Can also be accessed from scripting.
    - ``consider_for_actor_placement_when_hidden`` (bool):  [Read-Write] If true, this component will be considered for placement when dragging and placing items in the editor even if it is not visible, such as in the case of hidden collision meshes
    - ``custom_depth_stencil_value`` (int32):  [Read-Write] Optionally write this 0-255 value to the stencil buffer in CustomDepth pass (Requires project setting or r.CustomDepth == 3)
    - ``custom_depth_stencil_write_mask`` (RendererStencilMask):  [Read-Write] Mask used for stencil buffer writes.
    - ``custom_primitive_data`` (CustomPrimitiveData):  [Read-Write] Optional user defined default values for the custom primitive data of this primitive
    - ``detail_mode`` (DetailMode):  [Read-Write] If detail mode is >= system detail mode, primitive won't be rendered.
    - ``dialogue_to_start`` (ConversationAsset):  [Read-Write] Assign a Conversation Asset to start when a player enters this trigger volume.
    - ``dynamic_obstacle`` (bool):  [Read-Write] If set, shape will be exported for navigation as dynamic modifier instead of using regular collision data
    - ``editable_when_inherited`` (bool):  [Read-Write] True if this component can be modified when it was inherited from a parent actor class
    - ``emissive_light_source`` (bool):  [Read-Write] Whether the primitive will be used as an emissive light source.
    - ``enable_auto_lod_generation`` (bool):  [Read-Write] Whether to include this component in HLODs or not.
    - ``exclude_for_specific_hlod_levels`` (Array[int32]):  [Read-Write]
      deprecated: WARNING: This property has been deprecated, use the SetExcludedFromHLODLevel/IsExcludedFromHLODLevel functions instead
    - ``exclude_from_hlod_levels`` (uint8):  [Read-Write] Which specific HLOD levels this component should be excluded from
    - ``exclude_from_light_attachment_group`` (bool):  [Read-Write] If set, then it overrides any bLightAttachmentsAsGroup set in a parent.
    - ``fill_collision_underneath_for_navmesh`` (bool):  [Read-Write] If set, navmesh will not be generated under the surface of the geometry
    - ``force_mip_streaming`` (bool):  [Read-Write] If true, forces mips for textures used by this component to be resident when this component's level is loaded.
    - ``generate_overlap_events`` (bool):  [Read-Write]
    - ``hidden_in_game`` (bool):  [Read-Write] Whether to hide the primitive in game, if the primitive is Visible.
    - ``hidden_in_scene_capture`` (bool):  [Read-Write] When true, will not be captured by Scene Capture
    - ``hlod_batching_policy`` (HLODBatchingPolicy):  [Read-Write] Determines how the geometry of a component will be incorporated in proxy (simplified) HLODs.
    - ``holdout`` (bool):  [Read-Write] If this is True, this primitive will render black with an alpha of 0, but all secondary effects (shadows, reflections, indirect lighting) remain. This feature is currently only implemented in the Path Tracer.
    - ``ignore_radial_force`` (bool):  [Read-Write] Will ignore radial forces applied to this component.
    - ``ignore_radial_impulse`` (bool):  [Read-Write] Will ignore radial impulses applied to this component.
    - ``indirect_lighting_cache_quality`` (IndirectLightingCacheQuality):  [Read-Write] Quality of indirect lighting for Movable primitives.  This has a large effect on Indirect Lighting Cache update time.
    - ``is_editor_only`` (bool):  [Read-Write] If true, the component will be excluded from non-editor builds
    - ``ld_max_draw_distance`` (float):  [Read-Write] Max draw distance exposed to LDs. The real max draw distance is the min (disregarding 0) of this and volumes affecting this object.
    - ``light_attachments_as_group`` (bool):  [Read-Write] Whether to light this component and any attachments as a group.  This only has effect on the root component of an attachment tree.
      When enabled, attached component shadowing settings like bCastInsetShadow, bCastVolumetricTranslucentShadow, etc, will be ignored.
      This is useful for improving performance when multiple movable components are attached together.
    - ``lighting_channels`` (LightingChannels):  [Read-Write] Channels that this component should be in.  Lights with matching channels will affect the component.
      These channels only apply to opaque materials, direct lighting, and dynamic lighting and shadowing.
    - ``lightmap_type`` (LightmapType):  [Read-Write] Controls the type of lightmap used for this component.
    - ``line_thickness`` (float):  [Read-Write] Used to control the line thickness when rendering
    - ``min_draw_distance`` (float):  [Read-Write] The minimum distance at which the primitive should be rendered,
      measured in world space units from the center of the primitive's bounding sphere to the camera position.
    - ``mobility`` (ComponentMobility):  [Read-Write] How often this component is allowed to move, used to make various optimizations. Only safe to set in constructor.
    - ``multi_body_overlap`` (bool):  [Read-Write] If true, this component will generate individual overlaps for each overlapping physics body if it is a multi-body component. When false, this component will
      generate only one overlap, regardless of how many physics bodies it has and how many of them are overlapping another component/body. This flag has no
      influence on single body components.
    - ``never_distance_cull`` (bool):  [Read-Write] When enabled this object will not be culled by distance. This is ignored if a child of a HLOD.
    - ``on_begin_cursor_over`` (ComponentBeginCursorOverSignature):  [Read-Write] Event called when the mouse cursor is moved over this component and mouse over events are enabled in the player controller
    - ``on_clicked`` (ComponentOnClickedSignature):  [Read-Write] Event called when the left mouse button is clicked while the mouse is over this component and click events are enabled in the player controller
    - ``on_component_activated`` (ActorComponentActivatedSignature):  [Read-Write] Called when the component has been activated, with parameter indicating if it was from a reset
    - ``on_component_begin_overlap`` (ComponentBeginOverlapSignature):  [Read-Write] Event called when something starts to overlaps this component, for example a player walking into a trigger.
      For events when objects have a blocking collision, for example a player hitting a wall, see 'Hit' events.
      note: Both this component and the other one must have GetGenerateOverlapEvents() set to true to generate overlap events.
      note: When receiving an overlap from another object's movement, the directions of 'Hit.Normal' and 'Hit.ImpactNormal' will be adjusted to indicate force from the other object against this object.
    - ``on_component_deactivated`` (ActorComponentDeactivateSignature):  [Read-Write] Called when the component has been deactivated
    - ``on_component_end_overlap`` (ComponentEndOverlapSignature):  [Read-Write] Event called when something stops overlapping this component
      note: Both this component and the other one must have GetGenerateOverlapEvents() set to true to generate overlap events.
    - ``on_component_hit`` (ComponentHitSignature):  [Read-Write] Event called when a component hits (or is hit by) something solid. This could happen due to things like Character movement, using Set Location with 'sweep' enabled, or physics simulation.
      For events when objects overlap (e.g. walking into a trigger) see the 'Overlap' event.
      note: For collisions during physics simulation to generate hit events, 'Simulation Generates Hit Events' must be enabled for this component.
      note: When receiving a hit from another object's movement, the directions of 'Hit.Normal' and 'Hit.ImpactNormal' will be adjusted to indicate force from the other object against this object.
      note: NormalImpulse will be filled in for physics-simulating bodies, but will be zero for swept-component blocking collisions.
    - ``on_component_physics_state_changed`` (ComponentPhysicsStateChanged):  [Read-Write] Event called when physics state is created or destroyed for this component
    - ``on_component_sleep`` (ComponentSleepSignature):  [Read-Write] Event called when the underlying physics objects is put to sleep
    - ``on_component_wake`` (ComponentWakeSignature):  [Read-Write] Event called when the underlying physics objects is woken up
    - ``on_end_cursor_over`` (ComponentEndCursorOverSignature):  [Read-Write] Event called when the mouse cursor is moved off this component and mouse over events are enabled in the player controller
    - ``on_input_touch_begin`` (ComponentOnInputTouchBeginSignature):  [Read-Write] Event called when a touch input is received over this component when touch events are enabled in the player controller
    - ``on_input_touch_end`` (ComponentOnInputTouchEndSignature):  [Read-Write] Event called when a touch input is released over this component when touch events are enabled in the player controller
    - ``on_input_touch_enter`` (ComponentBeginTouchOverSignature):  [Read-Write] Event called when a finger is moved over this component when touch over events are enabled in the player controller
    - ``on_input_touch_leave`` (ComponentEndTouchOverSignature):  [Read-Write] Event called when a finger is moved off this component when touch over events are enabled in the player controller
    - ``on_released`` (ComponentOnReleasedSignature):  [Read-Write] Event called when the left mouse button is released while the mouse is over this component click events are enabled in the player controller
    - ``only_owner_see`` (bool):  [Read-Write] If this is True, this component will only be visible when the view actor is the component's owner, directly or indirectly.
    - ``owner_no_see`` (bool):  [Read-Write] If this is True, this component won't be visible when the view actor is the component's owner, directly or indirectly.
    - ``physics_volume_changed_delegate`` (PhysicsVolumeChanged):  [Read-Write] Delegate that will be called when PhysicsVolume has been changed *
    - ``player_only`` (bool):  [Read-Write] If true, only the local player pawn can activate this. False allows any actor.
    - ``primary_component_tick`` (ActorComponentTickFunction):  [Read-Write] Main tick function for the Component
    - ``quest_id`` (Name):  [Read-Write] The ID of the quest to update (e.g. "FindRing")
    - ``quest_state`` (Name):  [Read-Write] The action to take.
      Keywords: "Start", "Complete", "Fail", "Abandon".
      Any other value will be treated as a Stage/Objective update if your subsystem supports it.
    - ``ray_tracing_group_culling_priority`` (RayTracingGroupCullingPriority):  [Read-Write] Defines how quickly it should be culled. For example buildings should have a low priority, but small dressing should have a high priority.
    - ``ray_tracing_group_id`` (int32):  [Read-Write] Defines run-time groups of components. For example allows to assemble multiple parts of a building at runtime.
      -1 means that component doesn't belong to any group.
    - ``receive_mobile_csm_shadows`` (bool):  [Read-Write] Mobile only:
      If disabled this component will not receive CSM shadows. (Components that do not receive CSM may have reduced shading cost)
    - ``receives_decals`` (bool):  [Read-Write] Whether the primitive receives decals.
    - ``relative_location`` (Vector):  [Read-Write] Location of the component relative to its parent
    - ``relative_rotation`` (Rotator):  [Read-Write] Rotation of the component relative to its parent
    - ``relative_scale3d`` (Vector):  [Read-Write] Non-uniform scaling of the component relative to its parent.
      Note that scaling is always applied in local space (no shearing etc)
    - ``render_custom_depth`` (bool):  [Read-Write] If true, this component will be rendered in the CustomDepth pass (usually used for outlines)
    - ``render_in_depth_pass`` (bool):  [Read-Write] If true, this component will be rendered in the depth pass even if it's not rendered in the main pass
    - ``render_in_main_pass`` (bool):  [Read-Write] If true, this component will be rendered in the main pass (z prepass, basepass, transparency)
    - ``replicate_physics_to_autonomous_proxy`` (bool):  [Read-Write] True if physics should be replicated to autonomous proxies. This should be true for
                    server-authoritative simulations, and false for client authoritative simulations.
    - ``replicate_using_registered_sub_object_list`` (bool):  [Read-Write] When true the replication system will only replicate the registered subobjects list
      When false the replication system will instead call the virtual ReplicateSubObjects() function where the subobjects need to be manually replicated.
    - ``replicates`` (bool):  [Read-Write] Is this component currently replicating? Should the network code consider it for replication? Owning Actor must be replicating first!
    - ``return_material_on_move`` (bool):  [Read-Write] If true, component sweeps will return the material in their hit result.
      see: MoveComponent(), FHitResult
    - ``runtime_virtual_textures`` (Array[RuntimeVirtualTexture]):  [Read-Write] Array of runtime virtual textures into which we draw the mesh for this actor.
      The material also needs to be set up to output to a virtual texture.
    - ``self_shadow_only`` (bool):  [Read-Write] When enabled, the component will only cast a shadow on itself and not other components in the world.
      This is especially useful for first person weapons, and forces bCastInsetShadow to be enabled.
    - ``shape_color`` (Color):  [Read-Write] Color used to draw the shape.
    - ``should_update_physics_volume`` (bool):  [Read-Write] Whether or not the cached PhysicsVolume this component overlaps should be updated when the component is moved.
      see: GetPhysicsVolume()
    - ``single_sample_shadow_from_stationary_lights`` (bool):  [Read-Write] Whether the whole component should be shadowed as one from stationary lights, which makes shadow receiving much cheaper.
      When enabled shadowing data comes from the volume lighting samples precomputed by Lightmass, which are very sparse.
      This is currently only used on stationary directional lights.
    - ``static_when_not_moveable`` (bool):  [Read-Write] When false, the underlying physics body will contain all sim data (mass, inertia tensor, etc) even if mobility is not set to Moveable
    - ``trace_complex_on_move`` (bool):  [Read-Write] If true, component sweeps with this component should trace against complex collision during movement (for example, each triangle of a mesh).
      If false, collision will be resolved against simple collision bounds instead.
      see: MoveComponent()
    - ``translucency_sort_distance_offset`` (float):  [Read-Write] Modified sort distance offset for translucent objects in world units.
      A positive number will move the sort distance further and a negative number will move the distance closer.
      
      Ignored if the object is not translucent.
      Warning: Adjusting this value will prevent the renderer from correctly sorting based on distance.  Only modify this value if you are certain it will not cause visual artifacts.
    - ``translucency_sort_priority`` (int32):  [Read-Write] Translucent objects with a lower sort priority draw behind objects with a higher priority.
      Translucent objects with the same priority are rendered from back-to-front based on their bounds origin.
      This setting is also used to sort objects being drawn into a runtime virtual texture.
      
      Ignored if the object is not translucent.  The default priority is zero.
      Warning: This should never be set to a non-default value unless you know what you are doing, as it will prevent the renderer from sorting correctly.
      It is especially problematic on dynamic gameplay effects.
    - ``treat_as_background_for_occlusion`` (bool):  [Read-Write] Treat this primitive as part of the background for occlusion purposes. This can be used as an optimization to reduce the cost of rendering skyboxes, large ground planes that are part of the vista, etc.
    - ``trigger_once`` (bool):  [Read-Write] If true, this trigger disables itself after successfully firing once
    - ``use_as_occluder`` (bool):  [Read-Write] Whether to render the primitive in the depth only pass.
      This should generally be true for all objects, and let the renderer make decisions about whether to render objects in the depth only pass.
      todo: if any rendering features rely on a complete depth only pass, this variable needs to go away.
    - ``use_attach_parent_bound`` (bool):  [Read-Write] If true, this component uses its parents bounds when attached.
      This can be a significant optimization with many components attached together.
    - ``use_system_default_obstacle_area_class`` (bool):  [Read-Write] Uses FNavigationSystem::GetDefaultObstacleArea() by default instead of AreaClassOverride, bDynamicObstacle must be true to use this.
    - ``virtual_texture_cull_mips`` (int8):  [Read-Write] Number of lower mips in the runtime virtual texture to skip for rendering this primitive.
      Larger values reduce the effective draw distance in the runtime virtual texture.
      This culling method doesn't take into account primitive size or virtual texture size.
    - ``virtual_texture_lod_bias`` (int8):  [Read-Write] Bias to the LOD selected for rendering to runtime virtual textures.
    - ``virtual_texture_min_coverage`` (int8):  [Read-Write] Set the minimum pixel coverage before culling from the runtime virtual texture.
      Larger values reduce the effective draw distance in the runtime virtual texture.
    - ``virtual_texture_render_pass_type`` (RuntimeVirtualTextureMainPassType):  [Read-Write] Controls if this component draws in the main pass as well as in the virtual texture.
    - ``visible`` (bool):  [Read-Write] Whether to completely draw the primitive; if false, the primitive is not drawn, does not cast a shadow.
    - ``visible_in_ray_tracing`` (bool):  [Read-Write] If true, this component will be visible in ray tracing effects. Turning this off will remove it from ray traced reflections, shadows, etc.
    - ``visible_in_real_time_sky_captures`` (bool):  [Read-Write] If true, this component will be visible in real-time sky light reflection captures.
    - ``visible_in_reflection_captures`` (bool):  [Read-Write] If true, this component will be visible in reflection captures.
    - ``visible_in_scene_capture_only`` (bool):  [Read-Write] When true, will only be visible in Scene Capture
    """
    @property
    def quest_id(self) -> Name:
        r"""
        (Name):  [Read-Write] The ID of the quest to update (e.g. "FindRing")
        """
        ...
    @quest_id.setter
    def quest_id(self, value: Name) -> None:
        ...
    @property
    def quest_state(self) -> Name:
        r"""
        (Name):  [Read-Write] The action to take.
        Keywords: "Start", "Complete", "Fail", "Abandon".
        Any other value will be treated as a Stage/Objective update if your subsystem supports it.
        """
        ...
    @quest_state.setter
    def quest_state(self, value: Name) -> None:
        ...
    @property
    def dialogue_to_start(self) -> ConversationAsset:
        r"""
        (ConversationAsset):  [Read-Write] Assign a Conversation Asset to start when a player enters this trigger volume.
        """
        ...
    @dialogue_to_start.setter
    def dialogue_to_start(self, value: ConversationAsset) -> None:
        ...
    @property
    def trigger_once(self) -> bool:
        r"""
        (bool):  [Read-Write] If true, this trigger disables itself after successfully firing once
        """
        ...
    @trigger_once.setter
    def trigger_once(self, value: bool) -> None:
        ...
    @property
    def player_only(self) -> bool:
        r"""
        (bool):  [Read-Write] If true, only the local player pawn can activate this. False allows any actor.
        """
        ...
    @player_only.setter
    def player_only(self, value: bool) -> None:
        ...
    def fire(self, other_actor: Actor) -> None:
        r"""
        x.fire(other_actor) -> None
        Run this trigger as if OtherActor had just overlapped it (respects bPlayerOnly / bTriggerOnce).
        Lets scripted events (e.g. an NPC finishing an entrance) fire the quest + dialogue directly.
        
        Args:
            other_actor (Actor):
        """
        ...

class NarrativeVariableRegistry(DataAsset):
    r"""
    UNarrativeVariableRegistry
    
    A project-wide asset that lists all named variables and quest IDs used in
    dialogue and quest authoring. Create one Global registry and as many Local
    registries as needed (per-chapter, per-NPC, etc.).
    
    The Dialogue Crafter reads from assigned registries for autocomplete and
    validation. NarrativeStateSubsystem seeds defaults from all loaded
    registries at game start.
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NarrativeVariableRegistry.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``is_global`` (bool):  [Read-Write] Mark this registry as the global fallback. Variables not found in a
      locally-assigned registry are looked up here. Only one registry should
      be marked global per project.
    - ``quests`` (Array[NB_QuestEntry]):  [Read-Write] ── Quests ────────────────────────────────────────────────────────────────
    - ``registry_name`` (str):  [Read-Write] Friendly name for this registry shown in the Dialogue Crafter picker.
      Use descriptive names like "Global", "Act1", "VillagerQuests".
    - ``speakers`` (Array[NB_SpeakerEntry]):  [Read-Write] ── Speakers ─────────────────────────────────────────────────────────────
    - ``variables`` (Array[NB_VariableEntry]):  [Read-Write] ── Variables ─────────────────────────────────────────────────────────────
    """
    @property
    def registry_name(self) -> str:
        r"""
        (str):  [Read-Only] Friendly name for this registry shown in the Dialogue Crafter picker.
        Use descriptive names like "Global", "Act1", "VillagerQuests".
        """
        ...
    @property
    def is_global(self) -> bool:
        r"""
        (bool):  [Read-Only] Mark this registry as the global fallback. Variables not found in a
        locally-assigned registry are looked up here. Only one registry should
        be marked global per project.
        """
        ...
    @property
    def variables(self) -> Array[NB_VariableEntry]:
        r"""
        (Array[NB_VariableEntry]):  [Read-Only] ── Variables ─────────────────────────────────────────────────────────────
        """
        ...
    @property
    def speakers(self) -> Array[NB_SpeakerEntry]:
        r"""
        (Array[NB_SpeakerEntry]):  [Read-Only] ── Speakers ─────────────────────────────────────────────────────────────
        """
        ...
    @property
    def quests(self) -> Array[NB_QuestEntry]:
        r"""
        (Array[NB_QuestEntry]):  [Read-Only] ── Quests ────────────────────────────────────────────────────────────────
        """
        ...

class NarrativeBridgeQuickStart(Actor):
    r"""
    Quick Start actor for NarrativeBridge.
    
    Drop this into any level and press Play to verify your dialogue system works.
    - If a Conversation Asset is assigned, it plays that.
    - If no asset is assigned, it creates a built-in demo conversation.
    - Automatically starts the conversation on BeginPlay.
    
    Find it in the Place Actors panel under "Narrative".
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: NBTestBootStrap.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``actor_guid`` (Guid):  [Read-Write] The GUID for this actor.
      
      Note: Don't use VisibleAnywhere here to avoid getting the CPF_Edit flag and get this property reset when resetting to defaults.
            See FActorDetails::AddActorCategory and EditorUtilities::CopySingleProperty for details.
    - ``allow_tick_before_begin_play`` (bool):  [Read-Write] Whether we allow this Actor to tick before it receives the BeginPlay event.
      Normally we don't tick actors until after BeginPlay; this setting allows this behavior to be overridden.
      This Actor must be able to tick for this setting to be relevant.
    - ``always_relevant`` (bool):  [Read-Write] Always relevant for network (overrides bOnlyRelevantToOwner).
    - ``async_physics_tick_enabled`` (bool):  [Read-Write] Whether to use use the async physics tick with this actor.
    - ``auto_destroy_when_finished`` (bool):  [Read-Write] If true then destroy self when "finished", meaning all relevant components report that they are done and no timelines or timers are in flight.
    - ``auto_receive_input`` (AutoReceiveInput):  [Read-Write] Automatically registers this actor to receive input from a player.
    - ``auto_start`` (bool):  [Read-Write] If true, the conversation starts automatically when the level begins.
    - ``block_input`` (bool):  [Read-Write] If true, all input on the stack below this actor will not be considered
    - ``call_pre_replication`` (bool):  [Read-Write]
    - ``call_pre_replication_for_replay`` (bool):  [Read-Write]
    - ``can_be_damaged`` (bool):  [Read-Write] Whether this actor can take damage. Must be true for damage events (e.g. ReceiveDamage()) to be called.
      see: https://www.unrealengine.com/blog/damage-in-ue4
      see: TakeDamage(), ReceiveDamage()
    - ``can_be_in_cluster`` (bool):  [Read-Write] If true, this actor can be put inside of a GC Cluster to improve Garbage Collection performance
    - ``content_bundle_guid`` (Guid):  [Read-Write] The GUID for this actor's content bundle.
    - ``conversation`` (ConversationAsset):  [Read-Write] Assign a Conversation Asset to play. Leave empty for a built-in demo conversation.
    - ``custom_time_dilation`` (float):  [Read-Write] Allow each actor to run at a different time speed. The DeltaTime for a frame is multiplied by the global TimeDilation (in WorldSettings) and this CustomTimeDilation for this actor's tick.
    - ``data_layer_assets`` (Array[DataLayerAsset]):  [Read-Write]
    - ``data_layers`` (Array[ActorDataLayer]):  [Read-Only] DataLayers the actor belongs to.
    - ``default_update_overlaps_method_during_level_streaming`` (ActorUpdateOverlapsMethod):  [Read-Only] Default value taken from config file for this class when 'UseConfigDefault' is chosen for
      'UpdateOverlapsMethodDuringLevelStreaming'. This allows a default to be chosen per class in the matching config.
      For example, for Actor it could be specified in DefaultEngine.ini as:
      
      [/Script/Engine.Actor]
      DefaultUpdateOverlapsMethodDuringLevelStreaming = OnlyUpdateMovable
      
      Another subclass could set their default to something different, such as:
      
      [/Script/Engine.BlockingVolume]
      DefaultUpdateOverlapsMethodDuringLevelStreaming = NeverUpdate
      see: UpdateOverlapsMethodDuringLevelStreaming
    - ``dialogue_runner`` (DialogueRunnerComponent):  [Read-Only] The dialogue runner component on this actor.
    - ``enable_auto_lod_generation`` (bool):  [Read-Write] Whether this actor should be considered or not during HLOD generation.
    - ``find_camera_component_when_view_target`` (bool):  [Read-Write] If true, this actor should search for an owned camera component to view through when used as a view target.
    - ``generate_overlap_events_during_level_streaming`` (bool):  [Read-Write] If true, this actor will generate overlap Begin/End events when spawned as part of level streaming, which includes initial level load.
      You might enable this is in the case where a streaming level loads around an actor and you want Begin/End overlap events to trigger.
      see: UpdateOverlapsMethodDuringLevelStreaming
    - ``hidden`` (bool):  [Read-Write] Allows us to only see this Actor in the Editor, and not in the actual game.
      see: SetActorHiddenInGame()
    - ``hlod_layer`` (HLODLayer):  [Read-Write] The UHLODLayer in which this actor should be included.
    - ``ignores_origin_shifting`` (bool):  [Read-Write] Whether this actor should not be affected by world origin shifting.
    - ``initial_life_span`` (float):  [Read-Write] How long this Actor lives before dying, 0=forever. Note this is the INITIAL value and should not be modified once play has begun.
    - ``input_priority`` (int32):  [Read-Write] The priority of this input component when pushed in to the stack.
    - ``instigator`` (Pawn):  [Read-Write] Pawn responsible for damage and other gameplay events caused by this actor.
    - ``is_editor_only_actor`` (bool):  [Read-Write] Whether this actor is editor-only. Use with care, as if this actor is referenced by anything else that reference will be NULL in cooked builds
    - ``is_spatially_loaded`` (bool):  [Read-Write] Determine if this actor is spatially loaded when placed in a partitioned world.
           If true, this actor will be loaded when in the range of any streaming sources and if (1) in no data layers, or (2) one or more of its data layers are enabled.
           If false, this actor will be loaded if (1) in no data layers, or (2) one or more of its data layers are enabled.
    - ``layers`` (Array[Name]):  [Read-Write] Layers the actor belongs to.  This is outside of the editoronly data to allow hiding of LD-specified layers at runtime for profiling.
    - ``min_net_update_frequency`` (float):  [Read-Write] Used to determine what rate to throttle down to when replicated properties are changing infrequently
    - ``net_cull_distance_squared`` (float):  [Read-Write] Square of the max distance from the client's viewpoint that this actor is relevant and will be replicated.
    - ``net_dormancy`` (NetDormancy):  [Read-Write] Dormancy setting for actor to take itself off of the replication list without being destroyed on clients.
    - ``net_load_on_client`` (bool):  [Read-Write] This actor will be loaded on network clients during map load
    - ``net_priority`` (float):  [Read-Write] Priority for this actor when checking for replication in a low bandwidth or saturated situation, higher priority means it is more likely to replicate
    - ``net_update_frequency`` (float):  [Read-Write] How often (per second) this actor will be considered for replication, used to determine NetUpdateTime
    - ``net_use_owner_relevancy`` (bool):  [Read-Write] If actor has valid Owner, call Owner's IsNetRelevantFor and GetNetPriority
    - ``on_actor_begin_overlap`` (ActorBeginOverlapSignature):  [Read-Write] Called when another actor begins to overlap this actor, for example a player walking into a trigger.
      For events when objects have a blocking collision, for example a player hitting a wall, see 'Hit' events.
      note: Components on both this and the other Actor must have bGenerateOverlapEvents set to true to generate overlap events.
    - ``on_actor_end_overlap`` (ActorEndOverlapSignature):  [Read-Write] Called when another actor stops overlapping this actor.
      note: Components on both this and the other Actor must have bGenerateOverlapEvents set to true to generate overlap events.
    - ``on_actor_hit`` (ActorHitSignature):  [Read-Write] Called when this Actor hits (or is hit by) something solid. This could happen due to things like Character movement, using Set Location with 'sweep' enabled, or physics simulation.
      For events when objects overlap (e.g. walking into a trigger) see the 'Overlap' event.
      note: For collisions during physics simulation to generate hit events, 'Simulation Generates Hit Events' must be enabled.
    - ``on_begin_cursor_over`` (ActorBeginCursorOverSignature):  [Read-Write] Called when the mouse cursor is moved over this actor if mouse over events are enabled in the player controller.
    - ``on_clicked`` (ActorOnClickedSignature):  [Read-Write] Called when the left mouse button is clicked while the mouse is over this actor and click events are enabled in the player controller.
    - ``on_destroyed`` (ActorDestroyedSignature):  [Read-Write] Event triggered when the actor has been explicitly destroyed.
    - ``on_end_cursor_over`` (ActorEndCursorOverSignature):  [Read-Write] Called when the mouse cursor is moved off this actor if mouse over events are enabled in the player controller.
    - ``on_end_play`` (ActorEndPlaySignature):  [Read-Write] Event triggered when the actor is being deleted or removed from a level.
    - ``on_input_touch_begin`` (ActorOnInputTouchBeginSignature):  [Read-Write] Called when a touch input is received over this actor when touch events are enabled in the player controller.
    - ``on_input_touch_end`` (ActorOnInputTouchEndSignature):  [Read-Write] Called when a touch input is received over this component when touch events are enabled in the player controller.
    - ``on_input_touch_enter`` (ActorBeginTouchOverSignature):  [Read-Write] Called when a finger is moved over this actor when touch over events are enabled in the player controller.
    - ``on_input_touch_leave`` (ActorEndTouchOverSignature):  [Read-Write] Called when a finger is moved off this actor when touch over events are enabled in the player controller.
    - ``on_released`` (ActorOnReleasedSignature):  [Read-Write] Called when the left mouse button is released while the mouse is over this actor and click events are enabled in the player controller.
    - ``on_take_any_damage`` (TakeAnyDamageSignature):  [Read-Write] Called when the actor is damaged in any way.
    - ``on_take_point_damage`` (TakePointDamageSignature):  [Read-Write] Called when the actor is damaged by point damage.
    - ``on_take_radial_damage`` (TakeRadialDamageSignature):  [Read-Write] Called when the actor is damaged by radial damage.
    - ``only_relevant_to_owner`` (bool):  [Read-Write] If true, this actor is only relevant to its owner. If this flag is changed during play, all non-owner channels would need to be explicitly closed.
    - ``optimize_bp_component_data`` (bool):  [Read-Write] Whether to cook additional data to speed up spawn events at runtime for any Blueprint classes based on this Actor. This option may slightly increase memory usage in a cooked build.
    - ``pivot_offset`` (Vector):  [Read-Write] Local space pivot offset for the actor, only used in the editor
    - ``primary_actor_tick`` (ActorTickFunction):  [Read-Write] Primary Actor tick function, which calls TickActor().
      Tick functions can be configured to control whether ticking is enabled, at what time during a frame the update occurs, and to set up tick dependencies.
      see: https://docs.unrealengine.com/API/Runtime/Engine/Engine/FTickFunction
      see: AddTickPrerequisiteActor(), AddTickPrerequisiteComponent()
    - ``relevant_for_level_bounds`` (bool):  [Read-Write] If true, this actor's component's bounds will be included in the level's
      bounding box unless the Actor's class has overridden IsLevelBoundsRelevant
    - ``remote_role`` (NetRole):  [Read-Only] Describes how much control the remote machine has over the actor.
    - ``replay_rewindable`` (bool):  [Read-Write] If true, this actor will only be destroyed during scrubbing if the replay is set to a time before the actor existed.
      Otherwise, RewindForReplay will be called if we detect the actor needs to be reset.
      Note, this Actor must not be destroyed by gamecode, and RollbackViaDeletion may not be used.
    - ``replicate_movement`` (bool):  [Read-Write] If true, replicate movement/location related properties.
      Actor must also be set to replicate.
      see: SetReplicates()
      see: https://docs.unrealengine.com/InteractiveExperiences/Networking/Actors
    - ``replicate_using_registered_sub_object_list`` (bool):  [Read-Write] When true the replication system will only replicate the registered subobjects and the replicated actor components list
      When false the replication system will instead call the virtual ReplicateSubobjects() function where the subobjects and actor components need to be manually replicated.
    - ``replicated_movement`` (RepMovement):  [Read-Write] Used for replication of our RootComponent's position and velocity
    - ``replicates`` (bool):  [Read-Write] If true, this actor will replicate to remote machines
      see: SetReplicates()
    - ``role`` (NetRole):  [Read-Only] Describes how much control the local machine has over the actor.
    - ``root_component`` (SceneComponent):  [Read-Write] The component that defines the transform (location, rotation, scale) of this Actor in the world, all other components must be attached to this one somehow
    - ``runtime_grid`` (Name):  [Read-Write] Determine in which partition grid this actor will be placed in the partition (if the world is partitioned).
      If None, the decision will be left to the partition.
    - ``spawn_collision_handling_method`` (SpawnActorCollisionHandlingMethod):  [Read-Write] Controls how to handle spawning this actor in a situation where it's colliding with something else. "Default" means AlwaysSpawn here.
    - ``sprite_scale`` (float):  [Read-Write] The scale to apply to any billboard components in editor builds (happens in any WITH_EDITOR build, including non-cooked games).
    - ``tags`` (Array[Name]):  [Read-Write] Array of tags that can be used for grouping and categorizing.
    - ``update_overlaps_method_during_level_streaming`` (ActorUpdateOverlapsMethod):  [Read-Write] Condition for calling UpdateOverlaps() to initialize overlap state when loaded in during level streaming.
      If set to 'UseConfigDefault', the default specified in ini (displayed in 'DefaultUpdateOverlapsMethodDuringLevelStreaming') will be used.
      If overlaps are not initialized, this actor and attached components will not have an initial state of what objects are touching it,
      and overlap events may only come in once one of those objects update overlaps themselves (for example when moving).
      However if an object touching it *does* initialize state, both objects will know about their touching state with each other.
      This can be a potentially large performance savings during level loading and streaming, and is safe if the object and others initially
      overlapping it do not need the overlap state because they will not trigger overlap notifications.
      
      Note that if 'bGenerateOverlapEventsDuringLevelStreaming' is true, overlaps are always updated in this case, but that flag
      determines whether the Begin/End overlap events are triggered.
      see: bGenerateOverlapEventsDuringLevelStreaming, DefaultUpdateOverlapsMethodDuringLevelStreaming, GetUpdateOverlapsMethodDuringLevelStreaming()
    """
    @property
    def conversation(self) -> ConversationAsset:
        r"""
        (ConversationAsset):  [Read-Write] Assign a Conversation Asset to play. Leave empty for a built-in demo conversation.
        """
        ...
    @conversation.setter
    def conversation(self, value: ConversationAsset) -> None:
        ...
    @property
    def auto_start(self) -> bool:
        r"""
        (bool):  [Read-Write] If true, the conversation starts automatically when the level begins.
        """
        ...
    @auto_start.setter
    def auto_start(self, value: bool) -> None:
        ...
    @property
    def dialogue_runner(self) -> DialogueRunnerComponent:
        r"""
        (DialogueRunnerComponent):  [Read-Only] The dialogue runner component on this actor.
        """
        ...
    def start_conversation(self) -> None:
        r"""
        x.start_conversation() -> None
        Start (or restart) the conversation. Call from Blueprint or C++.
        """
        ...

class QuestAsset(DataAsset):
    r"""
    Quest Asset
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeCore
    - **File**: QuestAsset.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``description`` (Text):  [Read-Write] Quest journal description.
    - ``display_name`` (Text):  [Read-Write] Human-readable quest name (e.g. "The Lost Ring").
    - ``objectives`` (Array[NB_QuestObjective]):  [Read-Write] Ordered list of objectives.
    - ``quest_giver`` (Name):  [Read-Write] The NPC who gives this quest (links to GameContext characters).
    - ``quest_id`` (Name):  [Read-Write] Unique quest identifier (matches QuestStart/QuestComplete tag values in dialogue).
    """
    @property
    def quest_id(self) -> Name:
        r"""
        (Name):  [Read-Only] Unique quest identifier (matches QuestStart/QuestComplete tag values in dialogue).
        """
        ...
    @property
    def display_name(self) -> Text:
        r"""
        (Text):  [Read-Only] Human-readable quest name (e.g. "The Lost Ring").
        """
        ...
    @property
    def description(self) -> Text:
        r"""
        (Text):  [Read-Only] Quest journal description.
        """
        ...
    @property
    def quest_giver(self) -> Name:
        r"""
        (Name):  [Read-Only] The NPC who gives this quest (links to GameContext characters).
        """
        ...
    @property
    def objectives(self) -> Array[NB_QuestObjective]:
        r"""
        (Array[NB_QuestObjective]):  [Read-Only] Ordered list of objectives.
        """
        ...

class BarkSetFactory(Factory):
    r"""
    Bark Set Factory
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeDialogueEditor
    - **File**: BarkSetFactory.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``asset_import_task`` (AssetImportTask):  [Read-Write] Task for importing file via script interfaces
    - ``automated_import_data`` (AutomatedAssetImportData):  [Read-Write] Data for how to import files via the automated command line importing interface
    - ``context_class`` (type(Class)):  [Read-Write] Class of the context object used to help create the object.
    - ``create_new`` (bool):  [Read-Write] The default value to return from CanCreateNew()
    - ``edit_after_new`` (bool):  [Read-Write] true if the associated editor should be opened after creating a new object.
    - ``editor_import`` (bool):  [Read-Write] true if the factory imports objects from files.
    - ``formats`` (Array[str]):  [Read-Write] List of formats supported by the factory. Each entry is of the form "ext;Description" where ext is the file extension.
    - ``supported_class`` (type(Class)):  [Read-Write] The class manufactured by this factory.
    - ``text`` (bool):  [Read-Write] true if the factory imports objects from text.
    """
    ...

class ConversationAssetFactory(Factory):
    r"""
    Conversation Asset Factory
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeDialogueEditor
    - **File**: ConversationAssetFactory.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``asset_import_task`` (AssetImportTask):  [Read-Write] Task for importing file via script interfaces
    - ``automated_import_data`` (AutomatedAssetImportData):  [Read-Write] Data for how to import files via the automated command line importing interface
    - ``context_class`` (type(Class)):  [Read-Write] Class of the context object used to help create the object.
    - ``create_new`` (bool):  [Read-Write] The default value to return from CanCreateNew()
    - ``edit_after_new`` (bool):  [Read-Write] true if the associated editor should be opened after creating a new object.
    - ``editor_import`` (bool):  [Read-Write] true if the factory imports objects from files.
    - ``formats`` (Array[str]):  [Read-Write] List of formats supported by the factory. Each entry is of the form "ext;Description" where ext is the file extension.
    - ``supported_class`` (type(Class)):  [Read-Write] The class manufactured by this factory.
    - ``text`` (bool):  [Read-Write] true if the factory imports objects from text.
    """
    ...

class CSVImporterFactory(Factory):
    r"""
    Imports simple CSV dialogue files into UConversationAsset assets.
    Expected CSV columns: PageId,Speaker,Text,Tags
    Tags are semicolon-delimited key=value pairs, e.g.  Position=Top;HAlign=Center
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeDialogueEditor
    - **File**: CSVImporterFactory.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``asset_import_task`` (AssetImportTask):  [Read-Write] Task for importing file via script interfaces
    - ``automated_import_data`` (AutomatedAssetImportData):  [Read-Write] Data for how to import files via the automated command line importing interface
    - ``context_class`` (type(Class)):  [Read-Write] Class of the context object used to help create the object.
    - ``create_new`` (bool):  [Read-Write] The default value to return from CanCreateNew()
    - ``edit_after_new`` (bool):  [Read-Write] true if the associated editor should be opened after creating a new object.
    - ``editor_import`` (bool):  [Read-Write] true if the factory imports objects from files.
    - ``formats`` (Array[str]):  [Read-Write] List of formats supported by the factory. Each entry is of the form "ext;Description" where ext is the file extension.
    - ``supported_class`` (type(Class)):  [Read-Write] The class manufactured by this factory.
    - ``text`` (bool):  [Read-Write] true if the factory imports objects from text.
    """
    ...

class InkImporterFactory(Factory):
    r"""
    Ink Importer Factory
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeDialogueEditor
    - **File**: InkImporterFactory.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``asset_import_task`` (AssetImportTask):  [Read-Write] Task for importing file via script interfaces
    - ``automated_import_data`` (AutomatedAssetImportData):  [Read-Write] Data for how to import files via the automated command line importing interface
    - ``context_class`` (type(Class)):  [Read-Write] Class of the context object used to help create the object.
    - ``create_new`` (bool):  [Read-Write] The default value to return from CanCreateNew()
    - ``edit_after_new`` (bool):  [Read-Write] true if the associated editor should be opened after creating a new object.
    - ``editor_import`` (bool):  [Read-Write] true if the factory imports objects from files.
    - ``formats`` (Array[str]):  [Read-Write] List of formats supported by the factory. Each entry is of the form "ext;Description" where ext is the file extension.
    - ``supported_class`` (type(Class)):  [Read-Write] The class manufactured by this factory.
    - ``text`` (bool):  [Read-Write] true if the factory imports objects from text.
    """
    ...

class JSONImporterFactory(Factory):
    r"""
    Imports JSON dialogue files into UConversationAsset.
    Expected JSON format:
    {
      "pages": [
        {
           "PageId": "Start",
           "Lines": [ { "Speaker":"Name", "Text":"...", "Tags": { "Key":"Val" } }, ... ],
           "Choices": [ { "Text":"Option", "Tags":{...} }, ... ],
           "Tags": { ... }
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeDialogueEditor
    - **File**: JSONImporterFactory.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``asset_import_task`` (AssetImportTask):  [Read-Write] Task for importing file via script interfaces
    - ``automated_import_data`` (AutomatedAssetImportData):  [Read-Write] Data for how to import files via the automated command line importing interface
    - ``context_class`` (type(Class)):  [Read-Write] Class of the context object used to help create the object.
    - ``create_new`` (bool):  [Read-Write] The default value to return from CanCreateNew()
    - ``edit_after_new`` (bool):  [Read-Write] true if the associated editor should be opened after creating a new object.
    - ``editor_import`` (bool):  [Read-Write] true if the factory imports objects from files.
    - ``formats`` (Array[str]):  [Read-Write] List of formats supported by the factory. Each entry is of the form "ext;Description" where ext is the file extension.
    - ``supported_class`` (type(Class)):  [Read-Write] The class manufactured by this factory.
    - ``text`` (bool):  [Read-Write] true if the factory imports objects from text.
    """
    ...

class NarrativeGameContextFactory(Factory):
    r"""
    Narrative Game Context Factory
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeDialogueEditor
    - **File**: NarrativeGameContextFactory.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``asset_import_task`` (AssetImportTask):  [Read-Write] Task for importing file via script interfaces
    - ``automated_import_data`` (AutomatedAssetImportData):  [Read-Write] Data for how to import files via the automated command line importing interface
    - ``context_class`` (type(Class)):  [Read-Write] Class of the context object used to help create the object.
    - ``create_new`` (bool):  [Read-Write] The default value to return from CanCreateNew()
    - ``edit_after_new`` (bool):  [Read-Write] true if the associated editor should be opened after creating a new object.
    - ``editor_import`` (bool):  [Read-Write] true if the factory imports objects from files.
    - ``formats`` (Array[str]):  [Read-Write] List of formats supported by the factory. Each entry is of the form "ext;Description" where ext is the file extension.
    - ``supported_class`` (type(Class)):  [Read-Write] The class manufactured by this factory.
    - ``text`` (bool):  [Read-Write] true if the factory imports objects from text.
    """
    ...

class NarrativeVariableRegistryFactory(Factory):
    r"""
    Narrative Variable Registry Factory
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeDialogueEditor
    - **File**: NarrativeVariableRegistryFactory.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``asset_import_task`` (AssetImportTask):  [Read-Write] Task for importing file via script interfaces
    - ``automated_import_data`` (AutomatedAssetImportData):  [Read-Write] Data for how to import files via the automated command line importing interface
    - ``context_class`` (type(Class)):  [Read-Write] Class of the context object used to help create the object.
    - ``create_new`` (bool):  [Read-Write] The default value to return from CanCreateNew()
    - ``edit_after_new`` (bool):  [Read-Write] true if the associated editor should be opened after creating a new object.
    - ``editor_import`` (bool):  [Read-Write] true if the factory imports objects from files.
    - ``formats`` (Array[str]):  [Read-Write] List of formats supported by the factory. Each entry is of the form "ext;Description" where ext is the file extension.
    - ``supported_class`` (type(Class)):  [Read-Write] The class manufactured by this factory.
    - ``text`` (bool):  [Read-Write] true if the factory imports objects from text.
    """
    ...

class QuestAssetFactory(Factory):
    r"""
    Quest Asset Factory
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeDialogueEditor
    - **File**: QuestAssetFactory.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``asset_import_task`` (AssetImportTask):  [Read-Write] Task for importing file via script interfaces
    - ``automated_import_data`` (AutomatedAssetImportData):  [Read-Write] Data for how to import files via the automated command line importing interface
    - ``context_class`` (type(Class)):  [Read-Write] Class of the context object used to help create the object.
    - ``create_new`` (bool):  [Read-Write] The default value to return from CanCreateNew()
    - ``edit_after_new`` (bool):  [Read-Write] true if the associated editor should be opened after creating a new object.
    - ``editor_import`` (bool):  [Read-Write] true if the factory imports objects from files.
    - ``formats`` (Array[str]):  [Read-Write] List of formats supported by the factory. Each entry is of the form "ext;Description" where ext is the file extension.
    - ``supported_class`` (type(Class)):  [Read-Write] The class manufactured by this factory.
    - ``text`` (bool):  [Read-Write] true if the factory imports objects from text.
    """
    ...

class YarnImporterFactory(Factory):
    r"""
    Yarn Importer Factory
    
    **C++ Source:**
    
    - **Plugin**: NarrativeBridge
    - **Module**: NarrativeDialogueEditor
    - **File**: YarnImporterFactory.h
    
    **Editor Properties:** (see get_editor_property/set_editor_property)
    
    - ``asset_import_task`` (AssetImportTask):  [Read-Write] Task for importing file via script interfaces
    - ``automated_import_data`` (AutomatedAssetImportData):  [Read-Write] Data for how to import files via the automated command line importing interface
    - ``context_class`` (type(Class)):  [Read-Write] Class of the context object used to help create the object.
    - ``create_new`` (bool):  [Read-Write] The default value to return from CanCreateNew()
    - ``edit_after_new`` (bool):  [Read-Write] true if the associated editor should be opened after creating a new object.
    - ``editor_import`` (bool):  [Read-Write] true if the factory imports objects from files.
    - ``formats`` (Array[str]):  [Read-Write] List of formats supported by the factory. Each entry is of the form "ext;Description" where ext is the file extension.
    - ``supported_class`` (type(Class)):  [Read-Write] The class manufactured by this factory.
    - ``text`` (bool):  [Read-Write] true if the factory imports objects from text.
    """
    ...

