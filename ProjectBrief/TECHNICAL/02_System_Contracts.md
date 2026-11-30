# System Contracts and Interface Sketches

These are behavior contracts, not fully implemented code. Claude must adapt them to the project's actual codebase.

## Stable IDs

Use namespaced IDs such as `World.W01.Echoes`, `Quest.W01.ArchiveEntry`, `Ability.MemoryVision`, `Item.AnchorFragment.W01`. IDs must not change after release without migration support.

## Interfaces

### Interactable
- `CanInteract(Interactor) -> bool`
- `GetPrompt(Interactor) -> LocalizedPromptData`
- `Interact(Interactor, Context) -> InteractionResult`

### World travel request
- `RequestTravel(WorldId, ArrivalPointId, TravelContext)`
- `CanTravel(WorldId) -> ValidationResult`
- `OnTravelStarted/OnTravelReady/OnTravelFailed`

### Quest objective
- Stable objective ID
- State: locked/available/active/completed/failed/skipped
- Completion predicate (event/tag/data condition)
- Optional objective flag
- Reward/consequence record

### Ability definition
- Ability ID
- Input mapping ID
- Activation type
- Charge/cooldown policy
- Target validation
- Cost/limit
- Feedback VFX/audio references
- Cross-world usage tags

### Creature definition
- Species/specimen ID
- Skeletal mesh and skeleton references
- Scale range and movement profile
- Perception profile
- Behavior set and state machine/behavior tree
- Habitat tags and territory rules
- Animation set
- Audio set
- Combat/avoidance capabilities
- License/source references

## Event naming

Use consistent gameplay events such as `World.AnchorRestored`, `Quest.ObjectiveCompleted`, `Ability.Activated`, `Portal.TravelStarted`, `Research.EvidenceRecorded`, `Train.ModuleInstalled`. Avoid stringly-typed messages scattered in code.

## Error handling

Every system returns explicit success/failure plus a reason code for logs and UI. Never silently fail on travel, saving, item consumption or quest completion.
