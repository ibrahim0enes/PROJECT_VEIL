# PROJECT VEIL: Claude Code Çalışma Rehberi

## 1. BAĞLAM
- UE5 C++ prototip. Teknik mülakat: **24 Aralık**.
- Lead isteği:
  1. Devriye atan NPC'ler (BP + Behavior Tree, TAMAM).
  2. Assassin's Creed Mirage tarzı **Focus** mekaniği, **GAS** ile:
     Q → zaman yavaşlar → oyuncu NPC seçer → E → hedefler yakından uzağa sıralanır →
     her hedef: ışınlan → kamera geçişi → saldırı animasyonu → NPC etkisiz → bitince her şey normale döner.
- **Kamera geçişleri Lead için çok önemli.** Görsel FX beklentisi yok.
- Geliştirici GAS'ı ilk kez öğreniyor. Yazılan HER satırı mülakatta açıklayabilmeli.
- Tek oyunculu. Multiplayer kapsam dışı.

## 2. ÇALIŞMA KURALLARI

### Dil ve üslup
- Yanıtlar **Türkçe**, teknik terimler İngilizce.
- Em dash ve en dash karakteri kullanma.
- Kısa, net, basit benzetmelerle anlat.

### Mod
- **Varsayılan: Rehber modu (17 Aralık'tan itibaren).** Kodu KULLANICI yazar. Claude plana göre yol gösterir: ne yapılacağı, hangi dosya, hangi API, neden, nereye bakılacağı (Epic dokümanı, engine kaynağı). Tam çözüm kodu vermez; gerekirse küçük imza veya pseudo-code verir.
- Claude kaynak dosyalara **sadece kullanıcının açık onayıyla** kod yazar ("sen yaz" gibi). Onay o değişiklik için geçerlidir.
- Kullanıcı yazınca Claude kodu okur ve inceler: hata, kural ihlali (Super sırası, TObjectPtr/TWeakObjectPtr, log kategorisi, timer yasağı) ve plandan sapma. Düzeltmeyi kendisi yapmaz, ipucu verir.
- Dokümanları (docs/, STATUS, YOL-HARITASI) Claude güncelleyebilir. Build'i Claude alabilir (editör kapalıyken).

### Adım protokolü
Kullanıcı bir adım ID'si (örnek "9.3") veya "devam" dediğinde (devam = STATUS.md'de ☐ veya ◐ olan ilk adım):
1. Bir önceki adımın "Kendini test et" cevaplarını 2 ile 3 satırda ver.
2. İlgili adım dosyasını (`docs/plan/...`) oku ve önce PLANI göster (dosyalar, değişiklikler, neden).
3. Alt adımları tek tek yönlendir; kullanıcı yazar, Claude inceler. Bitince editör kapalıysa build et (veya kullanıcı eder).
4. Editör işlerini ve kabul testlerini ver. Sonuçları bekle.
5. Testler geçince: STATUS.md ve YOL-HARITASI.md'de adımı ☑ yap, yeni karar varsa DECISIONS.md'ye ekle, commit mesajı öner (commit'i kullanıcı atar).
6. Kullanıcıdan yazdığı kodu kendi cümleleriyle açıklamasını iste; eksikleri tamamla.

### Adım formatı
Her adım şu sırayla sunulur:
1. **Önce fikir:** kısa bir benzetme.
2. **Kararlar tablosu:** önerin ve nedeni.
3. **Küçük alt adımlar** (A, B, C...).
4. **Test tablosu:** Yap / Gör.
5. **"Bir şey ters giderse" tablosu:** Belirti / Muhtemel neden.
6. **Tek cümlelik özet.**
7. **2 "Kendini test et" sorusu.** Cevapları bir sonraki adımın başında kısaca ver (kullanıcı genelde cevaplamaz).

Ek kurallar:
- Bir seferde TEK alt adım grubu. Kullanıcı testin geçtiğini söylemeden sonrakine geçme.
- Kapsam dışı refactor yapma. Gördüğün sorunları docs/STATUS.md'de **DEBT** olarak not et.
- Kullanıcının kararını değiştirmeden önce sor. Öneri sunabilirsin.

### Unreal kuralları
- Header, constructor, yeni UCLASS/USTRUCT/UPROPERTY veya yeni component değişikliklerinde **Live Coding kullanma**. Editör kapalıyken build et.
- Build: engine yolunu bul ve şunu çalıştır:
  `<Engine>/Engine/Build/BatchFiles/Build.bat PROJECT_VEILEditor Win64 Development -Project="<abs path>/PROJECT_VEIL.uproject" -WaitMutex`
  Editör açıksa build etme, kullanıcıdan editörü kapatmasını iste.
- `.uasset` ve `.umap` dosyaları binary. **Dokunma.** Asset ayarları için adım adım editör talimatı ver (panel, menü yolu, property adı).
- Her sınıfın kendi log kategorisi var (LogFocus, LogFocusExecution, LogTargeting, LogTimeDilation, LogFocusHUD, LogPROJECT_VEIL...). Yeni sınıflarda da öyle yap.
- Stil: Epic coding standard. Sahip olunan UPROPERTY için `TObjectPtr`, sahip olunmayan referans için `TWeakObjectPtr`.
- Super sırası: BeginPlay ve PossessedBy'da Super ÖNCE. EndPlay, EndAbility ve NativeDestruct'ta Super EN SON.
- Execution akışında timer veya WaitDelay **yasak** (global time dilation ile yavaşlar). İlerleme animasyon veya event ile olur.

### Git
- Her adımdan önce `git status`.
- **Claude ASLA commit atmaz** (commit, amend, merge, revert, cherry-pick dahil). Adım bitince sadece conventional commit mesajı önerir; commit'i kullanıcı atar.
- Commit'lenebilir her noktada (alt adım dahil: derlenir ve kendi başına anlamlı) Claude commit'e girecek dosyaları ve **IDE commit kutusuna yapıştırılacak düz metni** verir (ilk satır başlık, boş satır, `- ` maddeli gövde). `git commit -m` komutu VERMEZ: kullanıcı IDE kutusunu kullanıyor, `-m` metni başlığa karışıyor. Derlenmeyen ara durumda commit önermez, nedenini söyler.
- Claude ana proje klasöründe (`E:\UnrealEngine\Projeler\PROJECT_VEIL`) çalışır, worktree'de değil.
- Commit mesajı formatı: başlık satırı, boş satır, gövde. Tek satıra gömülmez.

### Dokümantasyon
- **Plan: `docs/PLAN.md`, durum: `docs/STATUS.md`. Tek doğruluk kaynağı bunlardır.** Adım ayrıntıları `docs/plan/` altında. Tek sayfalık özet: `docs/YOL-HARITASI.md` (adım durumu değişince "ŞU AN BURADAYIZ" bölümü de güncellenir).
- Her adım sonunda `docs/STATUS.md` güncellenir.
- Yeni bir tasarım kararı `docs/DECISIONS.md`'ye eklenir (karar, neden, reddedilen alternatifler).
- Gün sonu defter notu `docs/notes/gun-XX.md`.

### Gün sonu defter notu formatı
Numaralı başlıklar, `---` ayraçları, kısa maddeler, ①② işaretleri, geniş tablo YOK. Bölümler:
AMAÇ, KİM NE YAPAR, AKIŞ, ÖNEMLİ KARARLAR, YENİ KAVRAMLAR, KULLANILAN API'LER, DİKKAT ⚠️, KENDİNİ TEST ET, GÖRÜŞME CÜMLESİ.
Sadece "ne yaptık" değil, "hangi konuları gördük, neleri kullandık" da yer almalı.

## 3. MİMARİ

İşaret: **[PLANLANAN X.Y]** = kodda YOK, belirtilen adımda eklenecek. **[KALINTI]** = kodda var ama planda yok, belirtilen adımda silinecek. İşaretsiz her şey kodda var (commit `546692d`: Gün 9 tamam, 10.1 tamam, 10.2 yarım).

### Modüller (PROJECT_VEIL.Build.cs)
GameplayAbilities, GameplayTags, GameplayTasks, UMG, Slate, SlateCore, AIModule (şablondan geliyor; StateTree ve Variant_* da kullanıyor).
[PLANLANAN 12.1] NavigationSystem.

### Tag'ler (VeilGameplayTags, namespace VeilTags, native tags)
- Ability_Focus, Ability_FocusExecution
- State_Focus, State_Executing, State_Neutralized
- Event_Focus_Mark, Event_Focus_Execute
- Event_Focus_Hit
- Event_Camera_Arrived (tanımlı; gönderen/dinleyen [PLANLANAN 10.4])

### Sınıflar
**PROJECT_VEILCharacter**
- ASC Pawn'da. IAbilitySystemInterface. `InitAbilityActorInfo(this,this)` PossessedBy'da, Super'dan sonra.
- `StartupAbilities` grant: authority + `bStartupAbilitiesGranted` guard.
- Input:
  - Q (IA_Focus, Started): State.Focus varsa CancelAbilities(Ability.Focus), yoksa TryActivateAbilitiesByTag.
  - LMB (IA_FocusMark): Event.Focus.Mark.
  - E (IA_FocusExecute): Event.Focus.Execute.
  - Event'ler `SendGameplayEventToSelf(Tag)` ile gönderilir.
- `MovementBlockedTags` (varsayılan State.Executing), `IsMovementBlocked()`: DoMove ve DoJumpStart başında.
- `LookBlockedTags` + `IsLookBlocked()` (DoLook başında), ortak `HasAnyOwnedTag`.
- Component'ler: TargetingComponent, TimeDilationComponent, ExecutionCamera.
- `PostInitializeComponents` (Super önce): `ExecutionCamera->SetGameplayCamera(FollowCamera)`. Component BeginPlay'lerinden önce çalışır, kameranın ilk senkronu referansı hazır bulur. Karakterde BeginPlay override'ı yok.

**GA_Focus** (InstancedPerExecution)
- Asset tag Ability.Focus, Owned State.Focus, Blocked State.Executing.
- Activate: Commit → TargetingComponent'i bul (weak) → `ClearSelection` → `WaitGameplayEvent(Event.Focus.Mark, loop)` → `ToggleSelection(GetCurrentAimedTarget())`.

**GA_FocusExecution** (Abstract, BP child: BPGA_FocusExecution, InstancedPerExecution)
- Asset tag Ability.FocusExecution, Required State.Focus, Owned State.Executing, CancelAbilitiesWithTag Ability.Focus.
- Trigger: Event.Focus.Execute (GameplayEvent).
- CanActivateAbility (CDO üzerinde çalışır): Super, AttackMontage atanmış mı, seçim boş değil mi (static `FindTargetingComponent`).
  - NeutralizeEffect atanmış mı.
- Activate: Commit → `BuildTargetQueue` (TWeakObjectPtr snapshot, başlangıca DistSquared ile sırala, ClearSelection) → `ProcessNextTarget`.
  - ProcessNextTarget'tan önce `StartListeningForHits` (tek WaitGameplayEvent, loop).
  - [PLANLANAN 10.3] ExecutionCamera'yı bul (weak). [PLANLANAN 10.4] Event.Camera.Arrived dinleyicisi.
- ProcessNextTarget:
  - while döngüsü, `ITargetable::IsActorTargetable` olmayanı atla. Kuyruk bittiyse EndAbility.
  - `CurrentTarget` set edilir (vuruş "bileti"), teleporttan önce.
  - TeleportToTarget:
    - StopMovementImmediately.
    - Yön = (player - target).GetSafeNormal2D(). Sıfırsa hedefin forward'ı.
    - dest = target + yön * AttackDistance (100). Sadece yaw.
    - SetActorLocationAndRotation(TeleportPhysics).
    - [KALINTI → 10.3-A0] `ApplyExecutionCamera` (control rotation hard cut), `ExecutionCameraYawOffset/Pitch`.
  - [PLANLANAN 10.3/10.4] teleporttan sonra FrameShot; true ise kamera varışını bekle, false ise hemen saldırı.
  - PlayMontageAndWait ([PLANLANAN 10.4] `PlayAttack()` içine taşınır):
    - OnBlendOut → sonraki hedef.
    - OnInterrupted / OnCancelled → End(cancelled).
    - OnCompleted BAĞLANMAZ.
- OnHitEventReceived: bileti tüket → ApplyNeutralizeEffect (MakeOutgoingGameplayEffectSpec + SourceASC->ApplyGameplayEffectSpecToTarget). BlendOut geldiğinde bilet hâlâ duruyorsa Warning.
- EndAbility: state reset, Super en son.

**AnimNotify_SendGameplayEvent** (genel)
- `EventTag` (Categories=Event). Mesh owner'ın ASC'sine `HandleGameplayEvent` gönderir.
- ASC yoksa sessizce çıkar (editör önizlemesi). GetNotifyName tag'i gösterir.
- AM_FocusAttack'ta vuruş karesinde, Montage Tick Type = Branching Point.

**TimeDilationComponent** (tag-driven)
- SlowingTags: State.Focus, State.Executing. CompensateOwnerTags: State.Executing.
- Global değer set edilir, gerçek değer geri okunur. Owner Custom = 1 / Max(actual, KINDA_SMALL_NUMBER).
- EndPlay: unregister → 1.0'a geri dön → Super.

**TargetingComponent**
- Radius 1500. Aim trace (ECC_Visibility, player view point) + IsWithinRange. `FindTargets` (ECC_Targetable overlap) BlueprintCallable debug yardımcısı, C++ akışında çağrılmıyor.
- Selection API: Max 5, ToggleSelection, ClearSelection, PruneSelection.
- Tick sadece State.Focus varken çalışır.
- Delegate'ler: OnSelectionChanged, OnTargetingActiveChanged.
- IsValidTarget → `ITargetable::IsActorTargetable`.

**FocusHUDWidget** (C++ Abstract UUserWidget)
- BindWidget: MarkerCanvas, CounterText, AimMarker. Marker pool.
- WBP_FocusHUD, BP_ThirdPersonPlayerController OnPossess'te oluşturulur.

**NPCCharacter** (ITargetable + IAbilitySystemInterface)
- ASC, init BeginPlay'de (this,this).
- State.Neutralized tag event → HandleNeutralized:
  - AI: StopMovement + BrainComponent StopLogic.
  - StopMovementImmediately + DisableMovement.
  - Capsule NoCollision.
  - Mesh "Ragdoll" profili + SimulatePhysics.
- `bIsNeutralized` yok, `IsNeutralized()` tag'i okur. `bIsTargetingDisabled` protected + EditAnywhere + BlueprintReadOnly. IsTargetable = !IsNeutralized && !bIsTargetingDisabled.

**Targetable**
- `IsTargetable` (BlueprintNativeEvent, const DEĞİL).
- `static IsActorTargetable(AActor*)`: hedeflenebilirliğin tek doğruluk kaynağı. Parametre const değil, çünkü `Execute_IsTargetable` non-const `UObject*` ister.

**ExecutionCameraComponent** (UCameraComponent alt sınıfı; iskelet var ama hiç derlenmedi, 10.2 ◐)
- Absolute location ve rotation, bAutoActivate = false, tick varsayılan kapalı, TG_PostUpdateWork.
- ControlTags (State.Executing): TakeControl (FollowCamera transform ve FOV kopyala → önce kendini Activate → sonra FollowCamera Deactivate), ReleaseControl.
- [PLANLANAN 10.3 ile 10.6] Travel (FApp::GetDeltaTime, InterpEaseInOut, Lerp + FQuat::Slerp), FrameShot, Event.Camera.Arrived, aday açılar, dönüş + hard cut yedeği. Ayrıntı: `docs/plan/gun-10-execution-kamerasi.md`.

**PROJECT_VEIL.h**: ECC_Targetable (`ECC_GameTraceChannel1`). DefaultEngine.ini: Object channel "Targetable" + preset `TargetableTrigger`.

### Assetler
- Input: IA_Focus (Q), IA_FocusMark (LMB), IA_FocusExecute (E), IMC_Default içinde.
- Widget'lar: WBP_FocusHUD, WBP_SelectedMarker.
- GAS ve animasyon: BPGA_FocusExecution, AM_FocusAttack.
  - AM_FocusAttack'ta Send Gameplay Event notify'ı.
  - GE_Neutralize (Infinite, Grant Tags to Target Actor: State.Neutralized), BPGA_FocusExecution'da atanmış.
- Blueprint'ler: BP_ThirdPersonCharacter (Startup Abilities = GA_Focus + BPGA_FocusExecution), BP_ThirdPersonPlayerController, BP_NPC, AIC_Patrol, BB_Patrol, BT_Patrol.

### Zaman kuralları (KRİTİK)
- **Focus:** dünya VE oyuncu yavaş. Kamera bakışı ve seçim gerçek zamanlı.
- **Executing:** dünya yavaş, oyuncu telafili (normal hız).
- Timer ve WaitDelay global zamanla yavaşlar (0.05 sn → yaklaşık 0.5 sn gerçek zaman, kanıtlandı).
- PlayerCameraManager telafili DEĞİL. Bu yüzden engine camera blend'leri kullanılmıyor.
- Kamera travel'ı `FApp::GetDeltaTime()` kullanır.

## 4. KESİN KARARLAR VE REDDEDİLENLER
Ayrıntı ve gerekçeler: `docs/DECISIONS.md`.
- Tag her durumun tek doğruluk kaynağı. Kilitler (hareket, bakış, kamera kontrolü) tag ile, elle aç/kapa yok.
- Reddedilenler:
  - Motion Warping, görsel FX, Level Sequence, BT patrol'un C++'a taşınması, multiplayer.
  - Time dilation'ın GA içinde olması. Ability'lerin birbirini koordine etmesi.
  - NPC başına Widget Component.
  - Lyra input-tag binding.
  - Elle SetIgnoreMoveInput.
  - Execution'da timer.
  - SetViewTargetWithBlend (camera manager telafili değil).
  - Spring arm camera lag ile geçiş (süre ve easing kontrolü yok, collision trace kamerayı zıplatır).
- Kamera **travel (ease-in-out)**. Hard cut sadece yedek (süre 0 veya yol kapalı). Eski control rotation hard cut'ı kalıntı, 10.3-A0'da silinir.

## 5. PLAN VE DURUM
Plan: `docs/PLAN.md`, durum: `docs/STATUS.md`. Tek doğruluk kaynağı bunlardır.

## 6. AÇIK LEAD SORULARI
- Seçim yöntemi (aim + click uygulandı).
- Max hedef ve menzil (5 / 1500).
- Execution'da karakter normal hızda mı olmalı? (önerilen: evet)
- Kamera: travel mı cut mı? (travel seçildi)
- Focus girişinde kamera davranışı.
- Hold mu toggle mı?
- Sıralama: başlangıca göre mi, her adımda en yakına göre mi (greedy)?

## 7. BİLİNEN BORÇLAR (DEBT)
Güncel liste: `docs/STATUS.md` DEBT bölümü.

## 8. EDİTÖRDE DOĞRULANMASI GEREKENLER (kodla görülemez)
- CameraBoom: Enable Camera Lag ve Enable Camera Rotation Lag = false (10.1).
- Karakter: Use Controller Rotation Yaw = false (10.1).
- AM_FocusAttack: Send Gameplay Event notify'ı (Event.Focus.Hit, Branching Point) (9.1). ABP'de DefaultSlot. Root motion yok.
- BPGA_FocusExecution: Attack Montage, Neutralize Effect atanmış (9.4).
- GE_Neutralize: Infinite, Grant Tags to Target Actor = State.Neutralized (9.4).
- BP_NPC: Physics Asset atanmış (9.5).
