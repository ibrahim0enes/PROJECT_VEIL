# PROJECT VEIL: Kararlar (ADR)

Format: Karar / Neden / Reddedilenler. Durum belirtilmemişse "Kabul". "Planlandı" = karar verildi, kod henüz yok.

---

## ADR-001: Tag her durumun tek doğruluk kaynağı
- **Karar:** Focus, Executing, Neutralized ASC tag'i olarak tutulur. Kilitler (hareket, bakış, kamera kontrolü, time dilation) tag event'lerine tepki verir.
- **Neden:** Ability'ler ve component'ler birbirini tanımadan koordine olur. Durum tek yerde.
- **Reddedilenler:** Elle aç/kapa bool'lar, `SetIgnoreMoveInput`, ability'lerin birbirini koordine etmesi.

## ADR-002: Oyuncu ASC'si Pawn'da, init PossessedBy'da
- **Karar:** ASC karakterde. `InitAbilityActorInfo(this,this)` PossessedBy'da, Super'dan sonra. Startup ability grant: authority + `bStartupAbilitiesGranted` guard.
- **Neden:** Tek oyunculu; PlayerState gereksiz karmaşa. Guard repossess'te çift grant'i önler.
- **Reddedilenler:** ASC'nin PlayerState'te olması (multiplayer kapsam dışı).

## ADR-003: Input → gameplay event
- **Karar:** LMB ve E, `SendGameplayEventToSelf` ile Event.Focus.Mark / Event.Focus.Execute gönderir. Execution, GameplayEvent trigger'ı ile açılır.
- **Neden:** Karakter ability'leri tanımaz; koşulları ability kendisi kontrol eder.
- **Reddedilenler:** Lyra input-tag binding.

## ADR-004: Time dilation ayrı component'te, tag-driven
- **Karar:** `UTimeDilationComponent` global zamanın tek sahibi. SlowingTags (Focus, Executing) → global yavaş; CompensateOwnerTags (Executing) → oyuncu `1 / actual`.
- **Neden:** Ability'ler zamana dokunmaz. Gerçek değer geri okunur (engine clamp'i telafiyi bozmasın).
- **Reddedilenler:** Time dilation'ın GA içinde olması.

## ADR-005: Execution akışında timer ve WaitDelay yasak
- **Karar:** İlerleme montage BlendOut, AnimNotify ve gameplay event'leriyle olur.
- **Neden:** Timer ve WaitDelay global dilation ile yavaşlar (0.05 sn → yaklaşık 0.5 sn gerçek, ölçüldü). Animasyon oyuncu telafisiyle normal hızda.
- **Reddedilenler:** WaitDelay ile sıralama.

## ADR-006: Seçim aim + click, max 5, 1500 cm
- **Karar:** Nişangah altındaki geçerli hedef LMB ile toggle. Her tick geçersiz veya menzil dışı olanlar budanır. Tick sadece State.Focus varken.
- **Neden:** AC Mirage hissine yakın, basit.
- **Reddedilenler:** NPC başına Widget Component (HUD'da pool'lu marker).

## ADR-007: Kuyruk başlangıç noktasına göre sıralanır
- **Karar:** E anındaki oyuncu konumuna göre DistSquared ile bir kez. Kuyruk `TWeakObjectPtr`.
- **Neden:** Öngörülebilir. Ability NPC'lerin sahibi değil.
- **Reddedilenler (açık Lead sorusu):** Her adımda en yakına göre (greedy).

## ADR-008: Vuruş anı AnimNotify ile, genel notify sınıfı (Uygulandı, 9.1)
- **Karar:** `UAnimNotify_SendGameplayEvent`, EventTag parametreli. ASC yoksa sessizce çıkar.
- **Neden:** Notify animasyona bağlı, animasyon telafili; timer değil. Tek sınıf her animasyon olayında kullanılır.
- **Reddedilenler:** Hazır `SendGameplayEventToActor` (ASC bulamayınca Error basar, montage önizlemesinde log kirlenir); olaya özel notify sınıfı.

## ADR-009: Tek hit dinleyicisi ve "bilet" (Uygulandı, 9.2)
- **Karar:** Tüm sekans için tek `WaitGameplayEvent(Event.Focus.Hit)`. `CurrentTarget` teleporttan önce set edilir, vuruşta yırtılır.
- **Neden:** Hedef başına dinleyici açılırsa vuruşu gelmeyen hedefin dinleyicisi açık kalır, sonraki vuruş iki kez işlenir.
- **Reddedilenler:** Hedef başına WaitGameplayEvent; OnCompleted'a bağlanmak.

## ADR-010: NPC'de ASC, init BeginPlay'de, AttributeSet yok (Uygulandı, 9.3)
- **Karar:** NPC kendi ASC'sini taşır, `InitAbilityActorInfo(this,this)` BeginPlay'de.
- **Neden:** Controller'ı olmayan NPC de ASC alır. Etkisizleşme bir durum, sayı değil.
- **Reddedilenler:** Health attribute'u.

## ADR-011: Etkisizleştirme bir Infinite GameplayEffect (Uygulandı, 9.4)
- **Karar:** GE_Neutralize: Infinite, Grant Tags to Target Actor = State.Neutralized. Kaynak ASC'den spec ile hedefe uygulanır.
- **Neden:** Instant GE aktif kalmaz, tag veremez. GE; context, handle ile kaldırma, immunity ve data-driven ayar sağlar.
- **Reddedilenler:** Hedefe doğrudan loose tag eklemek; NPC'de fonksiyon çağırmak.

## ADR-012: Etkisizlik tag'den okunur, bool silinir (Uygulandı, 9.5)
- **Karar:** `bIsNeutralized` silinir; `IsNeutralized()` State.Neutralized'a bakar. `bIsTargetingDisabled` protected, EditAnywhere, BlueprintReadOnly.
- **Neden:** Tek doğruluk kaynağı (ADR-001). Public BlueprintReadWrite bool her yerden bozulabilir.
- **Reddedilenler:** Bool ve tag'i birlikte tutmak.

## ADR-013: Hedeflenebilirliğin tek kaynağı (Uygulandı, 9.6)
- **Karar:** `static ITargetable::IsActorTargetable`: IsValid → Implements → Execute_IsTargetable. `TargetingComponent::IsValidTarget` silinmez, yardımcıyı çağırır (genişleme noktası).
- **Neden:** Kural tek yerde; Gün 8'de aynı kontrol iki kez yazılı.
- **Not:** Parametre `AActor*` (const değil), çünkü `Execute_IsTargetable` non-const `UObject*` ister. `const_cast` reddedildi.

## ADR-014: Kamera "kameraman" gibi bağımsız (Kısmen uygulandı, 10.2)
- **Karar:** `UExecutionCameraComponent : UCameraComponent`, absolute transform, State.Executing ile FollowCamera'dan devralır. Devirde transform ve FOV kopyalanır, önce kendisi Activate olur. FollowCamera'yı `SetGameplayCamera` ile açıkça alır.
- **Neden:** Spring arm'ın collision ve lag'inden bağımsız, tamamen kontrol edilebilir. Görünmez devir. "Owner'daki kamerayı bul" araması kendini bulabilir.
- **Reddedilenler:** SetViewTargetWithBlend (PlayerCameraManager telafili değil); spring arm camera lag ile geçiş (süre/easing kontrolü yok, collision zıplatır); Level Sequence.

## ADR-015: Kamera baştan travel, hard cut sadece yedek (Planlandı, 10.3 ve 10.6)
- **Karar:** Her hedefe `FApp::GetDeltaTime()` ile gerçek zamanlı, InterpEaseInOut, konum Lerp, açı FQuat::Slerp travel. Süre 0 veya yol engelliyse hard cut.
- **Neden:** Lead için kamera geçişleri en önemli kısım. Gerçek zaman: slow-mo kamerayı yavaşlatmasın. Slerp: Rotator Lerp 179/-179'da ters tur atar.
- **Reddedilenler:** Control rotation ile hard cut (eski denemede yapıldı; kodda kalıntı olarak duruyor, 10.3-A0'da silinir).

## ADR-016: Önce kadraj, sonra aksiyon (Planlandı, 10.4)
- **Karar:** Kamera travel bitince önce tick'i kapatır, sonra Event.Camera.Arrived gönderir. GA `bAwaitingCamera` biletiyle bekler. `FrameShot` bool döner: false ise GA beklemez.
- **Neden:** Vuruş her zaman kadrajda. Süre 0'da haber gelmez; GA beklerse sonsuza takılır. Önce tick kapatılır, çünkü haberi alan GA aynı çağrıda yeni travel başlatabilir.
- **Reddedilenler:** Sabit gecikme (timer yasağı); kameranın GA'yı doğrudan çağırması. **Alternatif:** özel AbilityTask (WaitCameraTravel): daha genel, daha çok kod; şimdilik seçilmedi.

## ADR-017: Aday açılar, iki kanallı değerlendirme (Planlandı, 10.5)
- **Karar:** Sıralı `ShotCandidates`. Sığma: ECC_Camera sphere sweep (level kamera ayarlarına saygı). Görüş: object type trace (WorldStatic, WorldDynamic, Pawn, Targetable). İlk geçen kazanır, yoksa en yüksek puan.
- **Neden:** Kamera duvara gömülmez, hedefler görünür. Cesetler (PhysicsBody) görüşü engellemez.
- **Reddedilenler:** Tek sabit açı.

## ADR-018: Dönüş travel'ı canlı hedefe (Planlandı, 10.6)
- **Karar:** State.Executing kalkınca BeginReturn: control rotation kameranın yaw'ına eşitlenir, hedef her tick canlı FollowCamera transform'u, ReturnDuration 0.4, varınca ReleaseControl. EndPlay her durumda anında bırakır.
- **Neden:** Oyuncuya yumuşak dönüş; yaw eşitleme dönüş yolunu kısaltır.
- **Reddedilenler:** Anında el değiştirme (sıçrama).

## ADR-020: Gün 9 yeniden yapılmıyor (Kabul, 17 Aralık)
- **Karar:** Kod sıfırlanmaz. Eski denemenin 9.1 ile 9.6 commit'leri yeni planın Gün 9'u olarak kabul edilir; eski 9.7 (bakış kilidi) 10.1, eski 9.7a (kamera iskeleti) 10.2 sayılır. Planda olmayan control rotation hard cut'ı 10.3-A0'da silinir.
- **Neden:** Mevcut kod yeni planın Gün 9 adımlarıyla birebir örtüşüyor (tek fark 9.6 parametresinin const olmaması). Gün 8 sonu temiz bir commit'te (`c9a51e6`) dursa da, sıfırlamak en az yarım gün harcatır ve sonuç aynı kod olur. Asset'ler (notify, GE_Neutralize, Physics Asset) de zaten doğru durumda.
- **Reddedilenler:** Gün 8'e sıfırlayıp yeniden yazmak (zaman maliyeti, aynı sonuç; asset'leri ve haritadaki bir actor'ü kaybettirir). Öğrenme kazancı, her adımın "Kendini test et" soruları ve gün sonu defter notuyla sağlanır.

## ADR-022: Görsel iyileştirme için Fab assetleri, repoya girmez (Kabul, 19 Aralık)
- **Karar:** "One Handed Sword Animation V1" paketinden in-place bir saldırı ve yerel MedievalSword klasöründen tek kılıç kullanılır. Fab içeriği ve türetilen klipler yerel kalır.
- **Neden:** İnandırıcı bir vuruş için mevcut oyuncu mesh'i korunur. Kaynak iskelet `SK_Mannequin_Sword`, hedef `SK_Mannequin` olduğu için retarget gerekir. Montage ve notify mevcut C++ akışına uyar.
- **Reddedilenler:** "Assassin" karakteri (Dary Palasky): UE4 iskeleti, retarget kurulumu yarım ile bir gün, kumaş fiziği teleportta titreyebilir; freeze'e 2 gün var. Root motion sürümleri: teleport ile çakışır. Assetleri repoya koymak: lisans ihlali.
- **Sonuç:** `Content/ThirdParty/`, `Content/OneHandSwordV1/`, `Content/MedievalSword/` ve `Content/Animations/AS_OneHandedSwordAnimV1_*.uasset` Git dışında. Bunlara referans veren iki Blueprint hâlâ Git'te izleniyor. Temiz clone için README'de kurulum ve yerel ayarlar açıklanmalı.

## ADR-023 Kılıç vuruşu ve mesafesi (Kabul, 19 Aralık)
- **Karar:** Quinn, `HandGrip_R` üzerinde sürekli görünen `SM_Sword_08` taşır. `AM_FocusSwordAttack` içindeki `Attack4_IP` 1.0 hızda oynar. 10. karede tek `Event.Focus.Hit` gönderilir. Attack Distance 150 cm.
- **Neden:** Kısa in-place klip teleport konumunu korur. 165 cm denemesinde uzaklaşan NPC ile kılıç arasında boşluk görüldü. 150 cm'de üç hedefli PIE testinde görsel temas iyileşti. Hareketli hedefler için her açıdan temas garantisi yok.
- **Reddedilenler:** İkinci bir socket açmak, fiziksel overlap ile ikinci bir vuruş kaynağı yaratmak ve eski montage'ın üzerine yazmak.
- **Sonuç:** C++ değişmedi. `AM_FocusAttack` elle geri dönüş için korundu. [Kurulum, test ve geri dönüş](plan/gun-10-execution-kamerasi.md#1041-kılıç-ve-saldırı-animasyonu)

## ADR-024 NPC hasar animasyonundan ragdoll'a geçiş (Kabul, 19 Aralık)
- **Karar:** Vuruş anında `State.Neutralized` gelir. AI, hareket ve capsule kapanır. NPC kendi `HitReactionMontage` animasyonunu oynatır. Blend out başlarken fizik devreye girer. Animasyon kesilirse aynı geçiş yapılır. Atama veya oynatma yoksa doğrudan ragdoll başlar.
- **Neden:** Oyuncu vuruşla birlikte hedefi elemiş olur. NPC'nin tepkisi, kamera ve oyuncunun saldırı kuyruğundan bağımsızdır. Blend out anında fizik başlayınca NPC ayağa dönmeden son pozu fiziğe aktarır.
- **Zaman:** Sadece hasar montage'ının hızı, vuruş anındaki global time dilation değerinin tersiyle çarpılır. NPC fiziği dünya zamanında kalır. Global hız animasyon sırasında değişirse kalan bölümün gerçek süresi değişebilir.
- **Reddedilenler:** Timer, WaitDelay, yeni bir neutralized bool'u ve oyuncunun NPC animasyonunu beklemesi.

## ADR-021: Yeni takvim, Gün 11 ve Gün 12 kesildi (Kabul, 19 Aralık)
- **Karar:** 19 Ara 10.3 + 10.4, 20 Ara 10.5 + 10.6 + 10.7, 21 Ara Gün 13 (edge case, packaging, freeze), 22 README, 23 prova. Gün 11 (kamera cilası) ve Gün 12 (güvenli teleport) yapılmıyor.
- **Neden:** Gün 10 planlanandan 1 gün uzun sürdü (rehber moduna geçiş: kodu kullanıcı yazıyor, öğrenme öncelikli). Lead için en önemli kısım kamera; MUST ve SHOULD kamera adımları korunmalı.
- **Reddedilenler:** Gün 12'yi korumak için 10.5 veya 10.6'yı kesmek (kamera kalitesi Lead'in önceliği). Packaging testini atlamak (demo exe ile yapılabilmeli).
- **Sonuç:** Teleport noktasının duvar veya NPC içine düşme riski bilinen sınır olarak README'ye ve mülakat cevabına girer (çözüm fikri: NavMesh projeksiyonu + capsule overlap).

## ADR-019: Kapsam dışı
- Motion Warping, görsel FX, Level Sequence, BT patrol'un C++'a taşınması, multiplayer.
