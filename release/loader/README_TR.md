# Broken Oath Mod Loader 1.0.1

**Broken Oath** (playtest) için mod yükleyici ve oyun içi mod menüsü.
Paneli açmak için oyunda **F7**'ye bas.

**Yalnızca çevrim dışı kahramanlar.** Modlar yalnızca çevrim dışı bir kahramanla
oynarken çalışır (tek başına ya da çevrim dışı ortak oyun). Ana menüde ya da çevrim içi
bir kahramanla (ladder, oyuncu pazarı, çevrim içi ligler) bütün modlar kapanır ve oyun
kendi değerlerine döner. Hiçbir oyun dosyası değişmez.

* Tek dosya (`dwmapi.dll`). Başka araç gerekmez.
* Modlar `BrokenOath\Binaries\Win64\Mods\` içindeki klasörlerdir. **Modlar** sekmesinden
  açılıp kapanır; ayarları da orada görünür.
* Çöken bir mod kapatılır, oyun çökmez.
* Panel oyunun odağını almaz ve oyunun ekranında kalır.
* English, Türkçe, Français, Deutsch, العربية, 繁體中文, 简体中文 (Ayarlar sekmesi).
* Geliştirici sekmesi: mod yapanlar için çalışan oyunu canlı inceleyen bir araç.

## Kurulum
Arşivi oyun klasörüne çıkar (Asteroid launcher: `%LOCALAPPDATA%\Asteroid Games\Broken Oath`,
Steam: `Broken Oath Playtest`) (`BrokenOath\Binaries\Win64\dwmapi.dll`
oluşmalı). Oyunu başlat, çevrim dışı bir kahramanla gir ve **F7**'ye bas.

## Mod kurmak
Modun klasörünü `BrokenOath\Binaries\Win64\Mods\` içine koy, oyunu başlat (ya da
**Modları yeniden yükle**'ye bas) ve **Modlar** sekmesinden aç. Program dosyası (eklenti
DLL'i) içeren modlar için **Native koda izin ver**'i de işaretle — yalnızca güvendiğin
modlar için.

## Kaldırma
`BrokenOath\Binaries\Win64\` içinden `dwmapi.dll`'i sil (istersen `Mods` ve
`BrokenOathModLoader` klasörlerini, `BOMod.ini` ve `BOMod.log` dosyalarını da).

## Mod yapmak
`docs\MODDING.md` eklentileri (`sdk\dml_plugin.h`), çevrim dışı kahraman kontrolünü,
Broken Oath'un kurallarını nerede tuttuğunu ve geliştirici komutlarını anlatır.
`Mods\ExamplePlugin` içinde (kapalı) örnek bir eklenti, kaynağı `sdk\example` içinde.

## Notlar
* Broken Oath henüz playtest: bir oyun güncellemesi yükleyicinin dayandığı şeyleri değiştirebilir.
* Sorun olursa `BrokenOath\Binaries\Win64\BOMod.log` dosyasını rapora ekle.
* Dear ImGui (MIT lisansı) kullanır, bkz. `THIRD_PARTY_NOTICES.txt`.
* Kaynak kod (MIT lisansı): https://github.com/falorfrozen-cmd/broken-oath-mods
