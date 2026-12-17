# Gün 11: Kamera cilası (Should/Could)

**Öncelik:** İLK KESİLECEK gün. Takvimde ayrı günü yok; zaman kalırsa 21 Aralık buffer'ında.
**Ön koşul:** 10.7 (MVP), tercihen 10.5.

---

### 11.1 Yön tutarlılığı (180° kuralı)
- **Durum:** ☐ yapılmadı
- **Amaç:** Ardışık çekimlerde kamera aksiyon çizgisinin aynı tarafında kalır; izleyici yönünü kaybetmez.
- **Önce fikir:** Futbol yayınında kamera hep aynı tribünden çeker; karşı tribüne geçse takımlar yer değiştirmiş gibi görünür.
- **Ön koşul:** 10.5.
- **Kararlar:**

| Karar | Öneri | Neden |
|---|---|---|
| Taraf bilgisi | Son seçilen adayın YawOffset işareti (+/-/0) | Ek veri gerekmez |
| Uygulama | Değerlendirmede aynı taraftaki adaylar önce | Engel zorlamadıkça taraf değişmez |
| Sıfırlama | Her Execution başında taraf yok | İlk çekim listedeki sıraya göre |

- **Uygulama:**
  - **A.** Kamera: `int32 LastShotSide` (TakeControl'de 0).
  - **B.** FrameShot: adayları iki geçişte değerlendir: önce `Sign(YawOffset) == LastShotSide` olanlar (0 ise hepsi), sonra kalanlar. İlk geçen kazanır, fallback aynı.
  - **C.** Seçilen adayın işaretini sakla.
- **Editör işleri:** yok.
- **Kabul testleri:**

| # | Yap | Gör |
|---|---|---|
| 1 | Açık alanda 3 ile 5 hedef | Kamera taraf değiştirmiyor |
| 2 | Bir hedef duvar dibinde | Sadece o çekimde taraf değişiyor, log görünüyor |

- **Bir şey ters giderse:**

| Belirti | Muhtemel neden |
|---|---|
| Her çekimde taraf değişiyor | LastShotSide güncellenmiyor veya her FrameShot'ta sıfırlanıyor |
| Hep aynı aday, duvar içinde | Tercih edilen tarafa sığma testi atlanıyor |

- **Commit mesajı:** `feat(camera): keep consecutive shots on the same side of the action line`
- **Kendini test et:**
  1. 180° kuralı neden önemli?
  2. Taraf tercih edilirken engel testi neden yine yapılıyor?

<details><summary>Cevaplar</summary>

1. Kamera aksiyon çizgisinin karşı tarafına geçerse sol ve sağ yer değiştirir; izleyici yönünü kaybeder.
2. Tercih bir öncelik, kural değil; kamera yine duvara gömülmemeli.
</details>

- **Görüşme cümlesi:** "Kamera ardışık çekimlerde aynı tarafta kalmayı tercih ediyor; sadece engel zorlarsa taraf değiştiriyor."

---

### 11.2 Focus giriş/çıkış kamerası (isteğe bağlı, Lead sorusuna bağlı)
- **Durum:** ☐ yapılmadı
- **Amaç:** Q'ya basınca hafif bir kamera tepkisi (örnek: FOV daralması veya omuz offset'i).
- **Önce fikir:** Nefesini tutan nişancının dünyası daralır.
- **Ön koşul:** Lead'in cevabı (açık soru: "Focus girişinde kamera davranışı?").
- **Kararlar:**

| Karar | Öneri | Neden |
|---|---|---|
| Ne | FollowCamera FOV 90 → 80 (veya boom SocketOffset) | Küçük, okunaklı, FX değil |
| Zaman | `FApp::GetDeltaTime()` ile interp | Focus'ta dünya yavaş; kamera tepkisi yavaşlamasın |
| Kim yapar | Karakterde veya küçük bir component'te, State.Focus tag event'i | ADR-001 |

- **Uygulama:**
  - **A.** Hedef FOV ve süre ayarları; State.Focus event'inde hedefi değiştir.
  - **B.** Tick'te gerçek zamanlı interp; hedefe varınca tick kapat.
  - **C.** Execution kamerası devralırken mevcut FOV'u kopyaladığı için (10.2) ek iş yok; dönüşte FollowCamera'nın güncel FOV'u kullanılır.
- **Editör işleri:** yok.
- **Kabul testleri:**

| # | Yap | Gör |
|---|---|---|
| 1 | Q | FOV yumuşak daralıyor, gerçek zamanlı |
| 2 | Q tekrar | Geri açılıyor |
| 3 | E | Devirde zıplama yok |

- **Bir şey ters giderse:**

| Belirti | Muhtemel neden |
|---|---|
| FOV 10 kat yavaş değişiyor | Dilated DeltaTime |
| E'de FOV zıplıyor | Execution kamerası FOV'u devirde kopyalamıyor |

- **Commit mesajı:** `feat(camera): subtle real-time FOV change on Focus`
- **Kendini test et:**
  1. Bu efekt neden tag event'ine bağlı?
  2. Neden FX değil de FOV?

<details><summary>Cevaplar</summary>

1. Focus'un ne zaman başlayıp bittiğini tek bilen tag; ability'ye kamera kodu koymuyoruz.
2. Lead görsel FX beklemiyor; FOV kamera dilinin parçası ve ucuz.
</details>

- **Görüşme cümlesi:** "Focus'a girişte kamera gerçek zamanlı ve hafifçe daralıyor; bu da tag event'ine bağlı."

---

### 11.3 Ayar turu
- **Durum:** ☐ yapılmadı
- **Amaç:** Süreler, açılar, AttackDistance ve montage play rate'in his açısından ayarlanması.
- **Önce fikir:** Enstrümanı konserden önce akort etmek.
- **Ön koşul:** 10.7.
- **Kararlar:**

| Karar | Öneri | Neden |
|---|---|---|
| Nerede ayarlanır | BP child / BP_ThirdPersonCharacter Details | Rebuild gerektirmez |
| Kayıt | Son değerler DECISIONS.md'ye | Mülakatta "neden 0.35?" sorusuna cevap |

- **Uygulama:**
  - **A.** TravelDuration, ReturnDuration, EaseExponent, ShotCandidates, AttackDistance, AttackPlayRate, SlowTimeDilation için 2 ile 3 değer dene.
  - **B.** Seçilen değerleri ve nedenlerini DECISIONS.md'ye yeni ADR olarak yaz.
- **Editör işleri:** Details panelinde değerler.
- **Kabul testleri:**

| # | Yap | Gör |
|---|---|---|
| 1 | 5 hedefle sekans, kayıt | Akış ritmik, kamera hiç acele etmiyor ve sarkmıyor |

- **Bir şey ters giderse:**

| Belirti | Muhtemel neden |
|---|---|
| Değerler PIE'den sonra geri dönüyor | Instance'ta değiştirildi, BP'de değil |

- **Commit mesajı:** `chore(tuning): camera and execution timing pass`
- **Kendini test et:**
  1. Neden bu değerler C++ sabiti değil?
  2. Hangi değer slow-mo'dan etkilenir, hangisi etkilenmez?

<details><summary>Cevaplar</summary>

1. Ayar rebuild istememeli; tasarımcı editörden değiştirir.
2. Kamera süreleri gerçek zaman (etkilenmez); NPC animasyonları ve dünya etkilenir; oyuncu animasyonu telafili.
</details>

- **Görüşme cümlesi:** "Bütün zamanlama değerleri data-driven; seçtiğim değerlerin nedenini karar kaydında tuttum."
