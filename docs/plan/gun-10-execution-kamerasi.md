# Gün 10: Execution kamerası ve MVP

**Gün sonu hedefi:** Lead'in tarif ettiği akışın tamamı sinematik kamerayla çalışır.
**Kamera ilkesi:** Kamera karakterden bağımsız bir "kameraman". Karakter ışınlanır, kamera ilerleyerek yeni açıya gider. Kamera yerine oturmadan saldırı başlamaz: **önce kadraj, sonra aksiyon**.
**Ön koşul:** Gün 9 tamam.
**Durum:** 10.1 ile 10.3 ☑, 10.4 ile 10.4.3 ◐, 10.5 ile 10.7 ☐. Sırada manuel kabul var.
**Kapanış:** defter notu `docs/notes/gun-10.md`, commit + tag `v0.1-mvp`, STATUS güncel.

---

### 10.1 Bakış kilidi
- **Durum:** ☑ tamam (commit `65465fd`, `1896c15`)
- **Amaç:** Execution sırasında mouse ile kamera çevrilmesini engellemek.
- **Önce fikir:** Film çekilirken kameramanın omzuna kimse dokunmaz.
- **Ön koşul:** Gün 9.
- **Kararlar:**

| Karar | Öneri | Neden |
|---|---|---|
| Kilit kaynağı | `LookBlockedTags` (varsayılan State.Executing) | ADR-001: kilitler tag ile, data-driven |
| Ortak kontrol | Private `HasAnyOwnedTag(const FGameplayTagContainer&) const` | Hareket ve bakış aynı mantığı paylaşır |
| Kontrol yeri | `DoLook` başı | Hem input hem UI (mobil) aynı fonksiyondan geçer |

- **Uygulama:**
  - **A.** `PROJECT_VEILCharacter.h`: `UPROPERTY(EditDefaultsOnly, Category="Abilities") FGameplayTagContainer LookBlockedTags`; private `bool IsLookBlocked() const`, `bool HasAnyOwnedTag(const FGameplayTagContainer&) const`.
  - **B.** Constructor: `LookBlockedTags.AddTag(State_Executing)`.
  - **C.** `HasAnyOwnedTag`: ASC var ve `HasAnyMatchingGameplayTags(Tags)`. `IsMovementBlocked` bunu kullanacak şekilde refactor; `IsLookBlocked` eklenir.
  - **D.** `DoLook` başında `if (IsLookBlocked()) return;`.
  - **E.** Editörü kapat, build (UPROPERTY).
- **Editör işleri:** BP_ThirdPersonCharacter → CameraBoom → Lag: Enable Camera Lag = false, Enable Camera Rotation Lag = false. Class Defaults → Use Controller Rotation Yaw = false.
- **Kabul testleri:**

| # | Yap | Gör |
|---|---|---|
| 1 | Execution sırasında mouse'u oynat | Kamera dönmüyor |
| 2 | Sekans bitince mouse | Çalışıyor |
| 3 | Focus'ta mouse | Serbest ve gerçek zamanlı (yavaş değil) |
| 4 | Execution'da WASD | Hâlâ kilitli (refactor regresyonu yok) |

- **Bir şey ters giderse:**

| Belirti | Muhtemel neden |
|---|---|
| Mouse hâlâ çeviriyor | BP'de LookBlockedTags boşaltılmış veya DoLook dışında bir yol var |
| Hareket kilidi bozuldu | IsMovementBlocked refactor'u yanlış container'ı geçiyor |

- **Commit mesajı:** `feat(character): lock look input during execution via tags`
- **Kendini test et:**
  1. Neden `SetIgnoreLookInput` değil?
  2. Focus'ta mouse neden yavaşlamıyor?

<details><summary>Cevaplar</summary>

1. Elle aç/kapa; birisi açmayı unutursa kilit kalır. Tag kalkınca kilit kendiliğinden açılır.
2. Input, controller rotation'ı doğrudan değiştirir; time dilation'dan etkilenmez.
</details>

- **Görüşme cümlesi:** "Hareket ve bakış kilitleri aynı yardımcıdan geçen tag container'ları; hangi durumda kilitleneceği editörden ayarlanıyor."

---

### 10.2 Execution kamerası iskeleti
- **Durum:** ☑ tamam (commit `dad0d85`, `546692d` + PostInitializeComponents ve tick kapatma, 17 Ara; build temiz, testler geçti)
- **Mevcut durum:** A, B, C, D, E, F (tick kapatma hariç, tick henüz yok), G ve H kodda var. **Kalan:** (1) `SetGameplayCamera` şu an BeginPlay\'de Super\'dan sonra; plana göre `PostInitializeComponents`\'a taşınacak (karar). (2) I: build hiç alınmadı. (3) Kabul testleri yapılmadı. Testte kameranın yerinde kalması ve bitişte son açıya sıçraması GA\'daki eski hard cut kalıntısından; 10.3-A\'da düzelir.
- **Amaç:** Execution boyunca görüntüyü FollowCamera'dan görünmez şekilde devralan, karakterden bağımsız bir kamera.
- **Önce fikir:** Bayrak yarışı: ikinci koşucu, birinciyle yan yana aynı hızda koşarken bayrağı alır. İzleyen el değiştirmeyi fark etmez.
- **Ön koşul:** 10.1.
- **Kararlar:**

| Karar | Öneri | Neden |
|---|---|---|
| Sınıf | `UExecutionCameraComponent : UCameraComponent` | Character view hesabı ilk aktif kamera component'ini kullanır |
| Transform | Absolute location ve rotation | Karakter ışınlanınca kamera yerinde kalsın |
| FollowCamera'yı bulma | `SetGameplayCamera(UCameraComponent*)` ile açık referans | Component da bir UCameraComponent; "owner'daki kamerayı bul" kendini bulabilir |
| Devir sırası | Önce kendini Activate, sonra FollowCamera Deactivate | Tersi olursa bir an aktif kamera kalmaz |
| Kontrol durumu | `IsActive()` | Ayrı bool tutmaya gerek yok |
| SetGameplayCamera zamanı | `PostInitializeComponents` (Super'dan sonra) | Component BeginPlay'i (ilk senkron) actor BeginPlay'inin Super'ı içinde çalışır; referans ondan önce hazır olmalı |

- **Uygulama:**
  - **A.** Yeni `ExecutionCameraComponent.h/.cpp` (kendi log kategorisi `LogExecutionCamera`). Constructor: `bAutoActivate=false`, `SetUsingAbsoluteLocation(true)`, `SetUsingAbsoluteRotation(true)`, `PrimaryComponentTick.bCanEverTick=true`, `bStartWithTickEnabled=false`, `TickGroup=TG_PostUpdateWork`, `ControlTags.AddTag(State_Executing)`.
  - **B.** Public: `SetGameplayCamera`, `IsControllingView() const`. Protected: `BeginPlay`, `EndPlay`, `UPROPERTY(EditDefaultsOnly) FGameplayTagContainer ControlTags`. Private: `TWeakObjectPtr<UCameraComponent> GameplayCamera`, `TWeakObjectPtr<UAbilitySystemComponent> CachedASC`, `TMap<FGameplayTag, FDelegateHandle> ControlTagHandles`, `OnControlTagChanged`, `TakeControl`, `ReleaseControl`.
  - **C.** BeginPlay: Super → `GetAbilitySystemComponentFromActor(GetOwner())` (yoksa Warning) → her ControlTag için `RegisterGameplayTagEvent(NewOrRemoved).AddUObject` → ilk senkron.
  - **D.** OnControlTagChanged: `HasAnyMatchingGameplayTags(ControlTags)` ile olması gereken durumu hesapla; farklıysa Take/Release.
  - **E.** TakeControl: GameplayCamera yoksa Warning → `SetWorldLocationAndRotation(cam transform)` + `SetFieldOfView(cam->FieldOfView)` → `Activate()` → `cam->Deactivate()`.
  - **F.** ReleaseControl: `cam->Activate()` → `Deactivate()` → tick kapat.
  - **G.** EndPlay: unregister → kontroldeyse ReleaseControl → Super EN SON.
  - **H.** Character: `TObjectPtr<UExecutionCameraComponent> ExecutionCamera` (VisibleAnywhere), `CreateDefaultSubobject` + `SetupAttachment(RootComponent)`, `SetGameplayCamera(FollowCamera)`.
  - **I.** Editörü kapat, build (yeni component).
- **Editör işleri:** BP_ThirdPersonCharacter'da ExecutionCamera component'ini gör; Auto Activate kapalı olmalı.
- **Kabul testleri:**

| # | Yap | Gör |
|---|---|---|
| 1 | E'ye bas | Görüntüde zıplama yok; log "took control" |
| 2 | Sekansı izle | Kamera YERİNDE kalıyor, karakter ondan uzaklaşıyor (bağımsızlık kanıtı) |
| 3 | Sekans bitince | Görüntü oyuncuya dönüyor, log "released control" |
| 4 | Sekans ortasında PIE'yi durdur, tekrar başlat | Kamera temiz, uyarı yok |

- **Bir şey ters giderse:**

| Belirti | Muhtemel neden |
|---|---|
| E'de siyah frame veya zıplama | Devir sırası ters veya transform/FOV kopyalanmadı |
| "No GameplayCamera set" | SetGameplayCamera çağrılmadı veya component BeginPlay'inden sonra çağrıldı |
| Kamera karakterle birlikte gidiyor | Absolute location/rotation ayarlanmadı |
| Sekans bitince görüntü dönmüyor | Tag event kaydı yok veya ReleaseControl FollowCamera'yı açmıyor |

- **Commit mesajı:** `feat(camera): add free Execution camera that takes over the view`
- **Kendini test et:**
  1. Neden önce kendini aktif ediyor?
  2. Kamera neden karakterle birlikte ışınlanmıyor?

<details><summary>Cevaplar</summary>

1. Character, view hesaplarken ilk aktif kamerayı arar; FollowCamera önce kapanırsa bir frame hiç aktif kamera kalmaz ve görüntü pawn'ın merkezine sıçrar.
2. Absolute location/rotation: attach'li olsa da parent'ın transform'unu takip etmez.
</details>

- **Görüşme cümlesi:** "Execution kamerası ayrı bir CameraComponent; aynı transform ve FOV'da devraldığı için el değiştirme görünmez, sonra karakterden bağımsız hareket ediyor."

---

### 10.3 Travel motoru ve GA bağlantısı
- **Durum:** ☑ yapıldı (19 Ara, `8321093`)
- **Amaç:** Kamera her hedefte yeni açıya yumuşak ve gerçek zamanlı olarak ilerler.
- **Önce fikir:** Kameraman koşmaz, kızakla kayar: yavaş başlar, hızlanır, yavaşlayarak durur. Ve ağır çekim sahnesinde bile kendi normal hızında kayar.
- **Ön koşul:** 10.2.
- **Kararlar:**

| Karar | Öneri | Neden |
|---|---|---|
| Delta time | `FApp::GetDeltaTime()` | Gerçek zaman; global dilation'dan bağımsız |
| Easing | `FMath::InterpEaseInOut(0,1,Alpha,EaseExponent)` | Yumuşak başlangıç ve bitiş |
| Açı interpolasyonu | `FQuat::Slerp` | Rotator Lerp 179/-179'da ters tur atar |
| Başlangıç noktası | Kameranın şu anki transform'u | Yolun ortasında yeni travel gelirse oradan devam |
| Süre 0 | Anında yerleş, false döndür | Hard cut yedeği; çağıran beklemez |
| FrameShot çağrısı | GA ProcessNextTarget'ta teleporttan SONRA | TeleportToTarget sadece ışınlar (tek sorumluluk) |
| Kamera bulunamazsa | Verbose log, akış devam | Kamera isteğe bağlı |

- **Uygulama:**
  - **A0.** Eski hard cut kalıntısını sil (yeni planda yok): `GA_FocusExecution.h` içinde `ExecutionCameraYawOffset`, `ExecutionCameraPitch`, `ApplyExecutionCamera` bildirimi; `GA_FocusExecution.cpp` içinde `TeleportToTarget`'taki çağrı, fonksiyon gövdesi ve `GameFramework/Controller.h` include'u. BPGA_FocusExecution'da kayıtlı değerler sessizce düşer.
  - **A.** Kamera ayarları (EditDefaultsOnly, Category "Execution Camera|Shot" / "|Travel"): ShotYawOffset 35, ShotPitch -15, ShotDistance 350, FocusHeight 50, TravelDuration 0.35, EaseExponent 2.
  - **B.** Private travel durumu: `FVector StartLocation, EndLocation`, `FQuat StartRotation, EndRotation`, `float Duration, Elapsed`.
  - **C.** `bool StartTravel(FVector Loc, FRotator Rot, float InDuration)`: Start = mevcut; `InDuration <= 0` → `SetWorldLocationAndRotation(Loc, Rot)`, tick kapat, return false; değilse Elapsed=0, tick aç, return true.
  - **D.** `TickComponent`: Super → `Elapsed += FApp::GetDeltaTime()` → `Alpha = Clamp(Elapsed/Duration, 0, 1)` → `Eased = InterpEaseInOut` → `Lerp` konum, `FQuat::Slerp` açı → `SetWorldLocationAndRotation` → `Alpha >= 1` ise tick kapat.
  - **E.** `bool FrameShot(const AActor* Subject, const AActor* Target)`: FacingYaw = (Target - Subject) yönünün yaw'ı; FocusPoint = iki konumun ortası + (0,0,FocusHeight); ShotDir = `FRotator(ShotPitch, FacingYaw + ShotYawOffset, 0).Vector()`; Loc = FocusPoint - ShotDir * ShotDistance; Rot = ShotDir.Rotation(); `return StartTravel(Loc, Rot, TravelDuration)`.
  - **F.** ReleaseControl tick'i kapatır (10.2'de var, kontrol et).
  - **G.** GA: `TWeakObjectPtr<UExecutionCameraComponent> ExecutionCamera`. ActivateAbility'de avatar'dan `FindComponentByClass`; yoksa Verbose. ProcessNextTarget: TeleportToTarget'tan sonra kamera varsa `FrameShot(Avatar, Target)`. EndAbility'de Reset.
  - **H.** Editörü kapat, build.
- **Editör işleri:** yok (ayarlar BP_ThirdPersonCharacter → ExecutionCamera Details'ta görünür).
- **Kabul testleri:**

| # | Yap | Gör |
|---|---|---|
| 1 | 3 hedefle Execution | Kamera her hedefe ilerleyerek gidiyor, easing hissediliyor |
| 2 | Süreyi gözle ölç | Yaklaşık 0.35 sn, ağır çekim DEĞİL |
| 3 | TravelDuration = 1.0 | Easing net görülüyor |
| 4 | TravelDuration = 0 | Hard cut |
| 5 | Hedefler oyuncunun arkasında | Ters tur yok (kısa yoldan dönüyor) |
| 6 | Saldırı kamera yoldayken başlıyor | Bu adımda NORMAL (10.4'te düzelir) |

- **Bir şey ters giderse:**

| Belirti | Muhtemel neden |
|---|---|
| Travel 10 kat yavaş | DeltaTime parametresi (dilated) kullanılmış |
| Kamera ışınlanıyor | Tick açılmadı veya Duration 0 |
| 360 derece tur | Rotator Lerp kullanılmış |
| Kamera karakterin içinde | ShotDir işareti ters (Loc = FocusPoint + ...) |
| Titreme | TickGroup erken; kamera karakter hareketinden önce güncelleniyor |

- **Commit mesajı:** `feat(camera): real-time eased travel and per-target framing`
- **Kendini test et:**
  1. Neden TickComponent'in DeltaTime parametresi değil?
  2. StartTravel neden bool döndürüyor?

<details><summary>Cevaplar</summary>

1. Component tick'inin DeltaTime'ı global time dilation ile ölçeklenir; slow-mo'da travel 10 kat uzar. `FApp::GetDeltaTime()` gerçek frame süresi.
2. Çağıran "haber gelecek mi?" bilmeli: true = yoldayım, varınca haber veririm; false = anında yerleştim, bekleme.
</details>

- **Görüşme cümlesi:** "Kamera travel'ı gerçek delta time ile, ease-in-out ve quaternion slerp ile; slow-mo'da da Lead'in istediği hızda akıyor."

---

### 10.4 Kamera varınca saldırı
- **Durum:** ◐ Üç hedefte normal akış geçti. Süre 0 ve kamerasız akış ayrıca test edilecek.
- **Amaç:** Saldırı ancak kamera yerine oturduktan sonra başlar.
- **Önce fikir:** Yönetmen "kayıt!" demeden oyuncu oynamaz. Kamera "hazırım" der, sonra aksiyon.
- **Ön koşul:** 10.3.
- **Kararlar:**

| Karar | Öneri | Neden |
|---|---|---|
| Haber kanalı | Gameplay event `Event.Camera.Arrived` | GA kameraya doğrudan bağımlı olmaz |
| Kamerada sıra | ÖNCE tick kapat, SONRA event | Haberi alan GA aynı çağrıda yeni travel başlatabilir |
| GA'da bekleme | `bool bAwaitingCamera` bileti + tek dinleyici | 9.2 ile aynı kalıp |
| FrameShot false ise | Hemen PlayAttack | Süre 0'da haber gelmez; beklersek sonsuza takılır |
| Alternatif | Özel AbilityTask (WaitCameraTravel) | Daha genel ama daha çok kod; şimdilik seçilmedi (ADR-016) |

- **Uygulama:**
  - **A.** (ZATEN VAR, commit `546692d`) `VeilGameplayTags`: `Event_Camera_Arrived` ("Event.Camera.Arrived"), yorum: "Sent by ExecutionCamera when a timed travel finishes."
  - **B.** Kamera TickComponent: `Alpha >= 1` → tick kapat → `CachedASC` varsa `HandleGameplayEvent(Event_Camera_Arrived, &Payload)` (Payload.Instigator = owner).
  - **C.** GA: montage kodunu `void PlayAttack()`'e taşı (PlayMontageAndWait + bağlamalar).
  - **D.** GA: `StartListeningForCamera()`: tek `WaitGameplayEvent(Event_Camera_Arrived, nullptr, false, true)`, ActivateAbility'de ProcessNextTarget'tan önce. `UFUNCTION() OnCameraArrived(FGameplayEventData)`.
  - **E.** ProcessNextTarget sonu: `FrameShot` true ise `bAwaitingCamera = true` ve return; değilse (kamera yok veya süre 0) `PlayAttack()`.
  - **F.** OnCameraArrived: `!bAwaitingCamera` ise return; değilse `bAwaitingCamera = false` → `PlayAttack()`.
  - **G.** EndAbility: `bAwaitingCamera = false`.
- **Editör işleri:** yok.
- **Kabul testleri:**

| # | Yap | Gör |
|---|---|---|
| 1 | 3 hedefle Execution | Her hedefte: ışınlan → kamera gelir → sonra saldırı |
| 2 | Vuruş anlarını izle | Vuruş hep kadrajda |
| 3 | TravelDuration = 0 | Takılma yok, saldırılar hemen |
| 4 | ExecutionCamera'yı geçici kaldır | Sekans kamerasız da çalışıyor |
| 5 | Bekleme sırasında karakter | Ağır çekimde değil (telafili idle) |

- **Bir şey ters giderse:**

| Belirti | Muhtemel neden |
|---|---|
| İlk hedefte takılma | Dinleyici ProcessNextTarget'tan sonra başlıyor |
| Süre 0'da takılma | FrameShot false iken GA yine bekliyor |
| Saldırı iki kez | Bilet yırtılmıyor veya iki dinleyici |
| Sonraki travel hiç başlamıyor | Kamera event'i tick'i kapatmadan gönderiyor, sonra kapatıyor (yeni travel'ı öldürüyor) |

- **Commit mesajı:** `feat(ability): wait for camera arrival before attacking`
- **Kendini test et:**
  1. Kamera neden önce tick'i kapatıyor?
  2. FrameShot neden bool?

<details><summary>Cevaplar</summary>

1. Event senkron işlenir: GA aynı çağrı içinde PlayAttack ve sonraki hedefte yeni FrameShot başlatabilir. Tick'i event'ten sonra kapatırsak yeni başlayan travel'ı da durdururuz.
2. Süre 0 veya kamera yoksa "vardım" haberi hiç gelmez; GA beklememesi gerektiğini dönüş değerinden öğrenir.
</details>

- **Görüşme cümlesi:** "Önce kadraj, sonra aksiyon: kamera vardığında bir gameplay event gönderiyor ve saldırı ancak o zaman başlıyor."

---

### 10.4.1 Kılıç ve saldırı animasyonu
- **Durum:** ◐ 19 Aralık'ta kaydedildi. Üç hedefli PIE geçti, manuel kabul bekliyor.
- **Amaç:** Kamera yerleşince Quinn tek kılıç darbesi vurur. Hedef vuruş karesinde ragdoll'a geçer.
- **Önce fikir:** Kılıç sahnedeki aksesuardır. Vuruş işaretini montage verir.
- **Ön koşul:** 9.1 ile 9.6 ve 10.4 normal akışı. Yerel Fab paketleri kurulu olmalı.

**Kararlar**

| Karar | Öneri | Neden |
|---|---|---|
| Klip | `Attack4_IP`, 0,93 sn, in-place | Kısa saldırı teleport noktasını korur. |
| Silah | `SM_Sword_08`, mevcut `HandGrip_R` | Kılıç sağ eli izler. Skeleton üzerinde değişiklik gerekmez. |
| Mesafe | 150 cm, hız 1.0 | 165 cm'de uzaklaşan bir NPC ile kılıç arasında boşluk görüldü. |

**Uygulama ve editör işleri**

A. Content Browser > Retarget Animations ile `SKM_Quinn_Sword` üzerinden `SKM_Quinn_Simple` hedefine aktar. Çıktı `/Game/Animations/AS_OneHandedSwordAnimV1_Attack4_IP`, Skeleton `SK_Mannequin`, Enable Root Motion kapalı.

B. `/Game/ThirdParty/AM_FocusSwordAttack` içinde `DefaultSlot` kullan. Notifies > Send Gameplay Event için Event Tag = `Event.Focus.Hit`, Montage Tick Type = `Branching Point`. Tek notify, 30 fps'de 10. kare (0,333 sn).

C. `BP_ThirdPersonCharacter` > Components > Mesh > `FocusSword` (Static Mesh Component). Static Mesh = `/Game/MedievalSword/StaticMeshes/SM_Sword_08`. Parent Socket = `HandGrip_R` (`hand_r`). Relative Location sıfır, Rotation X/Y/Z yaklaşık -26,01° / 4,95° / 166,16°, Scale 1. Visible açık, Collision Presets = NoCollision, Simulate Physics ve Generate Overlap Events kapalı.

D. `BPGA_FocusExecution` > Class Defaults > Execution bölümünde Attack Montage = `AM_FocusSwordAttack`, Attack Distance = 150 cm, Attack Play Rate = 1.0. Neutralize Effect = `GE_Neutralize` korunur. İki Blueprint'i Compile ve Save ile kaydet.

**Kabul testleri**

| # | Yap | Gör |
|---|---|---|
| 1 | PIE'da karakteri incele | ☑ Sağ elde görünür kılıç, NoCollision, fizik kapalı. |
| 2 | GAS üzerinden Focus aç, üç NPC seç ve Execute gönder | ☑ Üç kez teleport, kamera varışı ve hedef başına tek Hit. |
| 3 | Sekans sonunu kontrol et | ☑ Üç NPC'de neutralized ve mesh physics açık. İptal yok, kamera kontrolü bıraktı. |
| 4 | Q, sol tık ve E ile hareketli ve duran NPC'lerde dene | ☐ Vuruş gövdeye denk gelir, bitince hareket ve bakış geri gelir. |

**Bir şey ters giderse**

| Belirti | Muhtemel neden |
|---|---|
| Başka bilgisayarda E çalışmıyor | Yerel montage eksik, ability aktivasyon kontrolü geçmiyor. |
| Animasyon var, ragdoll yok | Notify tag'i, Branching Point veya Neutralize Effect atamasını kontrol et. |
| Kılıç hedefe yetişmiyor | NPC kamera beklerken yer değiştirebilir. Vuruşu fiziksel temas tetiklemez. |

**Geri dönüş** Eski `/Game/Animations/AM_FocusAttack` korunuyor. Elle geri dönmek için Attack Montage olarak onu seç, Attack Distance = 100 cm ve Attack Play Rate = 0.7 yap. Kılıçsız kurulumda FocusSword mesh referansını da temizle. Otomatik yedek geçişi yok. Yerel yedek `Saved/VeilSwordBackup-20261219-205034` altında.

- **Commit mesajı:** `docs: document local Focus sword setup and PIE checks` (yalnızca dokümantasyon için öneri). Paylaşım öncesi [D9](../STATUS.md#debt) açık.
- **Kendini test et**
  1. Kılıçta collision kapalıyken vuruş nasıl işlenir?
  2. In-place klip neden seçildi?

<details>
<summary>Cevaplar</summary>

1. Notify, oyuncunun ASC'sine Event.Focus.Hit gönderir. Ability geçerli hedefe GE_Neutralize uygular.
2. Saldırı noktasını teleport belirler. Klip ilave root motion ile karakteri ilerletmez.

</details>

- **Görüşme cümlesi:** Saldırı klibini Quinn'e uyarladım ve vuruşu montage üzerindeki tek notify ile mevcut GAS akışına bağladım.

---

### 10.4.2 NPC Hit Reaction
- **Durum:** ◐ C++ build ve otomatik PIE geçti. Manuel kabul bekliyor.
- **Amaç:** NPC, vuruşta kısa bir tepki gösterir ve ardından ragdoll'a geçer.
- **Önce fikir:** Oyuncu vuruş işaretini verir. NPC düşüşün zamanını kendi animasyonuna göre belirler.
- **Ön koşul:** 9.5, 10.4.1 ve NPC AnimBP içinde DefaultSlot.

**Kararlar**

| Karar | Öneri | Neden |
|---|---|---|
| Oyun durumu | State.Neutralized vuruşta uygulanır | NPC beklerken tekrar seçilemez. |
| Tepki | Attack4_React_IP | Oyuncunun Attack4_IP saldırısıyla eşleşir. |
| Fiziğe geçiş | Montage blend out başlangıcı | NPC idle pozuna dönmeden fizik başlar. |

**Uygulama ve editör işleri**

A. `NPCCharacter.h` içinde `HitReactionMontage` NPC sınıfının varsayılan ayarıdır.

B. `NPCCharacter.cpp` içinde `HandleNeutralized` önce AI, hareket ve capsule'ı durdurur. `Montage_Play` çağrısına vuruş anındaki global hızın tersi verilir. Kamera ve saldırı kuyruğu bağımsız ilerler.

C. `OnHitReactionBlendingOut` normal bitişte ve kesilmede `StartRagdoll` çağırır. Animasyon yoksa veya oynatılamazsa fizik doğrudan açılır. `EndPlay` kayıtlı callback'i temizler.

D. `BP_AI` > Class Defaults > Neutralization > Hit Reaction Montage alanında `AM_NPC_HitReaction` kullan. Kaynak `SKM_Manny_Sword`, hedef `SKM_Manny_Simple`. Slot = DefaultSlot, Auto Blend Out açık, tekrar yok. Hasar klibine ikinci Hit notify ekleme.

E. Yerel `/Game/ThirdParty/AS_OneHandedSwordAnimV1_Attack4_React_IP` klibi 30 fps'de kaynak kare 6 ile 18 arasını içerir (0,4 sn). `/Game/ThirdParty/AM_NPC_HitReaction` için Blend In ve Blend Out 0,006 sn, Blend Out Trigger Time 0. Hedefteki fizik, süre saymak yerine animasyonun bitişine bağlıdır.

**Kabul testleri**

| # | Yap | Gör |
|---|---|---|
| 1 | Q, sol tık ve E ile tek NPC'ye saldır | ☐ Hedef hareketi bırakır, tepki verir ve düşer. |
| 2 | GAS üzerinden üç NPC seç | ☑ Üçü de önce fizik kapalıyken tepki verdi, sonra ragdoll'a geçti. Son ölçüm 0,390 / 0,390 / 0,359 sn. |
| 3 | Tepkiyi kes | ☑ Kesilme callback'i fiziği başlattı. Sekans iptal olmadı. |
| 4 | Montage ataması olmayan NPC'yi vur | ☑ Geçici NPC'de vuruş ve ragdoll aynı karede gerçekleşti. |

**Bir şey ters giderse**

| Belirti | Muhtemel neden |
|---|---|
| NPC hemen düşüyor | Montage ataması veya skeleton uyumu eksik. |
| NPC hareketsiz bekliyor | AnimBP slot'u, animasyon güncellemesi veya Auto Blend Out ayarı. |

- **Commit mesajı:** `feat: play NPC hit reaction before ragdoll` (yalnızca öneri).
- **Kendini test et**
  1. Neden State.Neutralized hemen uygulanır?
  2. Neden animasyonun tamamen bitmesini beklemiyoruz?

<details>
<summary>Cevaplar</summary>

1. Devriye, hareket ve seçim aynı anda durmalıdır.
2. Blend out başladığında son hasar pozunu koruyarak fiziğe geçebiliriz.

</details>

- **Görüşme cümlesi:** NPC'nin oyun durumunu vuruşta GAS ile güncelledim ve ragdoll başlangıcını kendi montage callback'ine bağladım.

---

### 10.4.3 Havada Focus
- **Durum:** ◐ Kayıt ve otomatik PIE geçti. Manuel kabul bekliyor.
- **Amaç:** Sekiz metreden atlayıp yere inmeden beş NPC seçmek ve Execution başlatmak.
- **Önce fikir:** Aynı atlayışı tekrar edebilmek için avluda sabit hedefler, arkada hareketli hedefler var.
- **Ön koşul:** Focus, seçim ve Execution. Güncel animasyonlar için 10.4.1 ve 10.4.2 yerel assetleri.

**Kararlar**

| Karar | Öneri | Neden |
|---|---|---|
| Ayrı harita | `/Game/ThirdPerson/Lvl_FocusTest` | Ana harita ve başlangıç ayarı korunur. |
| Yedi BP_AI | Zeminde üç, iki yan platformda birer, üst terasta iki | İlk beş hedef atlayışta 15 m içinde kalır. |
| NavMesh | Yalnızca arka teras | İki devriye sabit hedefleri engellemez. |

**Uygulama ve editör işleri**

A. Content Browser > ThirdPerson > Lvl_FocusTest aç. Play > Spawn Player At > Default Player Start seç.

B. Turkuaz yol üzerindeki beyaz oklara doğru W ile koş. Son okta Space ile atla. Kenarı geçince W'yi bırak, Q'ya bas ve aşağı bak.

C. Öndeki iki NPC'yi, ortadaki NPC'yi ve yan platformlardaki iki NPC'yi sol tıkla seç. Havada E'ye bas.

D. Tekrar atlamak için başlangıçtan bakınca solda kalan turkuaz rampayı kullan. Etkisizleşen hedefleri sıfırlamak için PIE'ı durdurup yeniden başlat.

**Kabul testleri**

| # | Yap | Gör |
|---|---|---|
| 1 | Koş, zıpla, havada Focus aç | ☑ Global hız 0,1. |
| 2 | Görüşü sırayla hedeflere çevir, Event.Focus.Mark gönder | ☑ Beş seçim de havada. Uzaklıklar 10,70 ile 13,80 m arasında. |
| 3 | Havada Event.Focus.Execute gönder | ☑ Beş NPC etkisiz ve fizikte. Oyuncu zeminde, global hız 1,0. |
| 4 | Haritayı yeniden aç ve rampayı çık | ☑ Devriyeler hareket etti. Karakter rampadan başlangıca dönüp yeniden atladı. |
| 5 | Aynı akışı klavye ve fareyle oyna | ☐ Kamera, seçim işaretleri ve vuruşların okunabilirliğini değerlendir. |

**Bir şey ters giderse**

| Belirti | Muhtemel neden |
|---|---|
| Atlayış yerine başka yerde doğuyorum | Play From Here veya Current Camera Location seçilmiş olabilir. |
| Ortada büyük renkli kare | Targeting > Debug > Draw Debug açık olabilir. Bkz. D11. |
| Arka devriye seçilemiyor | Menzil üç boyutlu. Terasa yaklaşarak dene. |

- **Commit mesajı:** `feat: add aerial Focus test courtyard` (yalnızca öneri).
- **Kendini test et**
  1. Yükseklik farkı seçimi nasıl etkiler?
  2. Neden beş hedef sabit?

<details>
<summary>Cevaplar</summary>

1. Menzil ölçümü üç ekseni de içerir. Dikey uzaklık arttıkça yatay erişim azalır.
2. Aynı atlayışı ve kamera açılarını tekrar karşılaştırmak için hedeflerin konumu korunur.

</details>

- **Görüşme cümlesi:** Seçim, kamera ve saldırı sırasını tek bir atlayışta tekrar edebilmek için ayrı bir test avlusu kurdum.

---

### 10.5 Aday açılar (engel ve görüş)
- **Durum:** ☐ yapılmadı
- **Amaç:** Kamera duvara gömülmeden, hem oyuncuyu hem hedefi gören bir açı seçer.
- **Önce fikir:** Fotoğrafçı önce favori açısını dener; direk varsa bir adım yana kayar. Hiçbiri kusursuz değilse en iyisini seçer.
- **Ön koşul:** 10.4.
- **Kararlar:**

| Karar | Öneri | Neden |
|---|---|---|
| Aday yapısı | `USTRUCT(BlueprintType) FExecutionShot { YawOffset, Pitch, Distance }` | Editörden düzenlenebilir liste |
| Sıra | Liste sırası = öncelik, ilk geçen kazanır | Öngörülebilir, ucuz |
| Sığma kanalı | ECC_Camera sphere sweep | Level'ın kamera collision ayarlarına saygı |
| Görüş kanalı | Object type trace: WorldStatic, WorldDynamic, Pawn, ECC_Targetable | Diğer NPC'ler açıkça dahil; cesetler (PhysicsBody) engellemez |
| Sweep sonucu | `Hit.Location` | ImpactPoint yüzeydeki nokta; sphere merkezi değil |
| Hiçbiri geçmezse | En yüksek puanlı + log | Asla takılma |

- **Uygulama:**
  - **A.** Header: `FExecutionShot` USTRUCT; `TArray<FExecutionShot> ShotCandidates` (constructor varsayılanları: (35,-15,350), (-35,-15,350), (0,-30,300), (70,-10,300), (-70,-10,300)). ShotYawOffset/Pitch/Distance silinir, FocusHeight kalır. Ayarlar: ProbeRadius 12, MinClearanceRatio 0.6, bDrawDebug.
  - **B.** cpp'ye özel `struct FShotEvaluation { FVector Location; FRotator Rotation; float Score = -1; bool bPassed = false; }`; header'da forward declaration.
  - **C.** `EvaluateShot(Shot, Subject, Target, FocusPoint, FacingYaw)`: (a) DesiredLoc hesapla; `SweepSingleByChannel(FocusPoint → DesiredLoc, ECC_Camera, Sphere(ProbeRadius))`, Subject ve Target ignore; hit varsa Location = Hit.Location, ratio = Hit.Distance / Distance, yoksa 1. (b) Location'dan Subject'e ve Target'a `LineTraceSingleByObjectType` (FCollisionObjectQueryParams ile 4 tip), ikisi ignore; görünen sayısı. (c) Rotation = (FocusPoint - Location).Rotation(). (d) Score = ratio + görünen. (e) bPassed = ratio >= MinClearanceRatio && görünen == 2. (f) bDrawDebug: geçen yeşil, kalan kırmızı.
  - **D.** FrameShot: liste boşsa Warning + false. Sırayla değerlendir; ilk bPassed → StartTravel. Hiçbiri geçmezse en yüksek Score + Log "fallback".
  - **E.** Editörü kapat, build (USTRUCT).
- **Editör işleri:** Test haritasında duvar, sütun ve dar koridor yanına NPC yerleştir.
- **Kabul testleri:**

| # | Yap | Gör |
|---|---|---|
| 1 | Açık alan | İlk aday (35, -15) |
| 2 | NPC duvar dibinde | Kamera duvara gömülmüyor, başka aday |
| 3 | Arada sütun | Sütunun arkasından çekmiyor |
| 4 | Önde başka NPC | O NPC kadrajı kapatmıyor |
| 5 | Köşe | Geçerli bir aday seçiliyor |
| 6 | Dar koridor | Fallback logu, takılma yok |
| 7 | Ceset kadrajda | Görüşü engellemiyor |
| 8 | Aday sırasını değiştir | Seçim değişiyor |

- **Bir şey ters giderse:**

| Belirti | Muhtemel neden |
|---|---|
| Hep fallback | Subject/Target ignore edilmedi (kendine çarpıyor) |
| Kamera duvarın içinde | ImpactPoint kullanılmış |
| Cesetler görüşü engelliyor | Görüş trace'ine PhysicsBody eklenmiş |
| Debug çizgisi yok | bDrawDebug kapalı veya ENABLE_DRAW_DEBUG dışı build |

- **Commit mesajı:** `feat(camera): evaluate shot candidates for clearance and visibility`
- **Kendini test et:**
  1. Sığma ve görüş neden farklı kanallar kullanıyor?
  2. Neden Hit.ImpactPoint değil Hit.Location?

<details><summary>Cevaplar</summary>

1. Sığma level'ın kamera collision ayarlarına uymalı (ECC_Camera); görüşte ise hangi objelerin engel olduğunu açıkça seçmek istiyoruz (NPC'ler dahil, cesetler hariç).
2. Sweep'te Location kürenin durduğu merkezdir; ImpactPoint duvar yüzeyindeki temas noktası. Kamerayı ImpactPoint'e koymak duvara gömer.
</details>

- **Görüşme cümlesi:** "Kamera sıralı aday açıları sığma ve görüş testinden geçiriyor; ilk uygun açıyı, yoksa en iyisini seçiyor ve asla takılmıyor."

---

### 10.6 Dönüş ve hard cut yedeği
- **Durum:** ☐ yapılmadı
- **Amaç:** Sekans bitince kamera oyuncuya yumuşakça döner; yol engelliyse hard cut.
- **Önce fikir:** Kameraman çekim bitince koşarak değil, yürüyerek eski yerine döner. Arada duvar varsa yürümez, "kesme" yapar.
- **Ön koşul:** 10.5.
- **Kararlar:**

| Karar | Öneri | Neden |
|---|---|---|
| Bitiş | Anında ReleaseControl yerine `BeginReturn` | Sıçrama yok |
| Dönüş hedefi | Her tick canlı FollowCamera transform'u | Oyuncu dönüşte hareket edebilir |
| Yol kısaltma | Control rotation = kameranın mevcut yaw'ı | Boom kameranın baktığı yöne döner, dönüş kısa |
| Süre | ReturnDuration 0.4 | Travel'dan biraz uzun, sakin |
| Yol kontrolü | StartTravel içinde ECC_Camera sphere sweep | Engel varsa süre 0 (hard cut) + log |
| Dönüşte tekrar Executing | Dönüşü iptal et, kontrolde kal | Hızlı yeniden E'de zıplama yok |
| EndPlay | Her durumda anında ReleaseControl | PIE durdurma temiz |

- **Uygulama:**
  - **A.** Ayarlar: ReturnDuration 0.4. Private: `bool bReturning`.
  - **B.** OnControlTagChanged: kontrol kalkınca `BeginReturn()`; kontrol gelince `bReturning` ise iptal et (bReturning=false) ve kontrolde kal.
  - **C.** BeginReturn: owner'ın controller'ı → `SetControlRotation(FRotator(cur pitch, kamera yaw, 0))` → `bReturning = true` → `StartTravel(FollowCamera transform, ReturnDuration)`.
  - **D.** TickComponent: `bReturning` ise EndLocation/EndRotation her tick FollowCamera'dan güncellenir. Varışta `bReturning` ise ReleaseControl (Arrived event'i gönderilmez).
  - **E.** StartTravel başında: mevcut konumdan hedefe `SweepSingleByChannel(ECC_Camera, Sphere(ProbeRadius))`, owner ignore; hit varsa Duration = 0 + Log "path blocked, hard cut".
  - **F.** EndPlay: kontroldeyse anında ReleaseControl (dönüş beklenmez).
- **Editör işleri:** yok.
- **Kabul testleri:**

| # | Yap | Gör |
|---|---|---|
| 1 | Sekans sonu | Kamera oyuncuya yumuşak dönüyor |
| 2 | Dönüş sırasında WASD ve mouse | Serbest (Executing kalktı) |
| 3 | Son hedef duvarın arkasında | Hard cut + log |
| 4 | Sekans biter bitmez Q + seçim + E | Kamera zıplamıyor |
| 5 | Dönüş ortasında PIE durdur | Temiz |

- **Bir şey ters giderse:**

| Belirti | Muhtemel neden |
|---|---|
| Dönüş sonunda küçük zıplama | Hedef canlı güncellenmiyor |
| Dönüş çok uzun bir tur | Control rotation eşitlenmedi |
| Hızlı yeniden E'de siyah frame | Dönüş iptalinde FollowCamera aktif edilmiş |
| Her geçişte hard cut | Sweep owner'ı veya karakter capsule'ünü vuruyor |

- **Commit mesajı:** `feat(camera): smooth return to follow camera with blocked-path hard cut`
- **Kendini test et:**
  1. Dönüş hedefi neden her tick güncelleniyor?
  2. Control rotation'ı neden kameranın yaw'ına eşitliyoruz?

<details><summary>Cevaplar</summary>

1. Executing kalkınca oyuncu hareket edebilir; FollowCamera da yer değiştirir. Sabit hedef dönüş sonunda zıplama yaratır.
2. FollowCamera boom ile control rotation'ın yönünde durur; yaw'ları eşitlersek FollowCamera kameraya yakın bir yere gelir ve dönüş yolu kısalır.
</details>

- **Görüşme cümlesi:** "Sekans bitince kamera canlı oyuncu kamerasına doğru dönüyor; yol bir duvarla kesiliyorsa hard cut'a düşüyor."

---

### 10.7 MVP testi ve video
- **Durum:** ☐ yapılmadı
- **Amaç:** Tüm akışın uçtan uca doğrulanması ve kaydı.
- **Önce fikir:** Prova: kostüm, ışık, kamera, hepsi birlikte.
- **Ön koşul:** 10.1 ile 10.4 (MUST); 10.5 ve 10.6 varsa onlar da.
- **Kararlar:**

| Karar | Öneri | Neden |
|---|---|---|
| Video süresi | 30 ile 60 sn | Lead'e hızlı gösterim |
| Etiket | `v0.1-mvp` | Geri dönülebilir sabit nokta |

- **Uygulama:**
  - **A.** Aşağıdaki test tablosunu çalıştır, sonuçları STATUS'a yaz.
  - **B.** Kayıt (OBS veya Editor → Take Recorder değil, ekran kaydı yeterli).
  - **C.** Commit + `git tag v0.1-mvp`.
- **Editör işleri:** Test haritası: açık alan, duvar, sütun, 5 NPC.
- **Kabul testleri:**

| # | Yap | Gör |
|---|---|---|
| 1 | Q | Zaman yavaş, HUD açık |
| 2 | Nişan + LMB, 3 hedef | Sayaç 3/5, marker'lar |
| 3 | E | Hedefler yakından uzağa |
| 4 | Her hedef | Teleport → kamera travel → saldırı → vuruşta ragdoll |
| 5 | Sekans sonu | Kamera döner, zaman normal, kilitler açık |
| 6 | Sekansta WASD ve Space | Kilitli |
| 7 | Sekansta mouse | Kilitli |
| 8 | Sekansta E, Q, LMB spam | Etkisiz |
| 9 | Disabled hedef | Atlanıyor |
| 10 | Boş seçimde E | Etkisiz, Focus devam |
| 11 | Bitince yeni Focus | Seçim temiz |
| 12 | PIE durdur/başlat (sekans ortasında) | Temiz |
| 13 | Ceset | Seçilemiyor, içinden geçiliyor |

- **Bir şey ters giderse:**

| Belirti | Muhtemel neden |
|---|---|
| Herhangi bir satır başarısız | İlgili adımın "Bir şey ters giderse" tablosuna dön |

- **Commit mesajı:** `chore(release): MVP focus execution with cinematic camera`
- **Kendini test et:**
  1. Bir Execution sırasında hangi tag'ler hangi sistemleri tetikliyor?
  2. Sekansın hiçbir yerinde timer olmadığını nasıl kanıtlarsın?

<details><summary>Cevaplar</summary>

1. State.Executing: time dilation + telafi, hareket ve bakış kilidi, kamera devri, GA_Focus bloklama. State.Neutralized: NPC tepkisi. Event.Focus.Hit ve Event.Camera.Arrived: GA ilerlemesi.
2. Kaynakta `SetTimer` ve `WaitDelay` grep'i boş; ilerleme sadece BlendOut, Hit ve Arrived event'lerinde.
</details>

- **Görüşme cümlesi:** "MVP'de Lead'in tarif ettiği akışın tamamı timer'sız, tag ve event tabanlı çalışıyor ve kamera her hedefte önce kadrajı kuruyor."
