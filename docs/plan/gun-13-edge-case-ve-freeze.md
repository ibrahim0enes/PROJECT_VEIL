# Gün 13: Edge case, refactor, freeze

**Öncelik:** 13.5 SHOULD; 13.1 ve 13.2 COULD; 13.3 ve 13.4 önerilir.
**Gün sonu:** FEATURE FREEZE. Bundan sonra yeni özellik yok.

---

### 13.1 Tag abonelik yardımcısı
- **Durum:** ☐ yapılmadı
- **Amaç:** Dört yerde tekrar eden "register → handle sakla → ilk senkron → EndPlay'de unregister" kalıbını tek bir yardımcıya çekmek.
- **Önce fikir:** Dört evde ayrı ayrı yazılmış aynı kapı zili talimatı yerine tek bir "zil takma kiti".
- **Ön koşul:** Gün 10 (4. tekrar ExecutionCamera'da).
- **Kararlar:**

| Karar | Öneri | Neden |
|---|---|---|
| Biçim | Küçük bir USTRUCT değil, sade C++ yardımcı struct (`FVeilTagSubscription`) | Reflection gerekmiyor |
| Sorumluluk | ASC (weak) + tag→handle map; `Subscribe(ASC, Tags, Callback)`, `Unsubscribe()` | Tekrarlanan kodun tamamı |
| İlk senkron | Yardımcı değil çağıran yapar | Her sistemin senkron mantığı farklı |
| Kapsam | TimeDilation, Targeting, NPC, ExecutionCamera | Davranış değişmez |

- **Uygulama:**
  - **A.** Yeni `VeilTagSubscription.h/.cpp`.
  - **B.** Dört sınıfı tek tek geçir; her biri ayrı commit.
  - **C.** Her geçişte regresyon testi.
- **Editör işleri:** yok.
- **Kabul testleri:**

| # | Yap | Gör |
|---|---|---|
| 1 | 10.7 MVP test tablosu | Hepsi geçiyor |
| 2 | PIE durdur/başlat 3 kez | Uyarı yok |

- **Bir şey ters giderse:**

| Belirti | Muhtemel neden |
|---|---|
| Bir sistem tepki vermiyor | Callback bağlanmadı veya ilk senkron atlandı |
| PIE bitince crash | Unsubscribe EndPlay'de çağrılmıyor |

- **Commit mesajı:** `refactor(gas): shared gameplay tag subscription helper`
- **Kendini test et:**
  1. İlk senkron neden yardımcıya konmadı?
  2. ASC neden weak tutuluyor?

<details><summary>Cevaplar</summary>

1. Her sistem mevcut durumu farklı yorumluyor (tick aç, zaman ayarla, kontrol al); yardımcı sadece ortak kısmı yapmalı.
2. ASC'nin sahibi owner actor; yardımcı onu yaşatmamalı.
</details>

- **Görüşme cümlesi:** "Dört kez tekrar eden abonelik kalıbını davranış değiştirmeden tek bir yardımcıya çektim."

---

### 13.2 Kapsülleme turu
- **Durum:** ☐ yapılmadı
- **Amaç:** Gereksiz public alanları ve BlueprintReadWrite'ları daraltmak.
- **Önce fikir:** Evden çıkmadan önce açık kalan kapıları kapatmak.
- **Ön koşul:** 13.1 (önerilir).
- **Kararlar:**

| Karar | Öneri | Neden |
|---|---|---|
| Hedef | TargetingComponent (Radius, CandidateActors, bDrawDebug), ayar alanları | Dışarıdan yazılabilir state hata kaynağı |
| Kural | Ayar: EditDefaultsOnly/EditAnywhere + BlueprintReadOnly; state: VisibleInstanceOnly | Epic standardı |
| Pointer | Sahip olunmayan NPC dizileri: kalsın mı weak'e mi (DEBT D7) | Karar burada verilir |

- **Uygulama:**
  - **A.** Her sınıf için public UPROPERTY listesini çıkar, gerekçesizleri daralt.
  - **B.** BP'lerin derlendiğini kontrol et.
- **Editör işleri:** Tüm BP'leri derle (Compile All Blueprints veya tek tek).
- **Kabul testleri:**

| # | Yap | Gör |
|---|---|---|
| 1 | Build | Temiz |
| 2 | BP'ler | Derleme hatası yok |
| 3 | MVP test tablosu | Geçiyor |

- **Bir şey ters giderse:**

| Belirti | Muhtemel neden |
|---|---|
| BP derleme hatası | BP o alana yazıyordu; ya BP'yi düzelt ya alanı geri aç |

- **Commit mesajı:** `refactor: tighten property access`
- **Kendini test et:**
  1. EditDefaultsOnly ile EditAnywhere farkı?
  2. Neden state BlueprintReadWrite olmamalı?

<details><summary>Cevaplar</summary>

1. EditDefaultsOnly sadece sınıf varsayılanında (BP class defaults) düzenlenir; EditAnywhere level'daki instance'ta da.
2. Her yerden yazılabilen state'in tutarlılığını kimse garanti edemez; değişiklik fonksiyon üzerinden olmalı.
</details>

- **Görüşme cümlesi:** "Son turda ayarları editörden düzenlenebilir ama state'i salt okunur bıraktım."

---

### 13.3 Edge case listesi ve testleri
- **Durum:** ☐ yapılmadı
- **Amaç:** Bilinen kenar durumlarda crash, takılma veya kalıcı kilit olmadığını kanıtlamak.
- **Önce fikir:** Kapıyı kilitledikten sonra kolu bir kez çekip denemek.
- **Ön koşul:** Gün 10.
- **Kararlar:**

| Karar | Öneri | Neden |
|---|---|---|
| Düzeltme kapsamı | Sadece crash ve takılma; kozmetik DEBT'e | Freeze yakın |

- **Uygulama:**
  - **A.** Tabloyu çalıştır; bulguları STATUS'a yaz.
  - **B.** Kritik olanları ayrı küçük commit'lerle düzelt.
- **Editör işleri:** yok.
- **Kabul testleri:**

| # | Yap | Gör |
|---|---|---|
| 1 | Sekans sırasında hedef yok olur (Destroy) | Atlanıyor, crash yok |
| 2 | Havadayken E | Tutarlı davranış (karar: izin ver veya reddet), kilit kalmıyor |
| 3 | Menzilde NPC yokken Focus | HUD 0/5, E etkisiz |
| 4 | Q, E, LMB spam | Durum bozulmuyor |
| 5 | PIE sekans ortasında durdurulur | Zaman ve kamera temiz |
| 6 | Hedefler iç içe | Sekans tamamlanıyor |
| 7 | Pencere odağı kaybedilir (Alt+Tab) | Dönünce akış devam, kilit kalmıyor |

- **Bir şey ters giderse:**

| Belirti | Muhtemel neden |
|---|---|
| Zaman yavaş kalıyor | Tag kalkmadı (EndAbility çağrılmadı) |
| Kamera geri dönmüyor | ControlTags event'i kaçtı veya dönüş iptal yolu hatalı |

- **Commit mesajı:** `fix: harden execution against edge cases`
- **Kendini test et:**
  1. "Takılma" ile "crash" neden ayrı önceliklerde değil?
  2. Tag tabanlı tasarım edge case'lerde nasıl yardım ediyor?

<details><summary>Cevaplar</summary>

1. Demo sırasında ikisi de oturumu bitirir; ikisi de MUST.
2. Ability bittiğinde tag kalkar ve bütün sistemler kendiliğinden normale döner; tek tek "geri al" kodu yok.
</details>

- **Görüşme cümlesi:** "Edge case'leri bir test tablosuyla geçtim; tag tabanlı tasarım sayesinde ability nasıl biterse bitsin sistemler normale dönüyor."

---

### 13.4 Log temizliği
- **Durum:** ☐ yapılmadı
- **Amaç:** Geçici Log/Display satırlarını Verbose'a çekmek; sadece anlamlı Warning'ler kalsın.
- **Önce fikir:** Prova bitti, sahnedeki not kağıtlarını toplamak.
- **Ön koşul:** 13.3.
- **Kararlar:**

| Karar | Öneri | Neden |
|---|---|---|
| Kalan Log seviyesi | Akış olayları Verbose, hatalar Warning | Paketlenmiş build'de temiz log |

- **Uygulama:**
  - **A.** `UE_LOG(.*, Log|Display` grep'i, tek tek gözden geçir.
- **Editör işleri:** yok.
- **Kabul testleri:**

| # | Yap | Gör |
|---|---|---|
| 1 | Normal sekans | Output Log'da proje kategorilerinden Warning yok, akış satırları yok |

- **Bir şey ters giderse:**

| Belirti | Muhtemel neden |
|---|---|
| Hata ayıklarken log yok | `log <Kategori> Verbose` konsol komutu |

- **Commit mesajı:** `chore: demote flow logs to verbose`
- **Kendini test et:**
  1. Verbose log'u PIE'de nasıl açarsın?
  2. Neden her sınıfın kendi kategorisi var?

<details><summary>Cevaplar</summary>

1. Konsolda `log LogFocusExecution Verbose`.
2. Sistemleri ayrı ayrı açıp kapatabilmek ve log'un hangi sınıftan geldiğini görmek için.
</details>

- **Görüşme cümlesi:** "Her sistemin kendi log kategorisi var; akış log'ları Verbose, sadece gerçek sorunlar Warning."

---

### 13.5 FEATURE FREEZE ve packaging testi
- **Durum:** ☐ yapılmadı
- **Amaç:** Development Win64 paketinin çalıştığını ve akışın paketlenmiş build'de de doğru olduğunu kanıtlamak.
- **Önce fikir:** Yemeği mutfakta tatmak yetmez; tabakta da tadılır.
- **Ön koşul:** 13.3.
- **Kararlar:**

| Karar | Öneri | Neden |
|---|---|---|
| Konfigürasyon | Development Win64 | Log ve konsol açık, hız yeterli |
| Harita | Test haritası Default Map olarak | Paket direkt açılsın |

- **Uygulama:**
  - **A.** Project Settings → Maps & Modes: Game Default Map.
  - **B.** Platforms → Windows → Package Project (Development).
  - **C.** Paketlenmiş exe ile 10.7 tablosunun ana satırları.
- **Editör işleri:** A ve B.
- **Kabul testleri:**

| # | Yap | Gör |
|---|---|---|
| 1 | Paketleme | Hatasız bitiyor |
| 2 | Exe | Açılıyor, input çalışıyor |
| 3 | Uçtan uca sekans | Editördeki gibi (ragdoll, kamera, zaman) |

- **Bir şey ters giderse:**

| Belirti | Muhtemel neden |
|---|---|
| Asset eksik / siyah ekran | Harita veya asset cook'a dahil değil |
| Input yok | IMC paket build'de eklenmiyor (controller BeginPlay) |
| Ragdoll yok | Physics Asset cook edilmedi veya referans soft |

- **Commit mesajı:** `chore(release): feature freeze, packaging verified`
- **Kendini test et:**
  1. Editörde çalışıp pakette çalışmayan tipik ne olur?
  2. Neden freeze?

<details><summary>Cevaplar</summary>

1. Editör-only kod (WITH_EDITOR), cook'a girmeyen asset'ler, farklı varsayılan haritalar.
2. Son günlerde yeni özellik regresyon riski taşır; zaman prova ve sunuma ayrılır.
</details>

- **Görüşme cümlesi:** "Freeze'den önce paketlenmiş Development build'de tüm akışı doğruladım."
