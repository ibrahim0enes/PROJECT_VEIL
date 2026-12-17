# PROJECT VEIL: Mülakat Hazırlığı

## 1. Açık Lead soruları

| Soru | Şu anki cevap | Not |
|---|---|---|
| Seçim yöntemi? | Aim + LMB toggle | Alternatif: otomatik en yakın N hedef |
| Max hedef ve menzil? | 5 / 1500 cm | Data-driven (MaxSelectedTargets, Radius) |
| Execution'da karakter normal hızda mı? | Evet (telafi) | CompensateOwnerTags ile tek satırda kapatılabilir |
| Kamera: travel mı cut mı? | Travel (ease-in-out), cut yedek | 9.7b |
| Focus girişinde kamera davranışı? | Henüz yok | Gün 10 adayı |
| Hold mu toggle mı? | Toggle (Q) | Hold: Started/Completed bağlamak yeterli |
| Sıralama: başlangıca göre mi, greedy mi? | Başlangıca göre | BuildTargetQueue'da tek yer |

## 2. Görüşme cümleleri (her sistem için tek cümle)

- **Mimari:** "Durumları GAS tag'leriyle tuttum; ability'ler ve component'ler birbirini tanımadan tag event'lerine tepki veriyor."
- **GA_Focus:** "Focus bir ability; State.Focus tag'i verip Mark event'lerini dinliyor, gerisini tag'e bakan sistemler hallediyor."
- **GA_FocusExecution:** "Execution timer'sız çalışıyor; her adım montage BlendOut'u ve vuruş karesindeki notify event'iyle ilerliyor."
- **Vuruş bileti:** "Tek bir hit dinleyicisi var; CurrentTarget bileti her hedefin tam bir kez etkisizleşmesini garanti ediyor."
- **Time dilation:** "Global zamanı tek bir component yönetiyor; Execution'da oyuncuya ters oranda CustomTimeDilation verip dünyayı yavaş, oyuncuyu normal tutuyorum."
- **Targeting:** "Hedeflenebilirlik kuralı tek bir static fonksiyonda; seçim, budama ve execution kuyruğu aynı kuralı kullanıyor."
- **NPC:** "NPC'yi bir GameplayEffect ile etkisizleştiriyorum; NPC sadece State.Neutralized tag'ine tepki veriyor, kimse onu doğrudan çağırmıyor."
- **AnimNotify:** "Genel bir Send Gameplay Event notify'ı yazdım, animasyon zamanlamasını GAS'a event olarak taşıyor."
- **HUD:** "HUD, TargetingComponent'in delegate'lerini dinleyen pool'lu bir C++ widget; NPC başına widget yok."
- **Kamera:** "Execution kamerası ayrı bir CameraComponent; slow-mo'dan etkilenmesin diye gerçek delta time ile kendi travel'ını yapıyor, engine blend'lerini bilerek kullanmadım."

## 3. Muhtemel 10 soru ve kısa cevaplar

1. **Neden GAS?**
   Lead istedi; ayrıca tag tabanlı durum yönetimi, ability aktivasyon kuralları (Required/Blocked/Cancel tags) ve GameplayEffect'ler bu mekaniği kod yazmadan koordine ediyor.

2. **InstancedPerExecution neden?**
   Ability durum tutuyor (kuyruk, index, bilet). Her aktivasyonda temiz bir instance, EndAbility'de elle reset de var.

3. **CanActivateAbility'de neden member kullanmıyorsun?**
   CDO üzerinde çalışır, instance yok. Bu yüzden `FindTargetingComponent` static ve sadece ActorInfo'dan okuyor.

4. **Slow-mo'da timer neden kullanmadın?**
   Timer global time dilation ile ölçeklenir; 0.1'de 10 kat uzar. İlerlemeyi telafili oyuncunun animasyonuna bağladım.

5. **Bir hedef execution sırasında ölürse/geçersizleşirse?**
   Kuyruk TWeakObjectPtr; ProcessNextTarget her adımda `IsActorTargetable` ile kontrol edip atlıyor.

6. **Notify gelmezse ne olur?**
   BlendOut'ta bilet hâlâ duruyorsa Warning basılır ve sıradaki hedefe geçilir; sekans kilitlenmez.

7. **Neden SetViewTargetWithBlend kullanmadın?**
   PlayerCameraManager global time dilation'dan etkileniyor; slow-mo'da blend süresi kontrolden çıkıyor. Kendi kameram gerçek delta time kullanıyor.

8. **Delegate'leri nasıl temizliyorsun?**
   Tag event handle'larını saklayıp EndPlay'de Unregister ediyorum; widget dynamic delegate'lerini NativeDestruct'ta RemoveDynamic ile. Super her zaman en sonda.

9. **Multiplayer'a nasıl taşırsın?**
   ASC'yi PlayerState'e almak, time dilation'ı yerel yapmak (global dilation sunucu genelidir), teleport ve GE uygulamasını server authority'de tutmak, kamera tamamen client tarafı.

10. **En büyük teknik borç ne?**
    Tag abonelik kodu dört yerde tekrar ediyor (ortak yardımcı planlı) ve teleport noktası henüz duvar/NPC kontrolü yapmıyor (NavMesh projection + capsule overlap planlı).
