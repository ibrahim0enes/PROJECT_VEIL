<div align="center">

# PROJECT VEIL

**A slow-motion, multi-target Focus execution mechanic built with Unreal Engine 5 and the Gameplay Ability System**

![Unreal Engine](https://img.shields.io/badge/Unreal%20Engine-5.8-0E1128?logo=unrealengine&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)
![GAS](https://img.shields.io/badge/Gameplay%20Ability%20System-native%20tags-6A5ACD)
![Platform](https://img.shields.io/badge/platform-Win64-lightgrey)
![Mode](https://img.shields.io/badge/mode-single%20player-success)

<img src="Media/execution.gif" width="760" alt="Execution chain: teleport behind each target, camera travel, strike and collapse">

*Press Q and time slows down. Mark up to five enemies. Press E and the character takes them down one by one,*
*while a dedicated camera frames every strike.*

</div>

---

## Overview

| | |
|---|---|
| **Goal** | An Assassin's Creed Mirage style Focus ability, built on GAS |
| **Focus (Q)** | The world slows to 0.1. Aim at enemies and mark up to 5 within 15 m |
| **Execute (E)** | Targets are sorted nearest first. For each one: teleport behind it, camera travel, sword strike, enemy collapses |
| **Priority** | Camera transitions. They run in real time, so slow motion never slows the camera |
| **Scope** | Single player, C++ first. Blueprints only hold data (asset references and tuning values) |

## Controls

| Key | Normal | During Focus | During Execution |
|---|---|---|---|
| **Q** | Start Focus | Cancel Focus | Ignored |
| **Left Mouse** | | Mark or unmark the aimed enemy | Ignored |
| **E** | | Start the execution (needs at least one mark) | Ignored |
| **WASD, Mouse, Space** | Move, look, jump | Move, look, jump (slowed) | Locked |

## In Action

<table>
<tr>
<td width="50%"><img src="Media/focus.gif" alt="Focus mode: blue grading, aim frame and marks"></td>
<td width="50%"><img src="Media/strike.jpg" alt="Side shot of a rear sword strike"></td>
</tr>
<tr>
<td align="center"><b>Focus.</b> The world turns blue and slows down. The aim frame follows the enemy under the crosshair, gold diamonds show the marks.</td>
<td align="center"><b>Strike.</b> The player lands behind the target and the execution camera frames the hit from the side.</td>
</tr>
<tr>
<td width="50%"><img src="Media/focus.jpg" alt="Focus HUD with capacity diamonds and key hints"></td>
<td width="50%"><img src="Media/aftermath.jpg" alt="Neutralized enemies after the sequence"></td>
</tr>
<tr>
<td align="center"><b>HUD.</b> One diamond per slot, key hints at the bottom.</td>
<td align="center"><b>Back to normal.</b> Time, camera and controls return when the last enemy falls.</td>
</tr>
</table>

---

## How It Works

Every system talks through **gameplay tags** on the player's Ability System Component. An ability adds a state tag, and each component reacts to that tag on its own. No system calls another one to "turn on slow motion" or "lock the camera".

```mermaid
flowchart LR
    Q["Q"] --> GF["GA_Focus<br/>+ State.Focus"]
    GF --> T["Time 0.1<br/>Targeting on<br/>HUD and blue grading"]
    LMB["Left Mouse"] --> MK["Mark target"]
    E["E"] --> GE["GA_FocusExecution<br/>+ State.Executing"]
    GE --> L["Player at normal speed<br/>Input locked<br/>Camera takes over"]
    GE --> LOOP["For each target:<br/>teleport, camera travel,<br/>strike, GE_Neutralize"]
    LOOP --> END["Last target done:<br/>tags removed, all back to normal"]
```

| State tag | Added by | Who reacts |
|---|---|---|
| `State.Focus` | `GA_Focus` | Time slows, targeting ticks, HUD and grading fade in |
| `State.Executing` | `GA_FocusExecution` | Time stays slow, player is compensated to normal speed, input is locked, execution camera takes control |
| `State.Neutralized` | `GE_Neutralize` on the enemy | Enemy stops its AI, plays a reaction and becomes a ragdoll |

### One execution step

1. **Teleport.** The player is placed behind the target. Five candidate angles are tried (0, ±30, ±55). Each needs walkable floor, the same height as the target and a free capsule. If none fits, the target is skipped.
2. **Camera.** `ExecutionCameraComponent` computes a side shot and travels there in real time with ease in out. The attack waits for `Event.Camera.Arrived`.
3. **Strike.** The attack montage sends `Event.Focus.Hit` from an Anim Notify on the contact frame. The ability applies `GE_Neutralize` to the target.
4. **Collapse.** The enemy plays its reaction and then hands its final pose to physics.
5. **Next.** The ability waits for **both** the attack and the enemy's reaction to finish, then moves on. No timers are used anywhere in the sequence.

---

## Time Model

Global time dilation is 0.1 during Focus and Execution. Some things must still run at normal speed:

| What | Speed during Execution | How |
|---|---|---|
| World, other enemies, ragdolls | 0.1 | Global time dilation |
| Player | 1.0 | `CustomTimeDilation = 1 / global` while `State.Executing` is present |
| Enemy reaction | 1.0 | The enemy compensates its own clock, then restores it before ragdoll |
| Execution camera, impact shake, HUD fade | real time | `FApp::GetDeltaTime()` and `FApp::GetCurrentTime()` |
| Niagara effects | 1.0 | Each spawned effect gets its own `1 / global` dilation |

The engine's camera blends and timers follow world time, which is why the camera and the sequence avoid them.

---

## Architecture

| Class | Responsibility |
|---|---|
| `APROJECT_VEILCharacter` | Owns the ASC, grants abilities, turns input into gameplay events, applies tag based locks |
| `UGA_Focus` | Focus state and marking |
| `UGA_FocusExecution` | Target queue, teleport, camera wait, attack, neutralize, effects |
| `UTimeDilationComponent` | The only owner of slow motion. Reacts to state tags |
| `UTargetingComponent` | Aim trace, selection (max 5), delegates for the HUD |
| `UExecutionCameraComponent` | Shot framing, real time travel, arrival event, impact shake |
| `UFocusHUDWidget` | Markers, blue grading layer, Slate drawn diamonds and key hints |
| `ANPCCharacter` | Own ASC, reacts to `State.Neutralized`, reaction to ragdoll handoff |
| `ITargetable` | Single source of truth for "can this be targeted" |
| `UAnimNotify_SendGameplayEvent` | Sends a gameplay event from a montage frame |

Source lives in `Source/PROJECT_VEIL/`. Gameplay tags are native (`VeilGameplayTags`). Blueprint children only assign assets and values: `BPGA_FocusExecution`, `BP_ThirdPersonCharacter`, `BP_AI`, `WBP_FocusHUD`.

### Key decisions

- **Tags over calls.** A new reaction to Focus (for example audio) is a new listener, not a change in the ability.
- **Own camera component instead of `SetViewTargetWithBlend`.** Full control over framing, easing and real time duration.
- **Events, not timers.** Camera arrival, the hit frame and both "finished" signals drive the sequence, so a play rate change never breaks it.
- **A gameplay effect neutralizes the enemy.** The ability never calls into the enemy class; the enemy reacts to its own tag.

---

## Getting Started

**Requirements:** Unreal Engine 5.8, Visual Studio 2022 with the C++ game workload, Windows 64-bit.

1. Clone the repository.
2. Right click `PROJECT_VEIL.uproject` and choose **Generate Visual Studio project files**.
3. Build `PROJECT_VEILEditor` (Development Editor, Win64).
4. Open the project and press **Play** in `Lvl_FocusTest` or `Lvl_ThirdPerson`.

### Third-party assets (not included)

The sword and the stealth animations come from paid Fab packs whose license does not allow redistribution. They are git-ignored.

| Asset | Location | Used by |
|---|---|---|
| One Handed Sword Animation V1, Medieval Sword | `Content/OneHandSwordV1/`, `Content/MedievalSword/` | Source packs |
| `AM_StealthStrike` | `Content/ThirdParty/Stealth/` | `BPGA_FocusExecution` › Attack Montage |
| `AM_StealthSettle` | `Content/ThirdParty/Stealth/` | `BP_AI` › Hit Reaction Montage |

Without them the project still runs: set **Attack Montage** to `Content/Animations/AM_FocusAttack` and leave **Hit Reaction Montage** empty (enemies go straight to ragdoll).

### Turning the effects off

Visual effects were added on top of the core mechanic and are optional:

- `BPGA_FocusExecution` › Execution › VFX: clear Shift, Impact and Blade Trail Effect.
- `BP_ThirdPersonCharacter` › ExecutionCamera › Impact Strength = 0.

---

## Known Limits

- A target with no free spot behind it is skipped with only a log line.
- The 18 cm height check can skip targets on stairs or slopes. Slopes are not tested.
- The execution camera has no collision check; a wall can sit between the camera and the strike.
- Effects are spawned from the ability directly. The GAS way would be Gameplay Cues.
- Single player only. Global time dilation would need a different approach in multiplayer.

Debug logs: `LogFocus`, `LogFocusExecution`, `LogExecutionCamera`, `LogTimeDilation`, `LogTargeting`, `LogFocusHUD`. Use `Log <Category> Verbose` in the console.
