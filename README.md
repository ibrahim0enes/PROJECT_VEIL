# PROJECT VEIL

Unreal Engine 5.8 C++ prototype of a Focus execution mechanic built with the Gameplay Ability System (GAS).

## Controls

| Key | Action |
|---|---|
| Q | Toggle Focus: time slows down |
| Left mouse | Mark or unmark the aimed NPC (max 5, range 15 m) |
| E | Execute all marked targets |

## Flow

1. **Focus (GA_Focus):** world and player slow down. Camera look and selection stay real time.
2. **Execution (GA_FocusExecution):** targets are sorted from nearest to farthest. For each target:
   teleport next to it, camera travels to a framed shot, attack montage plays, the hit frame neutralizes the NPC.
3. The NPC plays a hit reaction, then turns into a ragdoll.
4. When the queue is empty, time, input and camera go back to normal.

## Key classes (`Source/PROJECT_VEIL`)

| Class | Role |
|---|---|
| `GA_Focus` | Focus state and target marking |
| `GA_FocusExecution` | Target queue, teleport, camera wait, attack, neutralize effect |
| `ExecutionCameraComponent` | Real-time eased camera travel and per-target framing |
| `TimeDilationComponent` | Tag-driven global slow motion, player compensation during execution |
| `TargetingComponent` | Aim trace, selection list |
| `NPCCharacter` | Targetable NPC with its own ASC, hit reaction and ragdoll |
| `AnimNotify_SendGameplayEvent` | Sends the hit event from the montage |

Gameplay state lives in gameplay tags (`State.Focus`, `State.Executing`, `State.Neutralized`).
Timers are not used during execution: global time dilation would slow them down. Progress is driven by animation and gameplay events.

## Maps

- `Content/ThirdPerson/Lvl_ThirdPerson`: default map with patrolling NPCs.
- `Content/ThirdPerson/Lvl_FocusTest`: test course, including Focus while airborne.

## Third-party assets (not in this repository)

The sword and sword animations come from paid Fab packs. Their license does not allow redistribution, so they are git-ignored.
Without them the project still opens and runs, but the sword and the two montages below show as missing references.

| Pack | Expected location |
|---|---|
| One Handed Sword Animation V1 | `Content/OneHandSwordV1/` |
| Medieval Sword | `Content/MedievalSword/` |

Assets created from them, under `Content/ThirdParty/`:
- `AM_FocusSwordAttack`: retargeted `Attack4_IP`, `Event.Focus.Hit` notify on the hit frame.
- `AM_NPC_HitReaction`: retargeted `Attack4_React_IP`.

Fallback without the packs: set `Attack Montage` in `BPGA_FocusExecution` to `Content/Animations/AM_FocusAttack`, and leave `Hit Reaction Montage` on the NPC empty (it goes straight to ragdoll).

## Known limits

- The teleport point is not checked for walls or other NPCs.
- Single player only.
