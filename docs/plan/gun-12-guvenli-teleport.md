# Gün 12: Güvenli teleport noktası

**Öncelik:** COULD.
**Ön koşul:** 10.7 (MVP).
**Kapanış:** defter notu `docs/notes/gun-12.md`, commit, STATUS güncel.

---

### 12.1 FindSafeAttackLocation(Target)
- **Durum:** ☐ yapılmadı
- **Amaç:** Karakterin duvar, NPC veya NavMesh dışı bir noktaya ışınlanmasını önlemek.
- **Önce fikir:** Paraşütçü inmeden önce zemine bakar: ağaç varsa biraz yana süzülür.
- **Ön koşul:** Gün 10.
- **Kararlar:**

| Karar | Öneri | Neden |
|---|---|---|
| Aday yönler | Oyuncu tarafı, ±45°, ±90°, arka | Önce en doğal yön |
| Zemin | `UNavigationSystemV1::ProjectPointToNavigation` | Yürünebilir yüzey garantisi |
| Yükseklik | Z = projeksiyon Z + capsule yarı yüksekliği | Capsule merkezi zeminde değil |
| Çakışma | `OverlapBlockingTestByChannel` (oyuncu capsule şekli, Pawn kanalı) | Duvar ve NPC içine düşmeyi yakalar |
| Hiçbiri yoksa | Hedefi Warning ile atla | Sekans takılmasın |
| Modül | Build.cs: NavigationSystem | NavMesh API |

- **Uygulama:**
  - **A.** Build.cs Public/Private: `NavigationSystem`.
  - **B.** GA: `bool FindSafeAttackLocation(AActor* Target, FVector& OutLocation, FRotator& OutRotation) const`.
  - **C.** Taban yön = (player - target).GetSafeNormal2D (sıfırsa hedef forward). Açılar: 0, +45, -45, +90, -90, 180 (`RotateAngleAxis`).
  - **D.** Her aday: `Point = Target + Dir * AttackDistance` → `ProjectPointToNavigation(Point, NavLoc, Extent)` → `Z += CapsuleHalfHeight` → `OverlapBlockingTestByChannel(Loc, Quat::Identity, ECC_Pawn, CapsuleShape, Params(self + target ignore))`. İlk temiz nokta kazanır; rotasyon = hedefe bakış (sadece yaw).
  - **E.** Editörü kapat, build (modül değişikliği).
- **Editör işleri:** Haritada NavMeshBoundsVolume'un test alanlarını kapsadığını kontrol et (P tuşu ile göster).
- **Kabul testleri:** 12.2 ile birlikte.
- **Bir şey ters giderse:**

| Belirti | Muhtemel neden |
|---|---|
| Hep "no safe location" | NavMesh yok veya extent çok küçük |
| Karakter zemine gömülü | Yarı yükseklik eklenmedi |
| Karakter havada | Yarı yükseklik iki kez eklendi |
| Link hatası | NavigationSystem modülü eklenmedi |

- **Commit mesajı:** `feat(ability): find safe attack location around target`
- **Kendini test et:**
  1. Neden sadece NavMesh projeksiyonu yetmez?
  2. Overlap testinde neden hedef ignore ediliyor?

<details><summary>Cevaplar</summary>

1. NavMesh statik geometriden üretilir; başka bir NPC'yi bilmez ve kenarlarda capsule duvara taşabilir.
2. Hedefe AttackDistance kadar yakınız; capsule'ler değebilir ve her adayı yanlışlıkla eler.
</details>

- **Görüşme cümlesi:** "Teleport noktası NavMesh'e projekte ediliyor ve capsule overlap testiyle doğrulanıyor; uygun nokta yoksa hedef güvenle atlanıyor."

---

### 12.2 TeleportToTarget bu noktayı kullanır
- **Durum:** ☐ yapılmadı
- **Amaç:** Teleport, 12.1'in bulduğu noktaya yapılır; bakış yine hedefe.
- **Önce fikir:** Paraşütçü artık seçtiği noktaya iner.
- **Ön koşul:** 12.1.
- **Kararlar:**

| Karar | Öneri | Neden |
|---|---|---|
| Nokta yoksa | ProcessNextTarget hedefi atlar (skip logu) | Aynı kalıp: geçersiz hedef atlanır |
| Kamera | FrameShot değişmez | Kamera Subject ve Target konumundan hesaplar |

- **Uygulama:**
  - **A.** TeleportToTarget `bool` döner; nokta yoksa false.
  - **B.** ProcessNextTarget: false ise Warning + döngüye devam (sonraki hedef).
- **Editör işleri:** Test noktaları: duvar dibindeki NPC, yan yana iki NPC, NavMesh kenarı, merdiven veya eğim.
- **Kabul testleri:**

| # | Yap | Gör |
|---|---|---|
| 1 | Duvar dibindeki NPC | Karakter duvarın içine değil yanına ışınlanıyor |
| 2 | Yan yana iki NPC | Diğer NPC'nin içine düşmüyor |
| 3 | NavMesh kenarı | Boşluğa düşmüyor |
| 4 | Merdiven veya eğim | Zemine oturuyor |
| 5 | Hiç uygun nokta yok | Hedef atlanıyor, sekans devam |

- **Bir şey ters giderse:**

| Belirti | Muhtemel neden |
|---|---|
| Atlama sonrası sekans takılıyor | Skip yolu ProcessNextTarget döngüsüne geri dönmüyor |
| Karakter hedefe bakmıyor | Rotasyon yeni noktadan hesaplanmadı |

- **Commit mesajı:** `feat(ability): teleport only to validated attack locations`
- **Kendini test et:**
  1. Uygun nokta yoksa neden sekansı bitirmiyoruz?
  2. Kamera neden değişmedi?

<details><summary>Cevaplar</summary>

1. Diğer hedefler hâlâ geçerli; tek bir kötü konum tüm sekansı bozmamalı.
2. FrameShot karakterin gerçek konumundan hesaplar; teleport noktası değişince kamera otomatik uyar.
</details>

- **Görüşme cümlesi:** "Teleport artık doğrulanmış bir noktaya yapılıyor; edge case'ler sekansı durdurmuyor, sadece o hedefi atlıyor."
