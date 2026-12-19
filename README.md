<div align="center">

# PROJECT VEIL

**A slow-motion, multi-target Focus execution mechanic built on Unreal Engine 5 and the Gameplay Ability System**

![Unreal Engine](https://img.shields.io/badge/Unreal%20Engine-5.8-0E1128?logo=unrealengine&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)
![GAS](https://img.shields.io/badge/Gameplay%20Ability%20System-native%20tags-6A5ACD)
![Platform](https://img.shields.io/badge/platform-Win64-lightgrey)
![Mode](https://img.shields.io/badge/mode-single%20player-success)

*Press Q and time slows down. Mark up to five enemies. Press E, and the character chains through them one by one,*
*while a dedicated camera frames every strike.*

</div>

---

## Table of Contents

1. [Overview](#1-overview)
2. [Controls](#2-controls)
3. [The Player Experience](#3-the-player-experience)
4. [Architecture at a Glance](#4-architecture-at-a-glance)
5. [Gameplay Tags: The Single Source of Truth](#5-gameplay-tags-the-single-source-of-truth)
6. [State Machine](#6-state-machine)
7. [Execution Sequence, Step by Step](#7-execution-sequence-step-by-step)
8. [The Time Model](#8-the-time-model)
9. [The Execution Camera](#9-the-execution-camera)
10. [Targeting and the Focus HUD](#10-targeting-and-the-focus-hud)
11. [Neutralizing an NPC](#11-neutralizing-an-npc)
12. [Class Reference](#12-class-reference)
13. [Tunable Settings](#13-tunable-settings)
14. [Design Decisions](#14-design-decisions)
15. [Project Structure](#15-project-structure)
16. [Getting Started](#16-getting-started)
17. [Debugging and Logs](#17-debugging-and-logs)
18. [Known Limits and Next Steps](#18-known-limits-and-next-steps)

---

## 1. Overview

PROJECT VEIL is a gameplay prototype of a **Focus** ability in the spirit of modern stealth action games.

| Phase | What happens |
|---|---|
| **Focus** | The world slows to 10% speed. The player aims at enemies and marks them. |
| **Execution** | Marked enemies are sorted nearest first. For each one, the player teleports next to it, a cinematic camera travels to a framed shot, a sword strike plays and the enemy is neutralized. |
| **Return** | When the last target falls, time, input and camera return to normal. |

The project is about **systems design**, not content. The interesting parts are:

- **GAS used as an architecture, not only for abilities.** Every state is a gameplay tag. Components react to tags and never talk to each other directly.
- **A time model that survives slow motion.** The world is slowed, the player is compensated, the camera runs on real time, and the sequence never relies on timers.
- **A custom camera component** that takes over from the spring arm camera, travels with eased interpolation in real seconds, and tells the ability when the shot is ready.

> **Scope:** single player, C++ first, Blueprints only for data (asset references and tuning). Visual effects were intentionally left out.

---

## 2. Controls

| Input | Action | Note |
|---|---|---|
| `W A S D` | Move | Blocked during Execution |
| Mouse | Look | Blocked during Execution |
| `Space` | Jump | Focus also works in the air |
| **`Q`** | **Toggle Focus** | Press again to leave Focus |
| **Left mouse** | **Mark / unmark** the enemy under the crosshair | Max 5 targets, range 15 m |
| **`E`** | **Execute** all marked targets | Only in Focus, with at least one mark |

---

## 3. The Player Experience

```mermaid
flowchart LR
    A([Normal play]) -->|Q| B["Focus<br/>world at 10% speed"]
    B -->|Left mouse on enemy| C["Target marked<br/>HUD marker + counter"]
    C -->|Left mouse again| B
    C -->|more marks, max 5| C
    B -->|Q| A
    C -->|E| D["Execution starts<br/>queue sorted nearest first"]
    D --> E[Teleport next to target]
    E --> F[Camera travels to a framed shot]
    F --> G[Sword strike]
    G --> H["Enemy hit reaction<br/>then ragdoll"]
    H -->|targets left| E
    H -->|queue empty| A
```

---

## 4. Architecture at a Glance

The player character is a thin owner. It holds the **Ability System Component (ASC)** and a set of independent components. Input becomes gameplay events. Abilities change tags. Components listen to tags.

```mermaid
flowchart TB
    subgraph Player["APROJECT_VEILCharacter (player)"]
        direction TB
        Input["Enhanced Input<br/>Q / LMB / E"]
        ASC[("Ability System Component<br/>owned tags")]
        TC["UTargetingComponent<br/>aim trace, selection"]
        TDC["UTimeDilationComponent<br/>global slow motion"]
        EC["UExecutionCameraComponent<br/>cinematic camera"]
        FC["FollowCamera<br/>spring arm camera"]
    end

    subgraph Abilities["Gameplay Abilities"]
        GAF["UGA_Focus"]
        GAE["UGA_FocusExecution<br/>(BPGA_FocusExecution)"]
    end

    subgraph Enemy["ANPCCharacter (enemy)"]
        NASC[("NPC ASC")]
        AI["AI Controller<br/>Behavior Tree patrol"]
    end

    HUD["UFocusHUDWidget"]
    Notify["UAnimNotify_SendGameplayEvent<br/>in the attack montage"]
    GE["GE_Neutralize"]

    Input -->|"activation / gameplay events"| ASC
    ASC --> GAF
    ASC --> GAE
    GAF -->|"adds State.Focus"| ASC
    GAE -->|"adds State.Executing"| ASC
    ASC -. "tag events" .-> TC
    ASC -. "tag events" .-> TDC
    ASC -. "tag events" .-> EC
    EC <-->|"handover"| FC
    GAF -->|"ToggleSelection"| TC
    GAE -->|"reads selection"| TC
    GAE -->|"FrameShot"| EC
    EC -->|"Event.Camera.Arrived"| ASC
    Notify -->|"Event.Focus.Hit"| ASC
    GAE -->|"applies"| GE
    GE -->|"grants State.Neutralized"| NASC
    NASC -. "tag event: stop AI" .-> AI
    TC -->|"delegates"| HUD
```

**Three rules hold the design together:**

1. **Tags are the only shared state.** No component keeps its own `bIsFocused` or `bIsExecuting` flag.
2. **Nobody calls across systems.** The camera does not know about the ability. The time component knows about neither. They meet through tags and gameplay events on the ASC.
3. **Progress is event driven.** A montage blend out, an anim notify and a camera arrival event move the sequence forward. There is no timer anywhere in the execution flow.

---

## 5. Gameplay Tags: The Single Source of Truth

All tags are **native tags** declared in C++ (`VeilGameplayTags.h`), so code never depends on a typed string.

| Tag | Kind | Added by | Read by |
|---|---|---|---|
| `Ability.Focus` | Ability identity | `UGA_Focus` asset tag | Character (toggle), `UGA_FocusExecution` (cancels it) |
| `Ability.FocusExecution` | Ability identity | `UGA_FocusExecution` asset tag | |
| `State.Focus` | State | `UGA_Focus` while active | Time dilation, targeting tick, HUD, Execution requirement |
| `State.Executing` | State | `UGA_FocusExecution` while active | Time compensation, camera control, movement and look lock, blocks Focus |
| `State.Neutralized` | State | `GE_Neutralize` (Infinite effect) on the NPC | NPC reaction, targetability |
| `Event.Focus.Mark` | Event | Left mouse | `UGA_Focus` |
| `Event.Focus.Execute` | Event | `E` key | Triggers `UGA_FocusExecution` |
| `Event.Focus.Hit` | Event | Anim notify on the strike frame | `UGA_FocusExecution` |
| `Event.Camera.Arrived` | Event | Execution camera after a travel | `UGA_FocusExecution` |

### Who reacts to which state

| System | `State.Focus` | `State.Executing` |
|---|---|---|
| Global time | Slowed to 0.1 | Slowed to 0.1 |
| Player time | Slowed (0.1) | **Compensated** (back to 1.0) |
| Targeting tick | On | Off |
| Focus HUD | Visible | Hidden |
| Movement and jump input | Free | Blocked |
| Look input | Free | Blocked |
| Active camera | FollowCamera | ExecutionCamera |

---

## 6. State Machine

```mermaid
stateDiagram-v2
    [*] --> Normal
    Normal --> Focus: Q / GA_Focus activates, +State.Focus
    Focus --> Normal: Q / CancelAbilities(Ability.Focus)
    Focus --> Focus: Left mouse / toggle mark
    Focus --> Executing: E with marks / +State.Executing, GA_Focus cancelled
    Executing --> Normal: queue empty or attack interrupted

    state Executing {
        [*] --> NextTarget
        NextTarget --> Teleport: valid target found
        NextTarget --> [*]: no targets left
        Teleport --> CameraTravel: FrameShot returns true
        Teleport --> Attack: FrameShot returns false
        CameraTravel --> Attack: Event.Camera.Arrived
        Attack --> Attack: Event.Focus.Hit / apply GE_Neutralize
        Attack --> NextTarget: montage blend out
    }
```

Activation guards, enforced by GAS itself:

| Ability | Required tags | Blocked by | Owned while active | Cancels |
|---|---|---|---|---|
| `UGA_Focus` | | `State.Executing` | `State.Focus` | |
| `UGA_FocusExecution` | `State.Focus` | | `State.Executing` | `Ability.Focus` |

`UGA_FocusExecution::CanActivateAbility` adds data checks on top: an attack montage and a neutralize effect must be assigned, and the selection must not be empty. A failed `E` press simply does nothing.

---

## 7. Execution Sequence, Step by Step

```mermaid
sequenceDiagram
    autonumber
    actor P as Player
    participant Ch as Character
    participant ASC as Player ASC
    participant GA as GA_FocusExecution
    participant TC as TargetingComponent
    participant Cam as ExecutionCamera
    participant Mtg as Attack Montage
    participant NPC as NPC

    P->>Ch: E
    Ch->>ASC: HandleGameplayEvent(Event.Focus.Execute)
    ASC->>GA: trigger, CanActivateAbility
    Note over ASC: +State.Executing (before ActivateAbility)<br/>GA_Focus cancelled, -State.Focus
    ASC-->>Cam: tag event, TakeControl (invisible handover)
    GA->>TC: GetSelectedTargets()
    GA->>GA: BuildTargetQueue (weak pointers, sorted by distance)
    GA->>TC: ClearSelection()
    GA->>GA: StartListeningForHits, StartListeningForCamera

    loop For each valid target
        GA->>GA: CurrentTarget = target (hit ticket)
        GA->>Ch: TeleportToTarget (AttackDistance in front, facing it)
        GA->>Cam: FrameShot(player, target)
        alt Travel duration > 0
            Cam-->>GA: true, bAwaitingCamera = true
            Note over Cam: eased travel in real seconds,<br/>then ArrivalHold
            Cam->>ASC: Event.Camera.Arrived
            ASC->>GA: OnCameraArrived, use ticket, PlayAttack()
        else Hard cut or no camera
            Cam-->>GA: false
            GA->>Mtg: PlayAttack() immediately
        end
        Mtg->>ASC: AnimNotify, Event.Focus.Hit
        ASC->>GA: OnHitEventReceived, use ticket
        GA->>NPC: apply GE_Neutralize
        Note over NPC: +State.Neutralized<br/>AI stops, hit reaction, ragdoll
        Mtg-->>GA: OnBlendOut, ProcessNextTarget()
    end

    GA->>GA: EndAbility
    Note over ASC: -State.Executing
    ASC-->>Cam: tag event, ReleaseControl
    Note over Ch: time, input and camera back to normal
```

### Two tickets keep the sequence honest

The ability opens **one** listener for hits and **one** for camera arrivals at the start, and keeps them for the whole sequence. Each listener is guarded by a ticket:

| Ticket | Set when | Used up when | Protects against |
|---|---|---|---|
| `CurrentTarget` | Before teleporting to a target | `Event.Focus.Hit` arrives | Double hits, hits after the target is done. If the blend out arrives while the ticket is still set, a warning reports a montage without a hit notify. |
| `bAwaitingCamera` | `FrameShot` started a travel | `Event.Camera.Arrived` arrives | Attacking twice, reacting to an arrival nobody asked for |

Why not open a new listener per target? A target whose hit never arrives would leave its listener alive, and the next strike would be handled twice.

### Robustness details

- The queue holds `TWeakObjectPtr`. The ability does not own NPCs. A destroyed NPC becomes null instead of a dangling pointer.
- Every step re-checks `ITargetable::IsActorTargetable`, so a target that became invalid during the sequence is skipped.
- The montage's `OnCompleted` is intentionally **not** bound. `OnBlendOut` fires earlier and chains smoothly. `OnInterrupted` and `OnCancelled` end the sequence as cancelled.
- The camera **stops ticking before** it broadcasts arrival. The broadcast is synchronous: the listener may start the next travel inside the same call, and that new travel must not be switched off afterwards.

---

## 8. The Time Model

Slow motion is the hardest part of this mechanic. Unreal's global time dilation slows **everything** that runs on game time, including timers, `WaitDelay` tasks and the player camera manager's blends.

| Clock | Focus | Executing | How |
|---|---|---|---|
| World (NPCs, physics) | 0.1x | 0.1x | `SetGlobalTimeDilation(0.1)` |
| Player character | 0.1x | **1.0x** | `CustomTimeDilation = 1 / actualGlobal` |
| Execution camera | | **real time** | `FApp::GetDeltaTime()` (undilated) |
| NPC hit reaction | | **real speed** | montage play rate `1 / globalDilation` |
| Mouse look and selection | real time | locked | input is not dilated |

```mermaid
flowchart LR
    T["State tag added or removed"] --> U["UpdateTimeDilation()"]
    U --> S{"Any SlowingTag?<br/>Focus, Executing"}
    S -->|no| N["Global = 1.0<br/>Player = 1.0"]
    S -->|yes| G["Global = 0.1"]
    G --> R["Read back the ACTUAL global value<br/>(the engine may clamp it)"]
    R --> C{"Any CompensateOwnerTag?<br/>Executing"}
    C -->|no| P1["Player = 1.0<br/>feels 0.1x"]
    C -->|yes| P2["Player = 1 / actual<br/>feels 1.0x"]
```

**Why the actual value is read back:** the engine clamps global dilation. Compensating with the requested value instead of the applied one would make the player too fast or too slow.

**Why there are no timers in the execution flow:** a 0.05 s timer under 0.1x global dilation took about 0.5 s of real time when measured. Everything that advances the sequence is tied either to the compensated player animation (notify, blend out) or to real time (camera).

**Why the engine camera blend is not used:** `SetViewTargetWithBlend` runs inside the `PlayerCameraManager`, which is not compensated. The blend would crawl at 10% speed.

---

## 9. The Execution Camera

`UExecutionCameraComponent` is a `UCameraComponent` subclass attached to the character but using **absolute location and rotation**. It behaves like a camera operator standing in the world, not like a camera glued to a spring arm.

### Handover

```mermaid
sequenceDiagram
    participant ASC as Player ASC
    participant EC as ExecutionCamera
    participant FC as FollowCamera

    ASC-->>EC: +State.Executing
    EC->>EC: copy FollowCamera location, rotation, FOV
    EC->>EC: Activate()
    EC->>FC: Deactivate()
    Note over EC,FC: Same position, same lens: the switch is invisible.<br/>Activate first, deactivate second: never zero active cameras.
    ASC-->>EC: -State.Executing
    EC->>FC: Activate()
    EC->>EC: Deactivate(), stop ticking
```

The character passes its follow camera in explicitly from `PostInitializeComponents`, before any component `BeginPlay`. Searching the owner for "a camera component" could return the execution camera itself.

### Framing a shot (`FrameShot`)

Top view. `A` is the attacker after the teleport, `T` is the target, `F` is the focus point.

```
                                ● Camera
                               ╱
               ShotDistance   ╱   looks at F, pitch -15°
                 350 cm      ╱
                            ╱  ShotYawOffset = 35°
                           ╱   from the facing direction
        A ●──────────────( F )──────────────● T
          │        F = midpoint + 50 cm up
          └──────── facing direction (A → T) ────────►
```

```cpp
FacingYaw  = (Target - Subject).Rotation().Yaw;
FocusPoint = (Subject + Target) * 0.5 + FVector(0, 0, FocusHeight);
ShotDir    = FRotator(ShotPitch, FacingYaw + ShotYawOffset, 0).Vector();
CameraLoc  = FocusPoint - ShotDir * ShotDistance;
CameraRot  = ShotDir.Rotation();   // looks straight at the focus point
```

Both characters stay in frame because the camera looks at the **midpoint**. The yaw offset gives a three-quarter view instead of a flat side shot.

### Travel

```mermaid
flowchart LR
    A["StartTravel(location, rotation, duration)"] --> B{"duration > 0?"}
    B -->|no| C["Snap to the shot<br/>return false<br/>hard cut, no arrival event"]
    B -->|yes| D["Save start and end<br/>elapsed = 0, enable tick<br/>return true"]
    D --> E["Tick: elapsed += FApp::GetDeltaTime()"]
    E --> F["alpha = clamp(elapsed / duration)<br/>eased = InterpEaseInOut(alpha, 2)"]
    F --> G["location = Lerp(start, end, eased)<br/>rotation = Slerp(start, end, eased)"]
    G --> H{"elapsed >= duration + ArrivalHold?"}
    H -->|no| E
    H -->|yes| I["Disable tick, THEN<br/>send Event.Camera.Arrived"]
```

| Choice | Reason |
|---|---|
| `FApp::GetDeltaTime()` | Real seconds. The camera moves at the same speed in slow motion. |
| `InterpEaseInOut` | Soft start and soft stop, like a real camera move. Exponent 1 is linear. |
| `FQuat::Slerp` | Shortest rotation path. Interpolating an `FRotator` from 179° to -179° spins almost a full turn. |
| `ArrivalHold` | A short still moment after arriving, so the viewer can read the shot before the strike. |
| Tick only while traveling | Zero cost when idle. Tick group `TG_PostUpdateWork`, after the character has moved. |
| `bool` return | Duration 0 means no event will ever come, so the ability must not wait for one. |

---

## 10. Targeting and the Focus HUD

### `UTargetingComponent`

- **Ticks only while `State.Focus` is present.** Outside Focus it costs nothing.
- **Aim trace:** a line trace on `ECC_Visibility` from the player's view point, long enough to reach `Radius` beyond the character. The character and its attached actors (the sword) are ignored.
- **Valid target** = `ITargetable::IsActorTargetable(actor)` **and** within `Radius` (1500 cm).
- **Selection:** `ToggleSelection` adds or removes, capped at `MaxSelectedTargets` (5). `PruneSelection` runs every tick and drops targets that were neutralized or walked out of range.
- **Delegates** `OnSelectionChanged` and `OnTargetingActiveChanged` drive the HUD. The HUD never polls the ability.
- A custom object channel `Targetable` (`ECC_GameTraceChannel1`) and the `TargetableTrigger` collision preset exist for overlap queries. `FindTargets()` (sphere overlap) is kept as a Blueprint-callable debug helper.

### `ITargetable`

```cpp
static bool ITargetable::IsActorTargetable(AActor* Actor)
{
    return IsValid(Actor)
        && Actor->Implements<UTargetable>()
        && ITargetable::Execute_IsTargetable(Actor);
}
```

One function decides targetability for the whole project. The aim trace, the selection pruning and the execution queue all call it. An NPC is targetable when it is **not neutralized** and its `bIsTargetingDisabled` flag is off.

### `UFocusHUDWidget`

A C++ abstract widget with a Blueprint layout (`WBP_FocusHUD`):

| Bound widget | Purpose |
|---|---|
| `AimMarker` | Follows the enemy under the crosshair |
| `MarkerCanvas` | Holds a **pool** of selection markers, created once (`MaxSelectedTargets` widgets) |
| `CounterText` | `2 / 5`, turns orange when full |

Markers are projected from world to screen every frame and hidden when the target is behind the camera. One pool on one canvas was chosen over a widget component per NPC: fewer widgets, one place to style, no per-actor setup.

---

## 11. Neutralizing an NPC

Neutralization is a **gameplay effect**, not a function call on the NPC.

```mermaid
flowchart TB
    H["Event.Focus.Hit<br/>anim notify on the strike frame"] --> A["GA: MakeOutgoingGameplayEffectSpec(GE_Neutralize)"]
    A --> B["Source ASC: ApplyGameplayEffectSpecToTarget(NPC ASC)"]
    B --> C["GE_Neutralize: Infinite<br/>grants State.Neutralized"]
    C --> D["NPC tag event: HandleNeutralized()"]
    D --> E1["1. AI: StopMovement, BrainComponent StopLogic"]
    D --> E2["2. Movement: stop, DisableMovement"]
    D --> E3["3. Capsule: NoCollision"]
    D --> F{"HitReactionMontage<br/>assigned and playing?"}
    F -->|yes| G["Play at rate 1 / globalDilation<br/>readable during slow motion"]
    G --> I["On blend out or interruption"]
    I --> R["StartRagdoll(): Ragdoll profile, SimulatePhysics"]
    F -->|no| R
```

| Why a GameplayEffect? | |
|---|---|
| Infinite duration | An instant effect cannot keep a tag alive. |
| Tag on the target | The NPC reacts to its own state. The player ability does not need to know NPC internals. |
| Data driven | Effect context, removal by handle, immunity and tuning come for free. |

The NPC has its **own ASC**, initialized in `BeginPlay` with itself as owner and avatar, so it works even before an AI controller possesses it. There is no attribute set: being neutralized is a state, not a number.

The ragdoll starts at the **beginning** of the hit reaction's blend out. The last reaction pose is handed to physics before the body blends back to idle, so the enemy never stands up again for a frame.

---

## 12. Class Reference

| Class | Base | Responsibility |
|---|---|---|
| `APROJECT_VEILCharacter` | `ACharacter`, `IAbilitySystemInterface` | Owns the ASC and components. Grants startup abilities. Maps input to ability activation and gameplay events. Blocks move and look by tag. |
| `UGA_Focus` | `UGameplayAbility` | Focus state. Clears the old selection, listens for `Event.Focus.Mark` in a loop, toggles the aimed target. |
| `UGA_FocusExecution` | `UGameplayAbility` (abstract) | Builds and runs the target queue: teleport, camera, attack, neutralize. Blueprint child `BPGA_FocusExecution` provides the montage and the effect. |
| `UExecutionCameraComponent` | `UCameraComponent` | Takes over the view on `State.Executing`, frames shots, travels in real time, announces arrival. |
| `UTimeDilationComponent` | `UActorComponent` | Sole owner of global time dilation. Tag driven, compensates its owner. Restores 1.0 on `EndPlay`. |
| `UTargetingComponent` | `UActorComponent` | Aim trace, range check, selection list, pruning, debug drawing, delegates. |
| `ANPCCharacter` | `ACharacter`, `ITargetable`, `IAbilitySystemInterface` | Enemy with its own ASC. Reacts to `State.Neutralized`: AI off, hit reaction, ragdoll. |
| `ITargetable` | `UInterface` | `IsTargetable()` Blueprint native event plus the static `IsActorTargetable()` helper. |
| `UAnimNotify_SendGameplayEvent` | `UAnimNotify` | Generic notify that sends any `EventTag` to the mesh owner's ASC. Silent without an ASC (montage preview). Shows the tag name on the timeline. |
| `UFocusHUDWidget` | `UUserWidget` (abstract) | Aim marker, pooled selection markers, counter. |
| `VeilTags` | namespace | Native gameplay tag declarations. |

**Conventions used across the code**

- Owned references use `TObjectPtr`. Non-owned references (NPCs, sibling components, the ASC) use `TWeakObjectPtr`.
- Every class has its own log category (`LogFocus`, `LogFocusExecution`, `LogExecutionCamera`, `LogTimeDilation`, `LogTargeting`, `LogNPC`, `LogFocusHUD`, `LogAnimNotifyGAS`).
- `Super` first in `BeginPlay`, `PossessedBy` and `PostInitializeComponents`. `Super` last in `EndPlay`, `EndAbility` and `NativeDestruct`.
- Every tag subscription is removed in `EndPlay`, and every component syncs once with the current tags in `BeginPlay`, so a late subscriber never misses a state.

---

## 13. Tunable Settings

C++ defaults. All of them are exposed as Blueprint defaults and can be tuned without recompiling.

| Owner | Setting | Default | Effect |
|---|---|---|---|
| `TimeDilationComponent` | `SlowTimeDilation` | `0.1` | World speed during Focus and Execution |
| | `SlowingTags` | Focus, Executing | Tags that slow the world |
| | `CompensateOwnerTags` | Executing | Tags that bring the player back to normal speed |
| `TargetingComponent` | `Radius` | `1500 cm` | Selection range |
| | `MaxSelectedTargets` | `5` | Selection cap |
| | `bDrawDebug` | `true` | Trace and selection debug drawing |
| `GA_FocusExecution` | `AttackDistance` | `100 cm` | Landing distance in front of the target (150 cm in `BPGA_FocusExecution` for the sword) |
| | `AttackMontage` | none | Required |
| | `AttackPlayRate` | `1.0` | Strike speed |
| | `NeutralizeEffect` | none | Required (`GE_Neutralize`) |
| `ExecutionCameraComponent` | `ShotYawOffset` | `35°` | Camera angle around the action |
| | `ShotPitch` | `-15°` | Looks down slightly |
| | `ShotDistance` | `350 cm` | Distance from the focus point |
| | `FocusHeight` | `50 cm` | Aim point above the midpoint |
| | `TravelDuration` | `0.35 s` | Real seconds per camera move. `0` = hard cut |
| | `EaseExponent` | `2.0` | Ease in and out strength |
| | `ArrivalHold` | `0.15 s` | Still moment before the strike |
| | `ControlTags` | Executing | Tags that give this camera the view |
| `PROJECT_VEILCharacter` | `MovementBlockedTags` | Executing | Blocks move and jump |
| | `LookBlockedTags` | Executing | Blocks look |
| | `StartupAbilities` | | `GA_Focus`, `BPGA_FocusExecution` |
| `NPCCharacter` | `HitReactionMontage` | none | Empty = ragdoll immediately |
| | `bIsTargetingDisabled` | `false` | Per-instance opt out |

---

## 14. Design Decisions

| # | Decision | Why | Rejected alternatives |
|---|---|---|---|
| 1 | **Tags are the single source of truth** for every state | Systems coordinate without knowing each other | Manual bools, `SetIgnoreMoveInput`, abilities coordinating each other |
| 2 | Player ASC on the **Pawn**, initialized in `PossessedBy` | Single player, so a PlayerState adds complexity for nothing. A guard prevents double grants on repossess | ASC on the PlayerState |
| 3 | **Input becomes gameplay events**; Execution is triggered by `Event.Focus.Execute` | The character does not know ability rules; each ability checks its own conditions | Lyra-style input tag binding |
| 4 | Time dilation lives in **its own component**, driven by tags | Abilities never touch time. One owner, no conflicts | Setting dilation inside the abilities |
| 5 | **No timers or `WaitDelay`** in the execution flow | They slow down with global dilation (measured 10x) | Delay-based sequencing |
| 6 | Selection by **aim and click**, 5 targets, 15 m | Close to the reference feel, easy to read | A widget component per NPC for markers |
| 7 | Queue sorted **once**, by distance from the start position | Predictable order | Greedy "nearest from the current position" at each step |
| 8 | Hit moment from a **generic anim notify** | Tied to the compensated animation, reusable for any event | Built-in notify (logs errors without an ASC), one notify class per event |
| 9 | **One hit listener plus a ticket** | Prevents double handling of strikes | One listener per target, binding `OnCompleted` |
| 10 | NPC has its **own ASC**, no attribute set | Neutralization is a state, not a health value | A health attribute |
| 11 | Neutralization is an **Infinite GameplayEffect** granting a tag | Keeps the tag alive, data driven, removable | Adding a loose tag, calling an NPC function |
| 12 | **One targetability helper** (`ITargetable::IsActorTargetable`) | The rule exists in exactly one place | Duplicated checks |
| 13 | **Independent camera operator** component | Full control over path and timing, free from spring arm collision and lag | `SetViewTargetWithBlend` (not compensated), spring arm lag (no easing control), Level Sequence |
| 14 | **Real-time eased travel**, hard cut only as a fallback | Camera transitions are the core of the feel and must not crawl in slow motion | Control rotation hard cut |
| 15 | **Frame first, then act** (`Event.Camera.Arrived`) | Every strike happens inside a composed shot | A fixed delay, the camera calling the ability directly |
| 16 | Hit reaction, then **ragdoll on blend out** | Readable reaction, no stand-up pop | A timer before the ragdoll, a neutralized bool |
| 17 | Paid assets **stay out of Git** | The license does not allow redistribution | Committing them |

Out of scope by design: Motion Warping, visual effects, Level Sequences, moving the patrol Behavior Tree to C++, multiplayer.

---

## 15. Project Structure

```
PROJECT_VEIL/
├── Config/
│   └── DefaultEngine.ini           # "Targetable" object channel + TargetableTrigger preset
├── Content/
│   ├── AI/                         # BP_AI (NPC), BT_AI, BB_AI, AC_Brain_NPC, patrol task
│   ├── Animations/                 # AM_FocusAttack (fallback attack montage)
│   ├── GA/                         # BPGA_FocusExecution, GE_Neutralize
│   ├── Input/                      # IA_Focus, IA_FocusMark, IA_FocusExecute, IMC_Default
│   ├── ThirdPerson/
│   │   ├── Blueprints/             # BP_ThirdPersonCharacter, PlayerController, GameMode
│   │   ├── Lvl_ThirdPerson.umap    # default map with patrolling NPCs
│   │   └── Lvl_FocusTest.umap      # test course: jump, airborne Focus, ramps
│   ├── UI/                         # WBP_FocusHUD, WBP_SelectedMarker
│   └── ThirdParty/                 # (git-ignored) montages made from Fab packs
└── Source/PROJECT_VEIL/
    ├── PROJECT_VEILCharacter.*     # player: ASC, input, components
    ├── GA_Focus.*                  # Focus ability
    ├── GA_FocusExecution.*         # Execution ability
    ├── ExecutionCameraComponent.*  # cinematic camera
    ├── TimeDilationComponent.*     # slow motion owner
    ├── TargetingComponent.*        # aim and selection
    ├── FocusHUDWidget.*            # HUD
    ├── NPCCharacter.*              # enemy
    ├── Targetable.*                # targetability interface
    ├── AnimNotify_SendGameplayEvent.*
    ├── VeilGameplayTags.*          # native tags
    └── Variant_*/                  # Epic template variants (untouched)
```

---

## 16. Getting Started

### Requirements

- **Unreal Engine 5.8**
- **Visual Studio 2022** with the *Game development with C++* workload (see `.vsconfig`)
- Windows 64-bit

### Build

1. Clone the repository.
2. Right click `PROJECT_VEIL.uproject` and choose **Generate Visual Studio project files**.
3. Build the `PROJECT_VEILEditor` target (Development Editor, Win64), or from a terminal:

```powershell
& "<UE_5.8>\Engine\Build\BatchFiles\Build.bat" PROJECT_VEILEditor Win64 Development "-Project=<path>\PROJECT_VEIL.uproject" -WaitMutex
```

4. Open the project and press **Play** in `Lvl_ThirdPerson` or `Lvl_FocusTest`.

### Third-party assets (not included)

The sword and the sword animations come from paid Fab packs whose license does not allow redistribution. They are git-ignored.

| Pack | Expected location |
|---|---|
| One Handed Sword Animation V1 | `Content/OneHandSwordV1/` |
| Medieval Sword | `Content/MedievalSword/` |

Assets derived from them live in `Content/ThirdParty/`:

| Asset | Made from | Setup |
|---|---|---|
| `AM_FocusSwordAttack` | `Attack4_IP`, retargeted to `SK_Mannequin` | `DefaultSlot`, *Send Gameplay Event* notify with `Event.Focus.Hit` on the strike frame, tick type *Branching Point* |
| `AM_NPC_HitReaction` | `Attack4_React_IP`, retargeted | Assigned as `Hit Reaction Montage` on `BP_AI` |

The sword (`SM_Sword_08`) is a static mesh attached to the character's right hand socket, with collision disabled.

### Running without the packs

The project still opens and plays. The sword and the two montages show as missing references. To restore a working flow:

1. `BPGA_FocusExecution` → **Attack Montage** = `Content/Animations/AM_FocusAttack`.
2. `BP_AI` → **Hit Reaction Montage** = empty (enemies go straight to ragdoll).

---

## 17. Debugging and Logs

Raise a category's verbosity with the console command `Log <Category> Verbose`.

| Category | Look here for |
|---|---|
| `LogFocus` | Focus activated or ended, mark results |
| `LogFocusExecution` | Sorted queue with distances, teleports, camera arrival, hits, neutralize results, missing-notify warning |
| `LogExecutionCamera` | Camera took or released control |
| `LogTimeDilation` | Every tag change with the resulting global and player dilation |
| `LogTargeting` | Pruned targets, full selection |
| `LogNPC` | Neutralized, hit reaction, ragdoll start |
| `LogAnimNotifyGAS` | Events sent by anim notifies |

`TargetingComponent → bDrawDebug` draws the aim trace (green on a valid target, red otherwise) and an orange marker above each selected enemy.

---

## 18. Known Limits and Next Steps

| Limit | Planned solution |
|---|---|
| The teleport point is not validated, so the player can land inside a wall or another NPC | Project the landing point onto the NavMesh and test it with a capsule overlap before teleporting |
| Each shot uses one fixed angle, which a wall can block | Ordered candidate angles: a sphere sweep on the camera channel to check fit, a visibility trace to keep both characters in view, first passing candidate wins |
| The camera returns to the follow camera with a cut | A return travel toward the live follow camera transform, after aligning control rotation to the camera yaw |
| Execution order is fixed at the start | Optional greedy ordering from the current position |
| The hard cut path (duration 0) and the no-camera path exist but have no dedicated tests | An edge case test pass |

---

<div align="center">

Built with Unreal Engine 5.8 · Gameplay Ability System · C++

</div>
