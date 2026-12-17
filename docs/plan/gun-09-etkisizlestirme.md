# Gün 9: Etkisizleştirme

**Gün sonu hedefi:** vuruş anında NPC etkisiz hale gelir (AI durur, ragdoll, seçilemez).
**Ön koşul:** Gün 8 sonu ([00](00-tamamlananlar.md)), temiz build.
**Kapanış:** defter notu `docs/notes/gun-09.md`, commit, STATUS güncel.

> **Durum:** Gün 9 tamam (17 Aralık sabahı). Kod bu dosyadaki planla birebir örtüşüyor; tek fark 9.6'da parametre `AActor*` (const değil). Sadece gün sonu defter notu eksik.

---

### 9.1 Vuruş anı: Anim Notify → Gameplay Event
- **Durum:** ☑ tamam (commit `84fe596`)
- **Amaç:** Saldırı animasyonunun vuruş karesinde GAS'a bir event göndermek. Zamanlama animasyondan gelir, timer'dan değil.
- **Önce fikir:** Notify, film şeridine yapıştırılmış bir "şimdi!" etiketi. Film yavaş da oynasa hızlı da, etiket hep aynı karede okunur.
- **Ön koşul:** Gün 8.
- **Kararlar:**

| Karar | Öneri | Neden |
|---|---|---|
| Notify tipi | Genel `UAnimNotify_SendGameplayEvent` | Her animasyon olayı için tekrar kullanılır |
| Hazır `SendGameplayEventToActor`? | Hayır | ASC bulamayınca Error basar; montage önizlemesinde log kirlenir |
| Notify imzası | 3 parametreli UE5 imzası | 2 parametreli imza deprecated |
| Montage Tick Type | Branching Point | Notify tam karesinde, frame atlamadan tetiklenir |

- **Uygulama:**
  - **A.** `VeilGameplayTags.h/.cpp`: `Event_Focus_Hit` ("Event.Focus.Hit"), yorum: "Sent by anim notify at the impact frame of the attack montage." (`UE_DECLARE_GAMEPLAY_TAG_EXTERN` / `UE_DEFINE_GAMEPLAY_TAG_COMMENT`).
  - **B.** Yeni `AnimNotify_SendGameplayEvent.h`: `UCLASS(meta=(DisplayName="Send Gameplay Event"))`, `: UAnimNotify`. `UPROPERTY(EditAnywhere, meta=(Categories="Event")) FGameplayTag EventTag`. Override: `Notify(USkeletalMeshComponent*, UAnimSequenceBase*, const FAnimNotifyEventReference&)`, `GetNotifyName_Implementation() const`.
  - **C.** `.cpp`: Super::Notify → MeshComp null mu → `Owner = MeshComp->GetOwner()` → `EventTag.IsValid()` → `UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Owner)`; ASC yoksa sessizce return. `FGameplayEventData Payload { EventTag, Instigator = Owner }` → `ASC->HandleGameplayEvent(EventTag, &Payload)`. Log Verbose (kendi log kategorisi).
  - **D.** `GetNotifyName_Implementation`: tag geçerliyse `EventTag.ToString()`, değilse Super.
  - **E.** Editörü kapat, build (yeni UCLASS).
- **Editör işleri:** AM_FocusAttack aç → Notifies track → vuruş karesinde sağ tık → Add Notify → Send Gameplay Event → Details: Event Tag = Event.Focus.Hit, Montage Tick Type = Branching Point.
- **Kabul testleri:**

| # | Yap | Gör |
|---|---|---|
| 1 | Montage önizlemesini oynat | Output Log'da error yok |
| 2 | Timeline'a bak | Notify üzerinde "Event.Focus.Hit" yazıyor |
| 3 | PIE, Verbose log açık (`log LogAnimNotifyGAS Verbose`), 3 hedefe Execution | Her saldırıda bir kez "Sent Event.Focus.Hit", vuruş anında |
| 4 | AttackPlayRate = 1.5, tekrar | Event yine vuruş anında |

- **Bir şey ters giderse:**

| Belirti | Muhtemel neden |
|---|---|
| Hiç log yok | Notify yanlış montage'da, tag boş veya Verbose açılmadı |
| Önizlemede error | Hazır SendGameplayEventToActor kullanılmış veya null kontrolü eksik |
| Event iki kez | Notify iki kez eklenmiş |
| Notify listesinde sınıf yok | Live Coding ile derlendi; editörü kapatıp build et |

- **Commit mesajı:** `feat(anim): add reusable Send Gameplay Event anim notify`
- **Kendini test et:**
  1. Neden timer yerine notify?
  2. ASC yoksa neden Error değil de sessiz çıkış?

<details><summary>Cevaplar</summary>

1. Timer global time dilation ile yavaşlar; notify animasyona bağlı ve oyuncunun animasyonu telafili, vuruş hep doğru karede.
2. Montage editör önizlemesinde mesh'in owner'ı oyuncu değil, ASC yok; bu normal bir durum, hata değil.
</details>

- **Görüşme cümlesi:** "Genel bir Send Gameplay Event notify'ı yazdım; animasyon zamanlamasını GAS'a event olarak taşıyor ve slow-mo'dan etkilenmiyor."

---

### 9.2 Ability vuruşu dinliyor
- **Durum:** ☑ tamam (commit `8bce563`)
- **Amaç:** GA_FocusExecution vuruş event'ini dinler ve her hedef için tam bir kez işler.
- **Önce fikir:** Konser girişinde tek bir kapı görevlisi, her misafirin tek bir bileti var. Bilet bir kez yırtılır, ikinci kez girilemez.
- **Ön koşul:** 9.1.
- **Kararlar:**

| Karar | Öneri | Neden |
|---|---|---|
| Dinleyici sayısı | Bütün ability için TEK WaitGameplayEvent | Hedef başına dinleyici açık kalır, sonraki vuruş iki kez işlenir |
| Hangi hedef vuruldu? | `TWeakObjectPtr<AActor> CurrentTarget` "bilet" | Ability NPC'nin sahibi değil; bilet çift işlemeyi engeller |
| Dinleyici ne zaman başlar | ActivateAbility'de, ProcessNextTarget'tan ÖNCE | İlk hedefin vuruşu kaçmasın |
| OnlyTriggerOnce / OnlyMatchExact | false / true | Sekans boyunca açık; alt tag'ler tetiklemesin |

- **Uygulama:**
  - **A.** `GA_FocusExecution.h`: `TWeakObjectPtr<AActor> CurrentTarget`, `void StartListeningForHits()`, `UFUNCTION() void OnHitEventReceived(FGameplayEventData Payload)`.
  - **B.** `StartListeningForHits`: `UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, Event_Focus_Hit, nullptr, false, true)` → `EventReceived.AddDynamic` → `ReadyForActivation`. ActivateAbility'de BuildTargetQueue'dan sonra, ProcessNextTarget'tan önce.
  - **C.** ProcessNextTarget: teleporttan ÖNCE `CurrentTarget = Target`.
  - **D.** OnHitEventReceived: bilet yoksa Verbose "Hit ignored" + return. Varsa Log "Hit: X", sonra `CurrentTarget.Reset()`.
  - **E.** OnAttackBlendOut başı: bilet hâlâ geçerliyse Warning "Attack ended without hit event, check AnimNotify"; sonra Reset.
  - **F.** EndAbility'de Reset (Super'dan önce).
- **Editör işleri:** yok.
- **Kabul testleri:**

| # | Yap | Gör |
|---|---|---|
| 1 | 3 hedefle Execution | Hedef başına bir "Hit" |
| 2 | Log sırasına bak | Teleport → Hit → Attack finished, her hedefte |
| 3 | Notify'ı montage'dan geçici sil | Her hedefte Warning, sekans yine bitiyor |
| 4 | Notify'ı iki kez ekle | Hedef başına yine tek "Hit", ikincisi Verbose "ignored" |

- **Bir şey ters giderse:**

| Belirti | Muhtemel neden |
|---|---|
| Hiç "Hit" yok | Dinleyici başlamadı (ReadyForActivation unutuldu) veya tag yanlış |
| Callback çağrılmıyor | `UFUNCTION()` eksik (AddDynamic şart koşar) |
| İlk hedefte Hit yok | Dinleyici ProcessNextTarget'tan sonra başlıyor |
| Her vuruşta Warning | Bilet Hit'te Reset edilmiyor ya da BlendOut Hit'ten önce geliyor (notify geç karede) |

- **Commit mesajı:** `feat(ability): listen for hit event during execution`
- **Kendini test et:**
  1. Neden hedef başına dinleyici değil?
  2. Bilet neden weak pointer?

<details><summary>Cevaplar</summary>

1. Vuruşu gelmeyen hedefin dinleyicisi açık kalır ve sonraki hedefin vuruşunu da yakalar; vuruş iki kez işlenir.
2. Ability NPC'nin sahibi değil; NPC yok edilirse pointer otomatik geçersizleşir, dangling pointer olmaz.
</details>

- **Görüşme cümlesi:** "Tek bir hit dinleyicisi ve bir 'bilet' kullanıyorum; her hedef tam bir kez vuruluyor ve geç gelen bir notify yanlış hedefe uygulanmıyor."

---

### 9.3 NPC'ye ASC
- **Durum:** ☑ tamam (commit `eefa071`)
- **Amaç:** NPC'nin GameplayEffect alabilmesi için kendi AbilitySystemComponent'i olması.
- **Önce fikir:** GAS'ta etki göndermek için alıcının bir "posta kutusu" olmalı. ASC, NPC'nin posta kutusu.
- **Ön koşul:** Gün 8.
- **Kararlar:**

| Karar | Öneri | Neden |
|---|---|---|
| Init yeri | BeginPlay, `InitAbilityActorInfo(this, this)` | Controller'ı olmayan NPC'ler de ASC alır |
| AttributeSet | Yok | Can yok; etkisizleşme bir durum (tag) |
| Interface | `IAbilitySystemInterface` | `GetAbilitySystemComponentFromActor` bunu kullanır |

- **Uygulama:**
  - **A.** `NPCCharacter.h`: `#include "AbilitySystemInterface.h"`, sınıfa `public IAbilitySystemInterface`, `UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent`, `virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override`.
  - **B.** Constructor: `CreateDefaultSubobject<UAbilitySystemComponent>("AbilitySystemComponent")`.
  - **C.** BeginPlay: Super → ASC varsa `InitAbilityActorInfo(this, this)`.
  - **D.** Editörü kapat, build (yeni component).
- **Editör işleri:** BP_NPC'yi aç, Components panelinde AbilitySystemComponent'i gör.
- **Kabul testleri:**

| # | Yap | Gör |
|---|---|---|
| 1 | BP_NPC aç | Components'ta AbilitySystemComponent |
| 2 | PIE, `'` ile Gameplay Debugger, NPC'ye bak, GAS kategorisi | NPC'nin ASC'si listeleniyor |
| 3 | Patrol + Gün 8 Execution akışı | Bozulmamış |

- **Bir şey ters giderse:**

| Belirti | Muhtemel neden |
|---|---|
| Component BP'de görünmüyor | Live Coding kullanıldı; editörü kapatıp build et |
| Debugger'da ASC yok | Interface eklenmedi veya GetAbilitySystemComponent null dönüyor |
| BP_NPC'de eski değerler kayboldu | Constructor değişikliği BP'yi yeniden serileştirdi; BP'yi kaydet |

- **Commit mesajı:** `feat(npc): add AbilitySystemComponent to NPC`
- **Kendini test et:**
  1. Neden PossessedBy değil de BeginPlay?
  2. Neden AttributeSet yok?

<details><summary>Cevaplar</summary>

1. Controller'ı olmayan veya geç possess edilen NPC'lerde PossessedBy hiç çağrılmayabilir; BeginPlay her NPC'de çalışır.
2. Etkisizleşme bir sayı değil, bir durum; tag ile modellenir. Gereksiz veri eklemiyoruz.
</details>

- **Görüşme cümlesi:** "NPC'ye kendi ASC'sini verdim ve BeginPlay'de init ettim; controller'dan bağımsız olarak her NPC etki alabiliyor."

---

### 9.4 GE_Neutralize ve uygulama
- **Durum:** ☑ tamam (commit `63499fc`)
- **Amaç:** Vuruş anında hedefe State.Neutralized tag'ini veren bir GameplayEffect uygulamak.
- **Önce fikir:** GE bir reçete: "bu kişiye şu durumu, şu süreyle ver". Doktor (oyuncunun ASC'si) reçeteyi yazar, eczane (NPC'nin ASC'si) uygular.
- **Ön koşul:** 9.2, 9.3.
- **Kararlar:**

| Karar | Öneri | Neden |
|---|---|---|
| Duration Policy | Infinite | Instant GE aktif kalmaz, tag veremez |
| Tag mı GE mi | GE | Context, handle ile kaldırma, immunity, data-driven |
| Spec kaynağı | `MakeOutgoingGameplayEffectSpec` | Ability'nin context'i ve level'ı otomatik gelir |
| Effect atanmamışsa | CanActivateAbility false + Warning | Sessizce yarım çalışmasın |

- **Uygulama:**
  - **A.** `GA_FocusExecution.h`: `UPROPERTY(EditDefaultsOnly) TSubclassOf<UGameplayEffect> NeutralizeEffect`, `void ApplyNeutralizeEffect(AActor* Target)`.
  - **B.** CanActivateAbility: `NeutralizeEffect` null ise Warning + false.
  - **C.** ApplyNeutralizeEffect: `TargetASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Target)` (yoksa Warning + return) → `SourceASC = GetAbilitySystemComponentFromActorInfo()` → `Spec = MakeOutgoingGameplayEffectSpec(NeutralizeEffect, GetAbilityLevel())` → geçersizse Warning → `SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), TargetASC)` → `WasSuccessfullyApplied()` logu.
  - **D.** OnHitEventReceived: bilet yırtıldıktan sonra `ApplyNeutralizeEffect(Target)`.
- **Editör işleri:**
  - Content Browser → Add → Blueprint Class → All Classes: GameplayEffect → `GE_Neutralize`.
  - Details: Duration Policy = Infinite. Components → + → Grant Tags to Target Actor → Add Tags = State.Neutralized.
  - BPGA_FocusExecution → Class Defaults → Neutralize Effect = GE_Neutralize.
- **Kabul testleri:**

| # | Yap | Gör |
|---|---|---|
| 1 | Execution, sonra Gameplay Debugger ile vurulan NPC | State.Neutralized tag'i ve aktif GE_Neutralize |
| 2 | Neutralize Effect'i boşalt, E | Execution başlamıyor, "NeutralizeEffect not set" Warning |
| 3 | Vurulan NPC'ye bak | Yürümeye devam ediyor (bu adımda NORMAL, 9.5'te düzelir) |

- **Bir şey ters giderse:**

| Belirti | Muhtemel neden |
|---|---|
| "has no ASC" | 9.3 eksik veya NPC interface'i yok |
| "Neutralize failed" | GE Instant bırakılmış veya component eklenmemiş |
| Tag var ama GE listede yok | GE Instant, tag başka yerden geliyor |
| E hiç çalışmıyor | CanActivateAbility false: BP child'da effect atanmamış |

- **Commit mesajı:** `feat(ability): apply GE_Neutralize to target on hit`
- **Kendini test et:**
  1. Instant GE neden işe yaramaz?
  2. Neden tag'i doğrudan NPC'ye eklemiyoruz?

<details><summary>Cevaplar</summary>

1. Instant GE uygulanır ve biter, aktif effect listesinde kalmaz; Grant Tags sadece aktif effect'ler için çalışır.
2. GE kimin uyguladığını (context) taşır, handle ile kaldırılabilir, immunity ile engellenebilir ve editörden ayarlanır.
</details>

- **Görüşme cümlesi:** "Etkisizleştirme Infinite bir GameplayEffect; hedefe State.Neutralized tag'ini veriyor ve oyuncunun ASC'sinden spec ile uygulanıyor."

---

### 9.5 NPC'nin tepkisi ve bool borcu
- **Durum:** ☑ tamam (commit `33f6691`)
- **Amaç:** NPC, State.Neutralized gelince kendini kapatır (AI, hareket, collision) ve ragdoll olur. `bIsNeutralized` bool'u silinir.
- **Önce fikir:** NPC kendi kapısındaki zile (tag event) cevap verir. Kimse içeri girip "ölü numarası yap" demez; zil çalınca kendisi yapar.
- **Ön koşul:** 9.4.
- **Kararlar:**

| Karar | Öneri | Neden |
|---|---|---|
| Durum nerede | Tag (ASC), bool silinir | Tek doğruluk kaynağı |
| Bool'u nasıl sileriz | Sil, derle, hataları tek tek düzelt | Derleyici dedektif: kullanılan her yeri gösterir |
| `bIsTargetingDisabled` | protected, EditAnywhere, BlueprintReadOnly | Tasarımcı ayarlar, kod dışarıdan bozamaz |
| Tepki sırası | AI → hareket → capsule → ragdoll | Önce beyni durdur, sonra fiziği aç |
| Tag kalkarsa | Warning, revival yok | Kapsam dışı ama sessiz kalmasın |

- **Uygulama:**
  - **A.** Build.cs: AIModule'ün varlığını kontrol et (şablondan gelmiş olmalı).
  - **B.** `NPCCharacter.h`: `bIsNeutralized` SİL. `bIsTargetingDisabled` → protected, `EditAnywhere, BlueprintReadOnly`. `UFUNCTION(BlueprintPure) bool IsNeutralized() const`. Private: `FDelegateHandle NeutralizedTagHandle`, `OnNeutralizedTagChanged(const FGameplayTag, int32)`, `HandleNeutralized()`. `EndPlay` override.
  - **C.** Derle; bool'un kullanıldığı her yeri `IsNeutralized()` ile değiştir.
  - **D.** `IsNeutralized`: ASC var ve `HasMatchingGameplayTag(State_Neutralized)`.
  - **E.** BeginPlay (init'ten sonra): `RegisterGameplayTagEvent(State_Neutralized, NewOrRemoved).AddUObject(...)` → handle sakla → ilk senkron (`IsNeutralized()` ise HandleNeutralized).
  - **F.** EndPlay: `UnregisterGameplayTagEvent(handle, tag, NewOrRemoved)`, handle Reset, Super EN SON.
  - **G.** OnNeutralizedTagChanged: `NewCount > 0` → HandleNeutralized; değilse Warning "revival not supported".
  - **H.** HandleNeutralized, sırayla: (1) `Cast<AAIController>(GetController())` → `StopMovement()` + `GetBrainComponent()->StopLogic("Neutralized")`; (2) `GetCharacterMovement()` → `StopMovementImmediately()` + `DisableMovement()`; (3) Capsule `SetCollisionEnabled(NoCollision)`; (4) Mesh `SetCollisionProfileName("Ragdoll")` + `SetSimulatePhysics(true)`.
  - **I.** `IsTargetable_Implementation`: `!IsNeutralized() && !bIsTargetingDisabled`.
  - **J.** Editörü kapat, build (header + UPROPERTY değişikliği).
- **Editör işleri:** BP_NPC → Mesh → Details → Physics Asset atanmış mı kontrol et. BP'de `bIsNeutralized` kullanan node varsa derleme hatası verir; o node'u `Is Neutralized` ile değiştir.
- **Kabul testleri:**

| # | Yap | Gör |
|---|---|---|
| 1 | Execution | Vuruş anında ragdoll; Execution boyunca ağır çekimde |
| 2 | Sekans bitince bekle | Ceset devriye yapmıyor, kalkmıyor |
| 3 | Cesedin üstünden yürü | İçinden geçilebiliyor |
| 4 | Yeni Focus, cesede nişan al + LMB | Seçilemiyor |
| 5 | PIE'de F8, NPC seç | Is Targeting Disabled hâlâ düzenlenebiliyor |

- **Bir şey ters giderse:**

| Belirti | Muhtemel neden |
|---|---|
| Ragdoll yok, NPC donuyor | Physics Asset yok veya profil adı yanlış |
| NPC yere gömülüyor / düşüyor | Capsule kapandı ama mesh fiziği açılmadı (sıra) |
| NPC yürümeye devam ediyor | BrainComponent durdurulmadı veya tag event kaydı yok |
| PIE bitince crash/uyarı | EndPlay'de unregister yok |
| Ceset hâlâ seçiliyor | IsTargetable hâlâ eski bool'a bakıyor |

- **Commit mesajı:** `feat(npc): react to State.Neutralized with ragdoll, replace bool with tag`
- **DEBT notu:** tag abonelik kalıbı 3. kez tekrar etti (TimeDilation, Targeting, NPC) → 13.1.
- **Kendini test et:**
  1. Neden ilk senkron gerekiyor?
  2. EndPlay'de Super neden en sonda?

<details><summary>Cevaplar</summary>

1. Tag, abonelikten önce eklenmiş olabilir; event bir daha gelmez. Mevcut durumu bir kez elle okumazsak tepki kaçar.
2. Önce kendi temizliğimizi (unregister) yaparız, sonra parent'ın kapanmasına izin veririz; parent kapandıktan sonra ASC'ye erişmek güvenli değil.
</details>

- **Görüşme cümlesi:** "NPC'yi doğrudan çağırmıyorum; NPC State.Neutralized tag'ine abone ve gelince kendi AI'sını, hareketini, collision'ını kapatıp ragdoll oluyor."

---

### 9.6 Ortak hedeflenebilirlik yardımcısı
- **Durum:** ☑ tamam (commit `6a9f6ce`)
- **Amaç:** "Bu actor hedeflenebilir mi?" kuralını tek bir yere toplamak.
- **Önce fikir:** Bir kuralın iki kopyası, iki saatin aynı saati göstermesini beklemek gibi. Birini ayarlarsın, öbürü geri kalır.
- **Ön koşul:** 9.5.
- **Kararlar:**

| Karar | Öneri | Neden |
|---|---|---|
| Yer | `static bool ITargetable::IsActorTargetable(...)` | Interface'in kuralı interface'te |
| `TargetingComponent::IsValidTarget` | Silinmez, yardımcıyı çağırır | Component'e özel kurallar için genişleme noktası |
| `Execute_IsTargetable` kullanımı | Sadece yardımcının içinde | Grep ile tek sonuç |
| Parametre tipi | `const AActor*` (plan) veya `AActor*` | `Execute_` non-const `UObject*` ister; `const AActor*` seçilirse içeride `const_cast` gerekir. Uygulamada kararlaştır |

- **Uygulama:**
  - **A.** `Targetable.h`: `static bool IsActorTargetable(<param>)`. `Targetable.cpp`: `IsValid` → `Implements<UTargetable>()` → `Execute_IsTargetable`.
  - **B.** `TargetingComponent::IsValidTarget` → `return ITargetable::IsActorTargetable(Actor);`
  - **C.** GA `ProcessNextTarget`'taki elle yazılmış kontrol → yardımcı.
  - **D.** Grep: `Execute_IsTargetable` sadece Targetable.cpp'de.
- **Editör işleri:** yok.
- **Kabul testleri (regresyon):**

| # | Yap | Gör |
|---|---|---|
| 1 | Focus, NPC'ye nişan | Aim marker çıkıyor |
| 2 | LMB ile seç/bırak | Sayaç değişiyor |
| 3 | Seçili NPC menzilden çıksın | Prune ediliyor |
| 4 | Sekans sırasında bir hedefi Disabled yap | Atlanıyor |
| 5 | Cesede nişan | Seçilemiyor |

- **Bir şey ters giderse:**

| Belirti | Muhtemel neden |
|---|---|
| Derleme hatası "cannot convert const" | Parametre const, Execute_ non-const ister |
| Hiçbir şey seçilmiyor | Yardımcı ters mantık (`!`) veya Implements kontrolü yanlış sınıfla (`UTargetable` olmalı) |

- **Commit mesajı:** `refactor(targeting): single shared targetability helper`
- **Kendini test et:**
  1. `Implements<UTargetable>()` neden `U` ile, `Execute_` neden `I` ile?
  2. IsValidTarget neden silinmedi?

<details><summary>Cevaplar</summary>

1. `UTargetable` reflection tarafındaki UInterface sınıfı (BP'de uygulananları da bilir); `ITargetable` C++ tarafı, `Execute_` BP ve C++ uygulamasını birlikte çağırır.
2. Component'e özel kurallar (örneğin takım filtresi) eklenecekse yeri orası; ortak kural yine yardımcıdan gelir.
</details>

- **Görüşme cümlesi:** "Hedeflenebilirlik kuralı tek bir static fonksiyonda; aim, seçim, prune ve execution kuyruğu aynı kuralı kullanıyor."
