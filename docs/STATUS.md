# PROJECT VEIL: Durum

Tek checklist. Anahtar: ☐ yapılmadı / ◐ yarım / ☑ tamam. Plan: [PLAN.md](PLAN.md).

Son güncelleme: 17 Aralık. Kod: `546692d` + commit edilmemiş değişiklikler (aşağıda "Commit bekleyenler").

## Commit bekleyenler (commit'i kullanıcı atar)

| Ne | Dosyalar | Önerilen mesaj |
|---|---|---|
| Plan dokümanları | `CLAUDE.md`, `docs/` | `docs: restructure plan around docs/PLAN.md, keep day 9` |
| 10.2 kod | `PROJECT_VEILCharacter.h/.cpp`, `ExecutionCameraComponent.cpp` | `feat(camera): hand gameplay camera to execution camera before BeginPlay` (hazır) |

## ▶ ŞU AN NEREDEYİZ

- **Gün 9 bitti.** Eski deneme yeni planın 9.1 ile 9.6 adımlarıyla birebir örtüşüyor; sıfırlama yapılmadı (karar ADR-020, kabul edildi).
- **Gün 10'dayız.** 10.1 ve 10.2 bitti (10.2: build temiz, testler geçti, 17 Ara).
- **Sıradaki iş: 10.3** (travel motoru ve GA bağlantısı). İlk alt adım A0: eski hard cut kalıntısını sil.
- Kodda yeni planda olmayan bir kalıntı var: GA'daki control rotation hard cut'ı. 10.3'ün ilk alt adımında silinir.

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
| 10.3 | Travel motoru ve GA bağlantısı | ☐ | (sadece tick ayarları hazır) |
| 10.4 | Kamera varınca saldırı | ☐ | (sadece `Event_Camera_Arrived` tag'i hazır) |
| 10.5 | Aday açılar | ☐ | |
| 10.6 | Dönüş ve hard cut yedeği | ☐ | |
| 10.7 | MVP testi, video, tag `v0.1-mvp` | ☐ | |
| | Gün 10 defter notu | ☐ | |

### 10.2 kalanlar
1. ☑ `SetGameplayCamera` `PostInitializeComponents`'a taşındı; `ReleaseControl` tick'i kapatıyor (ana klasörde, commit edilmedi).
2. ☑ Build temiz (17 Ara, 6/6 action, hata ve uyarı yok).
3. ☑ 10.2 kabul testleri geçti (17 Ara). Not: GA'daki eski hard cut kalıntısı yüzünden testte kamera yerinde kalır ve bitişte son açıya sıçrar; bu 10.3'te düzelir.

## Gün 11: Kamera cilası (COULD)

| ID | İş | Durum |
|---|---|---|
| 11.1 | Yön tutarlılığı (180° kuralı) | ☐ |
| 11.2 | Focus giriş/çıkış kamerası | ☐ |
| 11.3 | Ayar turu | ☐ |

## Gün 12: Güvenli teleport noktası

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
| Control rotation hard cut: `ApplyExecutionCamera`, `ExecutionCameraYawOffset`, `ExecutionCameraPitch`, `GameFramework/Controller.h` include | `GA_FocusExecution.h` (ayarlar + bildirim), `GA_FocusExecution.cpp` (`TeleportToTarget` içindeki çağrı + fonksiyon gövdesi) | 10.3, alt adım A |

## DEBT

- D1: Tag abonelik kalıbı 4 yerde tekrar ediyor (TimeDilation, Targeting, NPC, ExecutionCamera) → 13.1.
- D2: Teleport noktası duvar veya NPC içine düşebilir → Gün 12.
- D3: Erken packaging testi yapılmadı → 13.5.
- D4: Commit mesajlarında `" -m "` kalıntısı (52/65 commit). Bundan sonra başlık ve gövde iki ayrı `-m`. `546692d`'nin mesajı da yanlış (FrameShot silmedi, TickGroup + tag ekledi).
- D5: Şablon artıkları (`AMyActor`, `Variant_*`) derleme süresini uzatıyor. Kapsam dışı; silme kararı kullanıcıda.
- D6: `UTargetingComponent::FindTargets` C++'tan çağrılmıyor (BP kullanımı bilinmiyor).
- D7: TargetingComponent seçim dizileri sahip olmadığı NPC'leri `TObjectPtr` ile tutuyor (UPROPERTY + IsValid sayesinde güvenli; stil sapması) → 13.2.
- D8: Haritaya 9.4 sırasında bir dış actor eklenmiş (`__ExternalActors__/.../Z74B2IYCLAKZXKTYFMBB84`); ne olduğu bilinmiyor, editörde kontrol et.

## Editörde doğrulanacaklar (kodla görülemez)

- [ ] CameraBoom: Enable Camera Lag = false, Enable Camera Rotation Lag = false (10.1)
- [ ] Karakter: Use Controller Rotation Yaw = false (10.1)
- [ ] AM_FocusAttack: Send Gameplay Event notify (Event.Focus.Hit, Branching Point), DefaultSlot, root motion yok (9.1)
- [ ] BPGA_FocusExecution: Attack Montage ve Neutralize Effect atanmış (9.4)
- [ ] GE_Neutralize: Infinite, Grant Tags to Target Actor = State.Neutralized (9.4)
- [ ] BP_NPC: Physics Asset atanmış (9.5)
- [x] BP_ThirdPersonCharacter: ExecutionCamera görünüyor, Auto Activate kapalı (10.2)
