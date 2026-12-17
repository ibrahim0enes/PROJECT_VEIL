# 00: Tamamlananlar (Gün 1 ile 8)

Gün 8 sonunda kodda olanların özeti. Gün 9 ve sonrasına ait hiçbir şey burada yok.

## Gün 1 ile 3: Patrol ve hedefleme temeli
- **Patrol:** BP_NPC + AIC_Patrol + BB_Patrol + BT_Patrol (Blueprint, C++'a taşınmadı).
- **ITargetable** (`Targetable.h/.cpp`): `IsTargetable()` BlueprintNativeEvent. Varsayılan `false`.
- **ANPCCharacter** (`NPCCharacter.h/.cpp`): ITargetable uygular. Gün 8 sonunda public `bIsNeutralized` ve `bIsTargetingDisabled` (EditAnywhere, BlueprintReadWrite) bool'ları var. `IsTargetable = !bIsNeutralized && !bIsTargetingDisabled`.
- **ECC_Targetable** (`PROJECT_VEIL.h`): `ECC_GameTraceChannel1`. `DefaultEngine.ini`: Object channel "Targetable" (varsayılan Ignore) + preset `TargetableTrigger`.
- **UTargetingComponent**: Radius 1500, `IsWithinRange`, `FindAimedTarget` (player view point'ten ECC_Visibility line trace, owner ve attached actor'ler ignore), debug çizimleri. `IsValidTarget` = IsValid + Implements + Execute_IsTargetable.

## Gün 4: GAS kurulumu
- Build.cs: GameplayAbilities, GameplayTags, GameplayTasks (AIModule şablondan zaten var).
- ASC oyuncu Pawn'ında, `IAbilitySystemInterface`. `InitAbilityActorInfo(this,this)` PossessedBy'da Super'dan sonra.
- Native tag'ler (`VeilGameplayTags`): Ability_Focus, Ability_FocusExecution, State_Focus, State_Executing, State_Neutralized, Event_Focus_Mark, Event_Focus_Execute.
- `StartupAbilities` grant: authority + `bStartupAbilitiesGranted` guard.
- **UGA_Focus** (InstancedPerExecution): asset tag Ability.Focus, Owned State.Focus, Blocked State.Executing.
- Q (IA_Focus, Started): State.Focus varsa CancelAbilities, yoksa TryActivateAbilitiesByTag.

## Gün 5: Zaman
- **UTimeDilationComponent**: SlowingTags (State.Focus, State.Executing) → global 0.1. CompensateOwnerTags (State.Executing) → owner `CustomTimeDilation = 1 / Max(actual, KINDA_SMALL_NUMBER)`. Tag event aboneliği BeginPlay'de, EndPlay'de unregister + 1.0'a dönüş + Super.

## Gün 6: Seçim
- Aim + click: LMB → `SendGameplayEventToSelf(Event.Focus.Mark)` → GA_Focus `WaitGameplayEvent` (loop) → `ToggleSelection(GetCurrentAimedTarget())`.
- Max 5, `ClearSelection`, `PruneSelection` (her tick).
- TargetingComponent tick sadece State.Focus varken (tag event).
- Delegate'ler: `OnSelectionChanged`, `OnTargetingActiveChanged`.

## Gün 7: HUD
- **UFocusHUDWidget** (Abstract UUserWidget): BindWidget MarkerCanvas, CounterText, AimMarker. Seçim marker pool'u. Delegate'leri NativeConstruct'ta bağlar, NativeDestruct'ta `RemoveDynamic`.
- WBP_FocusHUD, BP_ThirdPersonPlayerController OnPossess'te oluşturulur.

## Gün 8: Execution v1
- E → `Event.Focus.Execute` → **UGA_FocusExecution** (Abstract, BP child BPGA_FocusExecution, InstancedPerExecution). Required State.Focus, Owned State.Executing, CancelAbilitiesWithTag Ability.Focus.
- `CanActivateAbility` (CDO): Super, AttackMontage atanmış mı, seçim boş değil mi (static `FindTargetingComponent`).
- `BuildTargetQueue`: TWeakObjectPtr snapshot, başlangıca DistSquared ile sırala, ClearSelection.
- `ProcessNextTarget`: while döngüsü, hedeflenebilir olmayanı atla (kontrol burada da elle yazılı: IsValid + Implements + Execute_IsTargetable). Kuyruk bitince EndAbility.
- `TeleportToTarget`: StopMovementImmediately, yön = (player - target).GetSafeNormal2D (sıfırsa hedef forward'ı), dest = target + yön * AttackDistance (100), sadece yaw, SetActorLocationAndRotation(TeleportPhysics).
- `PlayMontageAndWait(AttackMontage, AttackPlayRate)`: OnBlendOut → sonraki hedef; OnInterrupted/OnCancelled → End(cancelled); OnCompleted bağlanmaz.
- EndAbility: TargetQueue ve CurrentTargetIndex reset, Super en son.
- Karakter: `MovementBlockedTags` (varsayılan State.Executing), `IsMovementBlocked()`; DoMove ve DoJumpStart başında kontrol.

## Gün 8 sonunda bilinen eksikler (Gün 9'da düzelir)
- NPC'de public `bIsNeutralized` ve `bIsTargetingDisabled` bool'ları.
- Hedeflenebilirlik kontrolü iki yerde yazılı (TargetingComponent::IsValidTarget ve GA ProcessNextTarget).
- Vuruş anında hiçbir şey olmuyor; NPC etkisizleşmiyor.
