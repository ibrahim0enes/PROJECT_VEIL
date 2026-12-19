# PROJECT VEIL: Yol Haritası (baştan sona)

Tek sayfada bütün plan ve şu anki konum. Ayrıntılı adım tarifleri `docs/plan/` altında, günlük checklist [STATUS.md](STATUS.md)'de.

19 Aralık. Son commit `8321093`. 10.4 ile 10.4.3 için yerel değişiklikler var.

---

## 📍 ŞU AN BURADAYIZ

```
Gün 1-8  ████████████  ☑ bitti
Gün 9    ████████████  ☑ bitti (sıfırlanmadı, ADR-020)
Gün 10   █████░░░░░░░  ◐ 10.1 ☑ · 10.2 ☑ · 10.3 ☑ · 10.4 ile 10.4.3 ◐ · 10.5-10.7 ☐
Gün 11   ✗ kesildi (ADR-021)
Gün 12   ✗ kesildi (ADR-021)
Gün 13   ░░░░░░░░░░░░  ☐
21-24 Ara ░░░░░░░░░░░  ☐
```

**10.3 ☑** Travel motoru ve GA bağlantısı (`9057130`, `ffd31d5`, `3dfd299`, `8321093`)

**10.4 Kamera varınca saldırı (rehber modu)**
- ☑ B: kamera varınca önce tick kapat, sonra `Event.Camera.Arrived` gönder
- ☑ C: montage kodu `PlayAttack()` içine taşındı
- ☑ D ile G: GA dinleyici + `bAwaitingCamera` bileti
- ☑ Ek: `ArrivalHold` (0.15 sn gerçek zaman): kamera vardıktan sonra kısa bekler, sonra haber verir (okunabilirlik)
- ☑ Üç hedefte kamera varışı saldırıdan önce doğrulandı.
- ☑ Win64 Development Editor build geçti.
- ☐ Kalan kabul testleri (süre 0, kamerasız akış).

**10.4.1 Kılıç ve saldırı animasyonu**
- ☑ Quinn için `Attack4_IP` retarget edildi. `SM_Sword_08` sağ elde. `AM_FocusSwordAttack` 150 cm ve 1.0 hızla üç hedefli PIE testini geçti.
- ☐ **Şimdi** Q, sol tık ve E ile hareketli hedefte teması ve bitişi kontrol et. [Uygulama ve geri dönüş](plan/gun-10-execution-kamerasi.md#1041-kılıç-ve-saldırı-animasyonu)

**10.4.2 [NPC hasar animasyonu ve ragdoll](plan/gun-10-execution-kamerasi.md#1042-npc-hit-reaction)**
- ☑ NPC vuruşta seçime kapanır. Hasar animasyonunun blend out aşamasında ragdoll başlar.
- ☐ Manuel kabul için tek hedef ve üç hedefte kısa tepkiyi gözle.
- Fab assetleri Git dışında. Üç Blueprint'i paylaşmadan önce [D9](STATUS.md#debt) kontrol edilmeli.

**10.4.3 [Havada Focus](plan/gun-10-execution-kamerasi.md#1043-havada-focus)**
- ☑ `Content/ThirdPerson/Lvl_FocusTest` içinde 8 m atlayış, 5 sabit hedef, 2 devriye ve dönüş rampası test edildi.
- ☐ W + Space ile atla, W'yi bırak, Q ile Focus aç, sol tıkla hedefleri seç ve havadayken E'ye bas.

**Takvim (ADR-021):** 19 Ara 10.3 + 10.4 · 20 Ara 10.5-10.7 · 21 Ara Gün 13 + freeze · 22 README · 23 prova. Gün 11 ve 12 kesildi.

Commit durumunu [STATUS.md](STATUS.md) üzerinden takip et.

---

## 1. Hedef

Lead, Assassin's Creed Mirage tarzı bir **Focus** mekaniği istiyor, **GAS** ile:

```
Q → zaman yavaşlar → oyuncu NPC'leri işaretler → E → hedefler yakından uzağa sıralanır →
her hedef: ışınlan → kamera yeni açıya ilerler → saldırı → vuruş anında NPC etkisiz (ragdoll)
→ bitince her şey normale döner
```

- **Kamera geçişleri Lead için en önemli kısım.** Görsel FX beklenmiyor.
- Devriye atan NPC'ler (BP + Behavior Tree) hazır.
- Tek oyunculu. Mülakat **24 Aralık**. Geliştirici yazılan her satırı açıklayabilmeli.

## 2. Temel kurallar (kısa)

- Durumların tek doğruluk kaynağı **GAS tag'leri**. Kilitler (hareket, bakış, kamera, zaman) tag event'lerine tepki verir.
- Execution akışında **timer ve WaitDelay yasak** (global time dilation onları yavaşlatır). İlerleme animasyon notify'ı ve gameplay event'leriyle.
- Kamera **gerçek zamanlı** (`FApp::GetDeltaTime()`); engine camera blend'leri kullanılmaz (PlayerCameraManager slow-mo'dan etkilenir).
- Header veya yeni component değişikliğinde Live Coding yok; editör kapalıyken build.
- `.uasset` dosyalarına elle dokunulmaz; editör talimatı verilir.

## 3. Takvim

| Tarih | Gün | Tema | Durum |
|---|---|---|---|
| 9 ile 16 Ara | 1 ile 8 | Temel sistemler | ☑ |
| 17 Ara sabah | 9 | Etkisizleştirme | ☑ |
| 17 ile 18 Ara | 10 | 10.1, 10.2, 10.3'ün yarısı | ☑ |
| **19 Ara** | **10** | **10.3 + 10.4: MVP akışı kamerayla çalışır** | **◐** |
| 20 Ara | 10 | 10.5 + 10.6 + 10.7 (MVP videosu, tag `v0.1-mvp`) | ☐ |
| 21 Ara | 13 | Edge case, packaging, FEATURE FREEZE | ☐ |
| KESİLDİ | 11, 12 | Kamera cilası, güvenli teleport (ADR-021) | ✗ |
| 22 Ara | | README + video | ☐ |
| 23 Ara | | Prova | ☐ |
| 24 Ara | | **Mülakat** | |

**Kesme önceliği (zaman yetmezse):**
- MUST: Gün 9, 10.1 ile 10.4, 10.7.
- SHOULD: 10.5, 10.6, 13.5 (packaging).
- COULD: Gün 12, 13.1, 13.2.
- İLK KESİLECEK: Gün 11.

**Bir adım ne zaman ☑ olur:** build temiz, kabul testleri geçti, STATUS güncel, commit atıldı, kullanıcı kodu açıklayabiliyor.

---

## 4. Bütün adımlar

Anahtar: ☑ tamam · ◐ yarım · ☐ yapılmadı

### Gün 1 ile 8: Temel sistemler ☑
Ayrıntı: [plan/00-tamamlananlar.md](plan/00-tamamlananlar.md)

| Gün | Ne yapıldı | Durum |
|---|---|---|
| 1-3 | BP/BT patrol, `ITargetable`, `ANPCCharacter`, `ECC_Targetable` kanalı, `UTargetingComponent` (aim trace, menzil) | ☑ |
| 4 | GAS kurulumu: ASC oyuncu Pawn'ında, native tag'ler, `UGA_Focus`, startup ability grant, Q toggle | ☑ |
| 5 | `UTimeDilationComponent`: Focus ve Executing'de dünya yavaş, Executing'de oyuncu telafili | ☑ |
| 6 | Seçim: nişan + LMB (`Event.Focus.Mark`), max 5, her tick prune, Targeting sadece Focus'ta tick | ☑ |
| 7 | `UFocusHUDWidget`: sayaç, aim marker, pool'lu seçim marker'ları | ☑ |
| 8 | `UGA_FocusExecution` v1: E trigger, kuyruk (yakından uzağa), teleport, saldırı montage'ı, `MovementBlockedTags` ile hareket kilidi | ☑ |

### Gün 9: Etkisizleştirme ☑
**Gün sonu hedefi:** vuruş anında NPC etkisiz (AI durur, ragdoll, seçilemez).
Ayrıntı: [plan/gun-09-etkisizlestirme.md](plan/gun-09-etkisizlestirme.md)

| ID | Adım | Özü | Durum | Commit |
|---|---|---|---|---|
| 9.1 | Vuruş anı: Anim Notify → Gameplay Event | Genel `UAnimNotify_SendGameplayEvent`; AM_FocusAttack'ın vuruş karesinde `Event.Focus.Hit` gönderir. ASC yoksa sessiz çıkar | ☑ | 84fe596 |
| 9.2 | Ability vuruşu dinliyor | Tek `WaitGameplayEvent`; `CurrentTarget` "bileti" her hedefin tam bir kez vurulmasını sağlar | ☑ | 8bce563 |
| 9.3 | NPC'ye ASC | `IAbilitySystemInterface` + ASC, init BeginPlay'de; AttributeSet yok | ☑ | eefa071 |
| 9.4 | GE_Neutralize | Infinite GE, hedefe `State.Neutralized` verir; vuruşta oyuncunun ASC'sinden uygulanır | ☑ | 63499fc |
| 9.5 | NPC'nin tepkisi | Tag event → AI dur, hareket kapat, capsule kapat, ragdoll. `bIsNeutralized` silindi, tag okunuyor | ☑ | 33f6691 |
| 9.6 | Ortak hedeflenebilirlik | `ITargetable::IsActorTargetable` tek kural; Targeting ve GA bunu kullanıyor | ☑ | 6a9f6ce |
| | Gün 9 defter notu | `docs/notes/gun-09.md` | ☐ | |

### Gün 10: Execution kamerası ve MVP ◐ ◀── BURADASIN (10.4)
**Gün sonu hedefi:** Lead'in tarif ettiği akışın tamamı sinematik kamerayla çalışır.
**Kamera ilkesi:** kamera karakterden bağımsız bir "kameraman". Karakter ışınlanır, kamera ilerleyerek yeni açıya gider. **Önce kadraj, sonra aksiyon.**
Ayrıntı: [plan/gun-10-execution-kamerasi.md](plan/gun-10-execution-kamerasi.md)

| ID | Adım | Özü | Durum |
|---|---|---|---|
| 10.1 | Bakış kilidi | `LookBlockedTags` (State.Executing), ortak `HasAnyOwnedTag`, DoLook başında kontrol | ☑ (65465fd, 1896c15) |
| 10.2 | Execution kamerası iskeleti | `UExecutionCameraComponent`: absolute transform, State.Executing gelince FollowCamera'dan görünmez devir (transform + FOV kopyala, önce kendini aç), kalkınca geri bırak | ☑ (dad0d85, 546692d + commit bekleyen) |
| 10.3 | Travel motoru + GA bağlantısı | **A0: eski hard cut kalıntısını sil.** `StartTravel` (süre 0 → anında, false), `TickComponent` (gerçek zaman, InterpEaseInOut, Lerp + FQuat Slerp), `FrameShot(Subject, Target)`. GA teleporttan sonra FrameShot çağırır. Ayarlar: YawOffset 35, Pitch -15, Distance 350, FocusHeight 50, Duration 0.35, Ease 2 | ☑ |
| 10.4 | Kamera varınca saldırı | GA, süreli geçişte `Event.Camera.Arrived` ile `PlayAttack()` çağırır. | ◐ |
| 10.4.1 | Kılıç ve saldırı animasyonu | `Attack4_IP` + `SM_Sword_08` | ◐ |
| 10.4.2 | NPC hasar tepkisi | `Attack4_React_IP` → `AM_NPC_HitReaction` → ragdoll | ◐ |
| 10.4.3 | Havada Focus | `Lvl_FocusTest` içinde havada seçip Execution başlat | ◐ |
| 10.5 | Aday açılar | `FExecutionShot` listesi (5 aday). Sığma: ECC_Camera sphere sweep (oran ≥ 0.6). Görüş: object trace ile iki karakter de görünür mü. İlk geçen kazanır, yoksa en yüksek puan | ☐ |
| 10.6 | Dönüş + hard cut yedeği | Executing kalkınca canlı FollowCamera'ya 0.4 sn travel, control rotation kamera yaw'ına eşitlenir. Yol engelliyse süre 0 (hard cut). Dönüşte tekrar E gelirse dönüş iptal | ☐ |
| 10.7 | MVP testi ve video | 13 satırlık uçtan uca test, 30 ile 60 sn kayıt, tag `v0.1-mvp` | ☐ |
| | Gün 10 defter notu | `docs/notes/gun-10.md` | ☐ |

### Gün 11: Kamera cilası ☐ (COULD, ilk kesilecek; 21 Ara buffer'ında)
Ayrıntı: [plan/gun-11-kamera-cilasi.md](plan/gun-11-kamera-cilasi.md)

| ID | Adım | Özü | Durum |
|---|---|---|---|
| 11.1 | Yön tutarlılığı (180° kuralı) | Ardışık çekimlerde kamera aynı tarafta kalmayı tercih eder | ☐ |
| 11.2 | Focus giriş/çıkış kamerası | Hafif, gerçek zamanlı FOV daralması (Lead'in cevabına bağlı) | ☐ |
| 11.3 | Ayar turu | Süreler, açılar, AttackDistance, play rate; değerler DECISIONS'a | ☐ |

### Gün 12: Güvenli teleport noktası ☐ (COULD)
Ayrıntı: [plan/gun-12-guvenli-teleport.md](plan/gun-12-guvenli-teleport.md)

| ID | Adım | Özü | Durum |
|---|---|---|---|
| 12.1 | FindSafeAttackLocation | 6 aday yön → NavMesh projeksiyonu → capsule overlap testi. İlk temiz nokta; yoksa hedef atlanır. Build.cs: NavigationSystem | ☐ |
| 12.2 | Teleport bu noktayı kullanır | Nokta yoksa ProcessNextTarget hedefi atlar | ☐ |

### Gün 13: Edge case, refactor, freeze ☐
Ayrıntı: [plan/gun-13-edge-case-ve-freeze.md](plan/gun-13-edge-case-ve-freeze.md)

| ID | Adım | Özü | Durum |
|---|---|---|---|
| 13.1 | Tag abonelik yardımcısı | 4 tekrarı (TimeDilation, Targeting, NPC, ExecutionCamera) tek yardımcıya çek | ☐ (COULD) |
| 13.2 | Kapsülleme turu | Gereksiz public ve BlueprintReadWrite alanları daralt | ☐ (COULD) |
| 13.3 | Edge case testleri | Hedef yok olur, havada E, boş menzil, spam, PIE durdurma, iç içe hedef, odak kaybı | ☐ |
| 13.4 | Log temizliği | Akış log'ları Verbose | ☐ |
| 13.5 | FEATURE FREEZE + packaging | Development Win64 paketle, paketlenmiş exe'de akışı test et | ☐ (SHOULD) |

### Son günler ☐
Ayrıntı: [plan/son-gunler.md](plan/son-gunler.md)

| Tarih | İş |
|---|---|
| 21 Ara | Buffer: taşan işler, bug fix. Yeni özellik YOK |
| 22 Ara | README (ne, nasıl çalıştırılır, kontroller, mimari, kararlar, sınırlar) + 60 ile 90 sn video |
| 23 Ara | Prova: demo senaryosu 2 kez, [INTERVIEW.md](INTERVIEW.md) soru-cevap |
| 24 Ara | Mülakat |

---

## 5. Kodda olup planda olmayan (temizlenecek)

| Ne | Nerede | Ne zaman |
|---|---|---|
| Eski control rotation hard cut: `ApplyExecutionCamera`, `ExecutionCameraYawOffset`, `ExecutionCameraPitch` | `GA_FocusExecution.h/.cpp` | 10.3-A0 |

## 6. Tag'ler

| Tag | Kim ekler / gönderir | Kim dinler | Durum |
|---|---|---|---|
| Ability.Focus | GA_Focus | Karakter (Q), GA_FocusExecution (iptal) | ☑ |
| Ability.FocusExecution | GA_FocusExecution | (kimlik) | ☑ |
| State.Focus | GA_Focus | TimeDilation, Targeting, GA_FocusExecution (gerekli) | ☑ |
| State.Executing | GA_FocusExecution | TimeDilation, hareket ve bakış kilidi, ExecutionCamera, GA_Focus (blok) | ☑ |
| State.Neutralized | GE_Neutralize | NPCCharacter | ☑ |
| Event.Focus.Mark | Karakter (LMB) | GA_Focus | ☑ |
| Event.Focus.Execute | Karakter (E) | GA_FocusExecution (trigger) | ☑ |
| Event.Focus.Hit | AnimNotify (AM_FocusAttack) | GA_FocusExecution | ☑ |
| Event.Camera.Arrived | ExecutionCamera (10.4) | GA_FocusExecution (10.4) | ◐ tanımlı, kullanılmıyor |

## 7. Önemli kararlar (özet)

Tamamı: [DECISIONS.md](DECISIONS.md)

- Tag her durumun tek kaynağı; ability'ler birbirini tanımaz.
- Oyuncu ASC'si Pawn'da; NPC'de kendi ASC'si, AttributeSet yok.
- Time dilation ayrı bir component'te; Execution'da oyuncu telafili.
- Timer yok; ilerleme notify ve event ile. Tek hit dinleyicisi + bilet.
- Etkisizleştirme Infinite bir GameplayEffect.
- Kamera ayrı bir CameraComponent, gerçek zamanlı travel; hard cut sadece yedek.
- Reddedilenler: SetViewTargetWithBlend, spring arm lag ile geçiş, Level Sequence, Motion Warping, görsel FX, multiplayer.
- Gün 9 sıfırlanmadı (ADR-020).

## 8. Açık Lead soruları

- Seçim yöntemi (aim + click uygulandı).
- Max hedef ve menzil (5 / 1500).
- Execution'da karakter normal hızda mı? (önerilen: evet)
- Kamera: travel mı cut mı? (travel seçildi)
- Focus girişinde kamera davranışı (11.2'ye bağlı).
- Hold mu toggle mı? (toggle uygulandı)
- Sıralama: başlangıca göre mi, greedy mi? (başlangıca göre uygulandı)

## 9. Bilinen borçlar (DEBT)

- Tag abonelik kalıbı 4 yerde tekrar → 13.1.
- Teleport noktası duvar veya NPC içine düşebilir → Gün 12.
- Packaging testi yapılmadı → 13.5.
- Commit mesajlarında `" -m "` kalıntısı; bundan sonra iki ayrı `-m`.
- Şablon artıkları (`AMyActor`, `Variant_*`); silme kararı kullanıcıda.
- `FindTargets` C++'tan çağrılmıyor.
- Seçim dizileri NPC'leri `TObjectPtr` ile tutuyor → 13.2.
- Haritada 9.4 sırasında eklenmiş, ne olduğu bilinmeyen bir actor → editörde kontrol.

## 10. Editörde doğrulanacaklar

- [ ] CameraBoom: Enable Camera Lag ve Enable Camera Rotation Lag = false (10.1)
- [ ] Karakter: Use Controller Rotation Yaw = false (10.1)
- [ ] AM_FocusAttack: Send Gameplay Event notify, Event.Focus.Hit, Branching Point (9.1)
- [ ] BPGA_FocusExecution: Attack Montage ve Neutralize Effect atanmış (9.4)
- [ ] GE_Neutralize: Infinite, Grant Tags to Target Actor = State.Neutralized (9.4)
- [ ] BP_NPC: Physics Asset atanmış (9.5)
- [x] BP_ThirdPersonCharacter: ExecutionCamera görünüyor, Auto Activate kapalı (10.2)

## 11. Nasıl devam edilir

Claude'a bir adım ID'si (örnek "10.2") veya **"devam"** yaz. Claude:
1. Önceki adımın "Kendini test et" cevaplarını kısaca verir.
2. Adım dosyasını okur, planı gösterir, onay bekler.
3. Onaydan sonra uygular ve build alır.
4. Editör işlerini ve kabul testlerini verir.
5. Testler geçince STATUS'u günceller, commit mesajı önerir.
6. Yazılan kodu 5 maddede açıklar.
