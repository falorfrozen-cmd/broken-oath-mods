# Broken Oath Mod Loader + Broken Oath Plus

**Broken Oath** (playtest, Unreal Engine 5.8, Windows) için iki modun kaynak kodu.
English: [README.md](README.md).

| | Nedir |
|---|---|
| **Broken Oath Mod Loader** | `dwmapi.dll`: oyun içi mod paneli (F7), `mod.json` modları ve yerel eklentiler için yükleyici |
| **Broken Oath Plus** | yükleyicinin eklentisi: 51 seçenek - gelişim (XP, altın, taş XP, malzeme, endgame para birimleri, sınırsız Forge Potential), ganimet (miktar, nadirlik, taş, rune, primal unique, sigil), savaş (yenilenme, mana, bekleme süreleri, direnç, kaçınma, sarsıntı, hit-stop, zorluk), bosslar, rupture'lar (ilerleme, yoğunluk) ve Yerleşimci Arabası (1 altın yenileme, fiyatlar) |

**Yalnızca çevrim dışı kahramanlar.** Modlar sadece yerel kahraman çevrim dışıyken çalışır
(tek başına ya da çevrim dışı ortak oyun). Çevrim içi kahramanlara — liderlik tablosu, oyuncu
pazarı, çevrim içi ligler — asla dokunulmaz: ana menüde ya da çevrim içi kahramanda bütün modlar
kapanır ve oyunun değerleri geri gelir. Hiçbir oyun dosyası değiştirilmez.

Mod yapanlar için: [docs/MODDING.md](docs/MODDING.md) ve [sdk/dml_plugin.h](sdk/dml_plugin.h).

## Kurulum (oyuncular)
1. `dwmapi.dll` dosyasını ve `Mods` klasörünü
   `Broken Oath Playtest\BrokenOath\Binaries\Win64\` içine kopyala.
2. Oyunu başlat, çevrim dışı bir kahramanla gir, **F7**'ye bas.
3. Modlar sekmesinde **Broken Oath Plus**'ı aç ve "Native koda izin ver"i işaretle.

Kaldırmak için: `dwmapi.dll` dosyasını (ve `Mods` klasörünü) sil.

## Derleme
C++ iş yükü kurulu Visual Studio 2022+ ile `build.bat` çalıştır. Çıktılar: `build\dwmapi.dll`
(yükleyici), `build\plus\BrokenOathPlus.dll` (eklenti), `build\plugin\ExamplePlugin.dll` (örnek).

## Notlar
* Üçüncü taraf: [Dear ImGui](https://github.com/ocornut/imgui) v1.92.9b (MIT), `vendor/imgui`.
* Crater Studios ile bağlantısı yoktur. Broken Oath playtest aşamasında ve sık değişiyor;
  yükleyici her şeyi çalışırken bulur ama bir yama yine de bir özelliği bozabilir.

## Lisans
[MIT](LICENSE). Dear ImGui da MIT lisanslıdır ([THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt)).
