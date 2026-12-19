# PROJECT VEIL: Plan

Plan ve durum için tek doğruluk kaynağı: bu dosya + [STATUS.md](STATUS.md). Kararlar: [DECISIONS.md](DECISIONS.md).

**Tek sayfalık özet (bütün plan + şu anki konum):** [YOL-HARITASI.md](YOL-HARITASI.md)

> 10.4.3 için `Lvl_FocusTest` hazır. Havada beş hedefli PIE testi geçti. Sırada manuel atlayış ve 10.4 kamera istisnaları var. [Güncel durum](STATUS.md)

## 1. Bu doküman nasıl kullanılır?

- Her gün bir dosya: [plan/](plan/). Her adımın bir ID'si var (örnek: `9.3`, `10.4`).
- Kullanıcı bir adım ID'si veya "devam" dediğinde ilgili adım dosyası açılır ve **adım protokolü** uygulanır:
  1. Bir önceki adımın "Kendini test et" cevaplarını 2 ile 3 satırda ver.
  2. İlgili adım dosyasını oku ve önce PLANI göster (dosyalar, değişiklikler, neden). Onay bekle.
  3. Onay gelince uygula. Editör kapalıysa build et, değilse kapatılmasını iste.
  4. Editör işlerini ve kabul testlerini ver. Sonuçları bekle.
  5. Testler geçince: STATUS.md ve YOL-HARITASI.md'de adımı ☑ yap, yeni karar varsa DECISIONS.md'ye ekle, commit mesajı öner (commit'i kullanıcı atar).
  6. Yazılan kodu 5 maddede açıkla.
- "devam" = STATUS.md'de ☐ veya ◐ olan ilk adım.
- Gün sonunda defter notu: `docs/notes/gun-XX.md` (format CLAUDE.md §2).

## 2. Hedef

Lead, Assassin's Creed Mirage tarzı bir **Focus** mekaniği istiyor ve bunun **GAS** ile yapılmasını bekliyor: Q ile zaman yavaşlar, oyuncu NPC'leri işaretler, E ile hedefler yakından uzağa sıralanır ve her hedef için karakter ışınlanır, kamera yeni açıya ilerler, saldırı oynar, NPC etkisiz kalır; sekans bitince her şey normale döner. Kamera geçişleri Lead için en önemli kısım, görsel FX beklenmiyor. Devriye atan NPC'ler (BP + Behavior Tree) zaten hazır. Mülakat 24 Aralık; geliştirici yazılan her satırı açıklayabilmeli.

## 3. Takvim

Güncel: 19 Aralık. Gün 10 planlanandan uzun sürdü, 1 gün gerideyiz. Yeni takvim (ADR-021): Gün 11 ve Gün 12 kesildi, Gün 13 21 Aralık'a kaydı, ayrı buffer günü kalmadı.

| Gün | Tarih | Tema | Adımlar | Durum |
|---|---|---|---|---|
| 1 ile 8 | 9 ile 16 Ara | Temel sistemler | [00](plan/00-tamamlananlar.md) | ☑ |
| 9 | 17 Ara (sabah) | Etkisizleştirme | 9.1 ile 9.6 | ☑ |
| 10 | 17 ile 19 Ara | Execution kamerası (19 Ara: 10.3 + 10.4, MVP akışı) | 10.1 ☑, 10.2 ☑, 10.3, 10.4 | ◐ |
| 10 | 20 Ara | Kamera cilası ve MVP | 10.5, 10.6, 10.7 (`v0.1-mvp`) | ☐ |
| 13 | 21 Ara | Edge case, packaging, FEATURE FREEZE | 13.3, 13.4, 13.5 (13.1, 13.2 zaman kalırsa) | ☐ |
| ~~12~~ | KESİLDİ | Güvenli teleport noktası | bilinen sınır olarak anlatılır | ✗ |
| ~~11~~ | KESİLDİ | Kamera cilası | | ✗ |
| | 22 Ara | README + video | | ☐ |
| | 23 Ara | Prova | | ☐ |
| | 24 Ara | Mülakat | | |

## 4. Adım indeksi

| ID | Başlık | Dosya | Durum |
|---|---|---|---|
| 00 | Gün 1 ile 8 özeti | [00-tamamlananlar](plan/00-tamamlananlar.md) | ☑ |
| 9.1 | Vuruş anı: Anim Notify → Gameplay Event | [gun-09](plan/gun-09-etkisizlestirme.md) | ☑ |
| 9.2 | Ability vuruşu dinliyor | [gun-09](plan/gun-09-etkisizlestirme.md) | ☑ |
| 9.3 | NPC'ye ASC | [gun-09](plan/gun-09-etkisizlestirme.md) | ☑ |
| 9.4 | GE_Neutralize ve uygulama | [gun-09](plan/gun-09-etkisizlestirme.md) | ☑ |
| 9.5 | NPC'nin tepkisi ve bool borcu | [gun-09](plan/gun-09-etkisizlestirme.md) | ☑ |
| 9.6 | Ortak hedeflenebilirlik yardımcısı | [gun-09](plan/gun-09-etkisizlestirme.md) | ☑ |
| 10.1 | Bakış kilidi | [gun-10](plan/gun-10-execution-kamerasi.md) | ☑ |
| 10.2 | Execution kamerası iskeleti | [gun-10](plan/gun-10-execution-kamerasi.md) | ☑ |
| 10.3 | Travel motoru ve GA bağlantısı | [gun-10](plan/gun-10-execution-kamerasi.md) | ☑ |
| 10.4 | Kamera varınca saldırı | [gun-10](plan/gun-10-execution-kamerasi.md) | ◐ |
| 10.4.1 | Kılıç ve saldırı animasyonu | [gun-10](plan/gun-10-execution-kamerasi.md#1041-kılıç-ve-saldırı-animasyonu) | ◐ |
| 10.4.2 | NPC hasar animasyonu ve ragdoll | [gun-10](plan/gun-10-execution-kamerasi.md#1042-npc-hit-reaction) | ◐ |
| 10.4.3 | Havada Focus test parkuru | [gun-10](plan/gun-10-execution-kamerasi.md#1043-havada-focus) | ◐ |
| 10.5 | Aday açılar (engel ve görüş) | [gun-10](plan/gun-10-execution-kamerasi.md) | ☐ |
| 10.6 | Dönüş ve hard cut yedeği | [gun-10](plan/gun-10-execution-kamerasi.md) | ☐ |
| 10.7 | MVP testi ve video | [gun-10](plan/gun-10-execution-kamerasi.md) | ☐ |
| 11.1 | Yön tutarlılığı (180° kuralı) | [gun-11](plan/gun-11-kamera-cilasi.md) | ☐ |
| 11.2 | Focus giriş/çıkış kamerası | [gun-11](plan/gun-11-kamera-cilasi.md) | ☐ |
| 11.3 | Ayar turu | [gun-11](plan/gun-11-kamera-cilasi.md) | ☐ |
| 12.1 | FindSafeAttackLocation | [gun-12](plan/gun-12-guvenli-teleport.md) | ☐ |
| 12.2 | Teleport bu noktayı kullanır | [gun-12](plan/gun-12-guvenli-teleport.md) | ☐ |
| 13.1 | Tag abonelik yardımcısı | [gun-13](plan/gun-13-edge-case-ve-freeze.md) | ☐ |
| 13.2 | Kapsülleme turu | [gun-13](plan/gun-13-edge-case-ve-freeze.md) | ☐ |
| 13.3 | Edge case testleri | [gun-13](plan/gun-13-edge-case-ve-freeze.md) | ☐ |
| 13.4 | Log temizliği | [gun-13](plan/gun-13-edge-case-ve-freeze.md) | ☐ |
| 13.5 | Feature freeze + packaging | [gun-13](plan/gun-13-edge-case-ve-freeze.md) | ☐ |
| S | Son günler (21 ile 24 Aralık) | [son-gunler](plan/son-gunler.md) | ☐ |

## 5. Kesme önceliği (zaman yetmezse)

| Öncelik | Adımlar |
|---|---|
| MUST | Gün 9 tamamı, 10.1 ile 10.4, 10.7 |
| SHOULD | 10.5, 10.6, 13.5 (packaging) |
| COULD | Gün 12, 13.1 ile 13.2 |
| İLK KESİLECEK | Gün 11 |

## 6. "Tamamlandı" tanımı (Definition of Done)

Bir adım ancak şunların hepsi doğruysa ☑ olur:
- Build temiz (editör kapalıyken).
- Adım dosyasındaki kabul testlerinin hepsi geçti.
- STATUS.md güncel (adım ☑, varsa DEBT notu).
- Commit atıldı (conventional commit).
- Kullanıcı yazılan kodu açıklayabiliyor.
