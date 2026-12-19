# PROJECT VEIL: Durum

Tek checklist. Anahtar: ☐ yapılmadı / ◐ yarım / ☑ tamam. Plan: [PLAN.md](PLAN.md).

Son güncelleme: 19 Aralık. Kod: `8321093` (main = origin/main).

## Commit bekleyenler (commit'i kullanıcı atar)

10.4 ile 10.4.3 yerelde. Üç Blueprint, Git dışında tutulan assetlere bağlı. Paylaşmadan önce D9'a bak.

## ▶ ŞU AN NEREDEYİZ

- **Gün 9 bitti.** Eski deneme yeni planın 9.1 ile 9.6 adımlarıyla birebir örtüşüyor; sıfırlama yapılmadı (karar ADR-020, kabul edildi).
- **Gün 10'dayız.** 10.1, 10.2 ve 10.3 bitti (10.3: build temiz, kabul testleri geçti, 19 Ara).
- **10.4** için normal akış PIE'da geçti. Kamera varışı saldırıdan önce loglandı. Win64 Development Editor build geçti. Süre 0 ve kamerasız senaryolar açık.
- 17 Aralık'tan itibaren rehber modu: kodu kullanıcı yazar, Claude yönlendirir ve inceler.
- **10.4.1** yerelde kaydedildi. Quinn sağ elde `SM_Sword_08` taşıyor. `AM_FocusSwordAttack` ile 150 cm'de 3 hedef, 3 Hit, 3 ragdoll ve normal bitiş doğrulandı. Test GAS üzerinden çalıştı.
- **10.4.2** [NPC hasar animasyonu](plan/gun-10-execution-kamerasi.md#1042-npc-hit-reaction) için C++ build ve otomatik PIE geçti. Üç NPC'de tepkiden fiziğe geçiş 0,36 ile 0,39 sn sürdü. Kesinti ve boş montage testleri geçti.
- **10.4.3** [Lvl_FocusTest](plan/gun-10-execution-kamerasi.md#1043-havada-focus) kaydedildi. Otomatik PIE'da beş NPC havada seçildi, Execution havada başladı. İki devriye ve rampadan dönüş çalıştı.
- **Sıradaki kontrol** `Content/ThirdPerson/Lvl_FocusTest` içinde W + Space ile atla. Havada W'yi bırak, Q'ya bas, aşağı bak ve sol tıkla beş NPC seç. E ile saldırı, hasar tepkisi, ragdoll ve bitiş kontrolünü gözle.
- **Yeni takvim (ADR-021):** 19 Ara 10.3 + 10.4 · 20 Ara 10.5-10.7 · 21 Ara Gün 13 + freeze. Gün 11 ve Gün 12 kesildi.

## Gün 1 ile 8

| ID | İş | Durum |
|---|---|---|
| 1-3 | BP/BT patrol, ITargetable, NPCCharacter, ECC_Targetable, TargetingComponent | ☑ |
| 4 | GAS kurulumu, ASC (Pawn), native tag'ler, GA_Focus, grant, Q toggle | ☑ |
| 5 | TimeDilationComponent | ☑ |
| 6 | Seçim (aim + click, Event.Focus.Mark, prune, Focus-only tick) | ☑ |
| 7 | FocusHUDWidget, marker pool | ☑ |
| 8 | GA_FocusExecution v1 + MovementBlockedTags (`c9a51e6`) | ☑ |

## Gün 9: Etkisizleştirme

| ID | İş | Durum | Commit |
|---|---|---|---|
| 9.1 | Vuruş anı: Anim Notify → Gameplay Event | ☑ | 84fe596 |
| 9.2 | Ability vuruşu dinliyor | ☑ | 8bce563 |
| 9.3 | NPC'ye ASC | ☑ | eefa071 |
| 9.4 | GE_Neutralize ve uygulama | ☑ | 63499fc |
| 9.5 | NPC'nin tepkisi ve bool borcu | ☑ | 33f6691 |
| 9.6 | Ortak hedeflenebilirlik yardımcısı | ☑ | 6a9f6ce |
| | Gün 9 defter notu (`docs/notes/gun-09.md`) | ☐ | |

Plandan küçük fark: 9.6'da parametre `AActor*` (const değil), çünkü `Execute_IsTargetable` non-const `UObject*` istiyor.

## Gün 10: Execution kamerası ve MVP

| ID | İş | Durum | Commit |
|---|---|---|---|
| 10.1 | Bakış kilidi | ☑ | 65465fd, 1896c15 (build 10:46'da temiz) |
| 10.2 | Execution kamerası iskeleti | ☑ | dad0d85, 546692d + commit bekleyen |
| 10.3 | Travel motoru ve GA bağlantısı | ☑ | 9057130, ffd31d5, 3dfd299, 8321093 |
| 10.4 | Kamera varınca saldırı | ◐ normal akış geçti, istisnalar açık | |
| 10.4.1 | Kılıç ve saldırı animasyonu | ◐ PIE geçti, manuel kabul bekliyor | |
| 10.4.2 | NPC hasar animasyonu ve ragdoll | ◐ build ve PIE geçti, manuel kabul bekliyor | |
| 10.4.3 | Havada Focus test parkuru | ◐ PIE geçti, manuel kabul bekliyor | |
| 10.5 | Aday açılar | ☐ | |
| 10.6 | Dönüş ve hard cut yedeği | ☐ | |
| 10.7 | MVP testi, video, tag `v0.1-mvp` | ☐ | |
| | Gün 10 defter notu | ☐ | |

### 10.2 kalanlar
1. ☑ `SetGameplayCamera` `PostInitializeComponents`'a taşındı; `ReleaseControl` tick'i kapatıyor (ana klasörde, commit edilmedi).
2. ☑ Build temiz (17 Ara, 6/6 action, hata ve uyarı yok).
3. ☑ 10.2 kabul testleri geçti (17 Ara). Not: GA'daki eski hard cut kalıntısı yüzünden testte kamera yerinde kalır ve bitişte son açıya sıçrar; bu 10.3'te düzelir.

## Gün 11: Kamera cilası (KESİLDİ, ADR-021)

| ID | İş | Durum |
|---|---|---|
| 11.1 | Yön tutarlılığı (180° kuralı) | ☐ |
| 11.2 | Focus giriş/çıkış kamerası | ☐ |
| 11.3 | Ayar turu | ☐ |

## Gün 12: Güvenli teleport noktası (KESİLDİ, ADR-021)

| ID | İş | Durum |
|---|---|---|
| 12.1 | FindSafeAttackLocation | ☐ |
| 12.2 | Teleport bu noktayı kullanır | ☐ |

## Gün 13: Edge case, refactor, freeze

| ID | İş | Durum |
|---|---|---|
| 13.1 | Tag abonelik yardımcısı | ☐ |
| 13.2 | Kapsülleme turu | ☐ |
| 13.3 | Edge case testleri | ☐ |
| 13.4 | Log temizliği | ☐ |
| 13.5 | Feature freeze + packaging testi | ☐ |

## Son günler

| Tarih | İş | Durum |
|---|---|---|
| 21 Ara | Buffer | ☐ |
| 22 Ara | README + video | ☐ |
| 23 Ara | Prova | ☐ |

## Kodda olup planda olmayanlar (temizlenecek)

| Ne | Nerede | Ne zaman |
|---|---|---|

## DEBT

- D11: `TargetingComponent` içindeki Draw Debug açıkken kameradan başlayan kalın debug çizgisi ekran ortasında büyük kırmızı veya yeşil bir kare gibi görünüyor. Karakter Blueprint'i bu adımda değişmedi. Demo öncesi Targeting > Debug > Draw Debug ayarını kontrol et.

- D9: `BPGA_FocusExecution`, `BP_ThirdPersonCharacter` ve `BP_AI` yerel Fab içeriğine bağlı. Temiz clone'da kılıç ve iki montage eksik kalabilir. Yayın öncesi yerel ayarları ayır, eski saldırı montage'ı ve boş Hit Reaction Montage ile temiz clone'u doğrula. Bkz. ADR-023 ve ADR-024.

- D1: Tag abonelik kalıbı 4 yerde tekrar ediyor (TimeDilation, Targeting, NPC, ExecutionCamera) → 13.1.
- D2: Teleport noktası duvar veya NPC içine düşebilir. Gün 12 kesildi; README ve mülakatta bilinen sınır olarak anlatılır.
- D3: Erken packaging testi yapılmadı → 13.5.
- D4: Commit mesajlarında `" -m "` kalıntısı (52/65 commit). Bundan sonra başlık ve gövde iki ayrı `-m`. `546692d`'nin mesajı da yanlış (FrameShot silmedi, TickGroup + tag ekledi).
- D5: Şablon artıkları (`AMyActor`, `Variant_*`) derleme süresini uzatıyor. Kapsam dışı; silme kararı kullanıcıda.
- D6: `UTargetingComponent::FindTargets` C++'tan çağrılmıyor (BP kullanımı bilinmiyor).
- D7: TargetingComponent seçim dizileri sahip olmadığı NPC'leri `TObjectPtr` ile tutuyor (UPROPERTY + IsValid sayesinde güvenli; stil sapması) → 13.2.
- D8: Haritaya 9.4 sırasında bir dış actor eklenmiş (`__ExternalActors__/.../Z74B2IYCLAKZXKTYFMBB84`); ne olduğu bilinmiyor, editörde kontrol et.
- D10: Kaynak Fab paketindeki Manny PoseAsset dosyaları yüklenirken Unreal, kaynak animasyonlarıyla sürüm farkı uyarısı veriyor. Demo paketine dokunulmadı. NPC için proje iskeletine aktarılmış yerel klip kullanılıyor.

## Editörde doğrulanacaklar (kodla görülemez)

- [ ] CameraBoom: Enable Camera Lag = false, Enable Camera Rotation Lag = false (10.1)
- [ ] Karakter: Use Controller Rotation Yaw = false (10.1)
- [ ] AM_FocusAttack: Send Gameplay Event notify (Event.Focus.Hit, Branching Point), DefaultSlot, root motion yok (9.1)
- [ ] BPGA_FocusExecution: Attack Montage ve Neutralize Effect atanmış (9.4)
- [ ] GE_Neutralize: Infinite, Grant Tags to Target Actor = State.Neutralized (9.4)
- [ ] BP_NPC: Physics Asset atanmış (9.5)
- [x] BP_ThirdPersonCharacter: ExecutionCamera görünüyor, Auto Activate kapalı (10.2)
