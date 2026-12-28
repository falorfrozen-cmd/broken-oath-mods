# Broken Oath Plus 0.8.0

Broken Oath (playtest) **çevrim dışı kahramanları** için 44 seçenek; Mod Loader'ın F7
panelinde tek bir sekmede. **Broken Oath Mod Loader** gerekir.

## 0.8.0'da yenilikler (Patch 127-129)

- Onarıldı: taş düşmesi, sigil düşmesi (haritanın ödül çizelgesindeki sigil payı da), özüt küresi
  çekim alanı, leech oranı, Dragonling puanı (artık seçenek açıkken geçerli) ve yavaş çekimi kapatma
  (boss ölünce oyunu artık dondurmuyor).
- Oyun artık kullanmadığı için kaldırıldı: Rivenstone şansı ve atlasta ölmeden bitirme şartı.
- Dönen yetenek seçeneği yalnızca görseldir; adı "efekt boyutu sınırı olmasın" oldu.
- Canavar canı, canavar hasarı ve canavar yoğunluğu yeniden çalışıyor. Canavar canı, hasarı ve altın
  için mod, seçenek x1 değilken oyunun birer fonksiyonunu bellekte yamalar, sonra geri koyar.
  Canavarın canı ona ilk vuruşta değişir.
- Yetenek mana maliyeti, her harcamanın bir kısmını geri verir (kullanmak için tam maliyet gerekir).
- Can ve mana yenilenmesi, rune ve soket düşmesi ile zanaat altını ve "sigil kırılmasın"
  yeniden çalışıyor.
- Eşya düşmesi ve nadirlik her rupture'a ekleniyor.
- Oyun kaldırdığı için gizlendi: primal unique şansı, bölge direnç cezası, temel saldırıda
  mana. Oyunun yeni savaş çekirdeği bu sayıları tuttuğu için şunlar da gizlendi: yetenek
  bekleme süreleri ve kanal yeteneğinde hareket hızı. Sigil artık yalnızca Strongbox'lardan düşüyor.

Sekmeler: **Gelişim** (XP, taş XP, cezalar, sıfırlama, taş şartları), **Ganimet & Zanaat**
(düşme, nadirlik, pity, taşlar, rune'lar, altın, malzeme, sınırsız Forge
Potential, rune işleme altını), **Kahraman** (hareket, atılma bekleme süresi, Storm Whirl efektinde boyut sınırı yok, mana, yenilenme,
enerji kalkanı, leech, dirençler), **Düşmanlar** (canavar can/hasar, boss öfkesi ve
hazırlık süresi), **Oyun sonu** (rupture ilerlemesi, yoğunluk, özüt küreleri, sigiller,
endgame para birimleri, Rivenstone miktarı, Dragonling ve Atlas puanları, Yerleşimci Arabası 1 altın yenileme ve fiyatlar),
**Efektler** (ekran sarsıntısı, hit-stop, yavaş çekim). Arama kutusu, sekme başına
sıfırlama, varsayılana dönmek için değere sağ tık.

Çevrim içi kahramanlar asla etkilenmez ve hiçbir oyun dosyası değişmez; bir seçenek ya da
mod kapanınca her değer geri gelir. Sınırsız Forge Potential eşyaların kendisini
doldurur; doldurulan eşyalar öyle kalır.

## Kurulum
1. Broken Oath Mod Loader'ı kur.
2. Bu arşivi oyun klasörüne çıkar (Asteroid launcher:
   `%LOCALAPPDATA%\Asteroid Games\Broken Oath`; Steam: `Broken Oath Playtest`)
   (`BrokenOath\Binaries\Win64\Mods\BrokenOathPlus\BrokenOathPlus.dll` oluşmalı).
3. Oyunda, çevrim dışı bir kahramanla: **F7** → **Modlar** → **Broken Oath Plus** ve
   **Native koda izin ver**'i işaretle.

## Kaldırma
Modlar sekmesinden kapat ve `BrokenOath\Binaries\Win64\Mods\BrokenOathPlus` klasörünü sil.

## Notlar
* Ganimet ve kural değişiklikleri yeni düşen eşyalara uygulanır; rupture ilerlemesi ve yoğunluk bir sonraki rupture'dan itibaren.
* Büyük çarpanlar kullanıyorsan oyunda *Ayarlar → Oyun verilerini çevrim içi paylaş*'ı kapatmayı düşün.
* Kayıt: `Mods\BrokenOathPlus\BrokenOathPlus.log`. Dear ImGui (MIT lisansı) kullanır.
* Kaynak kod (MIT lisansı): https://github.com/falorfrozen-cmd/broken-oath-mods
