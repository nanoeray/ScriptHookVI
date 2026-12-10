# ScriptHookVI

[English](../README.md) · **Türkçe** · [Deutsch](README.de.md) · [Español](README.es.md) · [Русский](README.ru.md)

[![build](https://github.com/nanoeray/ScriptHookVI/actions/workflows/build.yml/badge.svg)](https://github.com/nanoeray/ScriptHookVI/actions/workflows/build.yml)
[![release](https://img.shields.io/github/v/release/nanoeray/ScriptHookVI?include_prereleases)](https://github.com/nanoeray/ScriptHookVI/releases)
[![license: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](../LICENSE)

> Bu çeviri İngilizce README'den yapılmıştır; çelişki olursa İngilizce sürüm geçerlidir.

ScriptHookVI, Windows'ta **darner** veya **larp** çalışma ortamı (ikisi de test edildi ve destekleniyor) altında çalışan **GTA VI** (Xbox oyun sürümü **930.048.020**)
için bir script hook'tur. GTA V'teki ScriptHookV gibi çalışır: oyunun script native'lerini çalışma anında bulur,
modlarınızı oyunun kendi script iş parçacığında çalıştırır ve onlara ScriptHookV tarzı bir C++ API sunar
(`scriptRegister`, `WAIT`, `nativeInit` / `nativePush64` / `nativeCall`, `invoke<>` ...).

İlk mod olarak **NativeTrainerVI** ile birlikte gelir: İngilizce, Türkçe, Almanca, İspanyolca ve Rusça
dillerinde kullanılabilen, oyun içi bir trainer menüsü (F4).

> 👩‍💻 **Mod mu yazıyorsunuz?** **[Mod geliştirici rehberini (docs/DEVELOPING.md)](DEVELOPING.md)** okuyun.

---

## İçindekiler

- [Durum ve sınırlamalar](#durum-ve-sınırlamalar)
- [Kurulum](#kurulum)
- [Kaldırma](#kaldırma)
- [Başka modları kurmak: `mods\<ModName>\` kuralı](#başka-modları-kurmak-modsmodname-kuralı)
- [Trainer (NativeTrainerVI)](#trainer-nativetrainervi)
- [Yapılandırma](#yapılandırma)
- [Sorun giderme](#sorun-giderme)
- [Kaynaktan derleme](#kaynaktan-derleme)
- [Nasıl çalışır](#nasıl-çalışır)
- [Emeği geçenler ve sorumluluk reddi](#emeği-geçenler-ve-sorumluluk-reddi)

## Durum ve sınırlamalar

Bu, topluluk tarafından yapılmış, erken aşamadaki bir projedir. Lütfen kurmadan önce bu bölümü okuyun.

| Alan | Durum |
| --- | --- |
| Native bulma, script tick, fiber'lar, mod yükleme | Çalışıyor. Native tablosu çalışma anında oyunun kodundan okunur; diskteki hiçbir şey değiştirilmez. |
| Oyuncu: can, konum, ışınlanma | Çalışıyor. *Yere ışınlan* sayfasında 7 sabit nokta ve konumunu oyunun kendisinin çalışma anında bulduğu 32 adlandırılmış yer var (oyunun konum vermediği yer bildirilir, hiçbir şey olmaz). |
| Aranma seviyesi: okuma, sıfırlama, "hiç aranma" | Çalışıyor. Seviyeyi yükseltmek (+1 yıldız, 5 yıldız) **deneyseldir**. |
| Oyun saati | Çalışıyor: saati okuma ve 00:00 / 06:00 / 12:00 / 18:00 yapma. |
| Araç çıkarma (spawn) | Çalışıyor (oyunda doğrulandı). *Araç çağır* sayfası 930.048.020 oyun sürümündeki 319 araç çeşidinin hepsini listeler ve seçileni 6 m önüne koyar. Oyunun dahili oluşturma isteğini yalnızca bu sürümde geçerli sabit adreslerden kullanır: adresler önce kontrol edilir, başka bir sürümde hiçbir şey istenmez. |
| Ölümsüzlük, sınırsız dayanıklılık ve nefes, sınırsız focus, sınırsız zırh, sınırsız mermi | Çalışıyor. Zırh yalnızca bir zırh giyiliyken dolu tutulabilir. Sınırsız mermi şarjörü değil taşınan mermiyi dolu tutar; bu mermi envanterinin parçasıdır, yani kayda yazılır. |
| Serbest hareket (uçuş modu), ışınlanma silahı, araç silahı | Çalışıyor. Silahlar fareye tepki verir (sağ tuş basılıyken sol tık); gamepad tetiklemez. |
| Oyuncu modeli | **Deneysel, oyunda henüz doğrulanmadı.** Liste oyunun kendi ped tanımlarından okunur; yalnızca bir kısmının adı bilinir, kalanı etiketleri ve kimliğiyle gösterilir. Başka bir modelle oynarken oyun hangi hikâye karakterinin etkin olduğunu bilmez: kaydetmeden ya da göreve başlamadan önce kendi karakterine dön. |
| Silah verme | **Oyunun taşıma sınırına kadar çalışıyor** (oyunda doğrulandı). *Silah ver* sayfasında 95 silah var. Oyunun kendi taşıma kuralları yine geçerli (örneğin yalnızca iki uzun silah): dolu bir slot için istenen silah reddedilir ve bunu aşmanın bir yolu henüz bilinmiyor. Araç çıkarma gibi, önce kontrol edilen ve yalnızca 930.048.020 oyun sürümünde çalışan sabit adreslerdeki dahili oyun fonksiyonlarını kullanır. |
| Script global'leri (`getGlobalPtr`) | Yok; `nullptr` döndürür. |

Bilinmesi gerekenler:

- **Native adları geçicidir.** GTA VI'nın native hash'leri hiçbir açık veritabanıyla eşleşmiyor. Burada
  kullanılan adlar (`PLAYER_PED_ID`, `GET_PED_WANTED_LEVEL`, `GET_VEHICLE_MODEL_FROM_SPEC` ...) oyunun neyi
  çağırdığı izlendikten sonra bu proje tarafından verildi; bazıları yanlış olabilir ve ileride adları
  değişebilir.
- **930.048.020 oyun sürümüne bağlıdır.** Hash'ler ve birkaç sabit adres bu sürümden alınmıştır. Başka bir
  sürüm özelliklerin bir kısmını ya da tamamını bozabilir.
- Yalnızca tek oyunculu kullanım içindir. Başka oyuncuları etkileyebileceği hiçbir yerde kullanmayın.

## Desteklenen çalışma ortamları

| Çalışma ortamı | Durum | Yükleyici |
| --- | --- | --- |
| **darner** | ✅ test edildi, çalışıyor | oyun klasöründe `xinput1_4.dll` |
| **[larp](https://github.com/larpcity/larp)** (v1.2.3 ile test edildi) | ✅ test edildi, çalışıyor | `larp.exe`'nin yanında `winmm.dll` |

Script hook'un kendisi (`ScriptHookVI.dll`), modlar ve ayarlar ikisinde de aynıdır; yalnızca küçük yükleyici
farklıdır. İki yükleyici aynı anda kurulu olabilir.

## Kurulum

1. [Releases](https://github.com/nanoeray/ScriptHookVI/releases) sayfasından `ScriptHookVI-<version>.zip` dosyasını indirin.
2. **Her şeyi** oyun klasörüne, yani oyunun `.exe` dosyasının bulunduğu klasöre çıkarın (darner'da
   `darner.exe` de buradadır). Sonuçta şunlar olmalı:

   ```
   <game>\xinput1_4.dll                              loader for darner (passes XInput through to Windows)
   <game>\ScriptHookVI.dll                           the script hook
   <game>\mods\ScriptHookVI\ScriptHookVI.ini         settings
   <game>\mods\NativeTrainerVI\NativeTrainerVI.asi   the trainer mod
   <game>\larp\winmm.dll                             loader for larp (see step 3)
   ```

3. **Yalnızca larp:** `<game>\larp\winmm.dll` dosyasını `larp.exe`'nin yanına (larp'ın `bin` klasörüne)
   taşıyın. darner kullanıyorsanız bu adımı atlayın.
4. Oyunu her zamanki gibi başlatın. Birkaç saniye sonra sol üst köşede *"ScriptHookVI yüklendi · trainer
   menüsü: F4"* satırı görünür. Trainer, oyun dünyasına girdiğinizde çalışır.

`xinput1_4.dll`, `darner.exe`'nin açılışta zaten yüklediği küçük bir vekil dosyadır; her XInput çağrısını
Windows'un kendi `xinput1_4.dll`'ine iletir ve `ScriptHookVI.dll`'i yükler. `winmm.dll` aynı işi larp için
yapar: larp, `larp.exe`'nin yanına konan `winmm.dll`'i mod olarak yükler; bu dosya her çağrıyı Windows'un
kendi `winmm.dll`'ine iletir ve `ScriptHookVI.dll`'i oyun klasöründen yükler. Hiçbir oyun dosyası değiştirilmez
ya da üzerine yazılmaz.

## Kaldırma

`<game>\xinput1_4.dll` dosyasını (darner) ya da `larp.exe`'nin yanındaki `winmm.dll` dosyasını (larp) silin.
Tek başına bu, her şeyi devre dışı bırakır. Tamamen kaldırmak için
`<game>\ScriptHookVI.dll` dosyasını ve `<game>\mods` klasörünü de silin.

## Başka modları kurmak: `mods\<ModName>\` kuralı

Her mod, `mods` altında **kendi klasöründe** durur:

```
<game>\mods\<ModName>\<ModName>.asi
<game>\mods\<ModName>\(the mod's own settings, logs, data)
```

- Bir mod klasörünün doğrudan içindeki her `.asi` yüklenir.
- **Ortada duran `.asi` dosyaları bilerek reddedilir** — ister oyun klasöründe ister doğrudan `mods\` içinde
  olsun. Log'da `NOT loaded: X.asi lies loose ...` yazar. Böylece her modun dosyaları bir arada kalır ve bir
  modu kaldırmak, klasörünü silmek kadar kolay olur.
- Bir modu silmeden kapatmak için klasörünün adını `_` ile başlayacak şekilde değiştirin (örneğin
  `mods\_NativeTrainerVI`).
- `mods\ScriptHookVI\` hook'un kendisine aittir (ayarlar, log, trace dosyaları, `natives.ini`).

## Trainer (NativeTrainerVI)

<p align="center">
  <img src="images/menu-main.png" width="250" alt="NativeTrainerVI: main menu">
  <img src="images/menu-player.png" width="250" alt="NativeTrainerVI: player page">
  <img src="images/menu-vehicles.png" width="250" alt="NativeTrainerVI: vehicle list">
</p>
<p align="center">
  <img src="images/menu-movement.png" width="250" alt="NativeTrainerVI: movement page">
  <img src="images/menu-weapons.png" width="250" alt="NativeTrainerVI: weapon list">
</p>

| Tuş | İşlev |
| --- | --- |
| `F4` | menüyü aç / kapat |
| `Num8` / `Num2` veya `↑` / `↓` | gezin |
| `Num5` veya `Enter` | seç |
| `Num-`, `Num0` veya `Backspace` | geri |
| `Num4` / `Num6` veya `←` / `→` | değeri değiştir (uçuş hızı) |
| `Num*` | uçuş modunu aç / kapat |
| `PgUp` / `PgDn` | uzun listelerde sayfa yukarı / aşağı (kaydırmak için `↑` / `↓` basılı tut) |

Sayfalar: **Oyuncu** (can bilgisi, canı doldur, canı sürekli dolu tut, ölümsüzlük), **Aranma** (göster,
sıfırla, hiç aranma, +1 yıldız, 5 yıldız), **Işınlanma** (konumu göster / kaydet / kayıtlı konuma dön,
5 metre ileri, 3 metre yukarı), **Yere ışınlan** (7 sabit nokta, 32 adlandırılmış yer), **Dünya** (oyun saatini göster, 00/06/12/18 yap), **Araç çağır** (319 araç, kaydırmalı liste), **Silah ver** (95 silah), **Kayıt** (native bulmak için 1–10 numaralı işaretler, bkz. [geliştirici rehberi](DEVELOPING.md#discovering-new-natives)) ve
**Tanılama** (çekirdek durumu, native eşlemelerini yeniden oku).

0.9 ile gelenler: **Hareket** (serbest hareket / uçuş modu: `W` `A` `S` `D` kameranın yönünde, `Space` yukarı,
`Ctrl` aşağı, `Shift` hızlı, `Alt` yavaş; içinde oturduğun aracı da uçurur), **Oyuncu** sayfasına sınırsız
dayanıklılık ve nefes, sınırsız zırh ve sınırsız mermi eklendi, **Silah ver** sayfasının başında *ışınlanma
silahı* (nişan al, tıkla: nişan aldığın noktaya gidersin) ve *araç silahı* (en son çağırdığın aracı fırlatır)
var, **Araç çağır** seni yeni araca oturtabilir ve **Oyuncu modeli** (deneysel) başka bir ped olarak oynamanı sağlar.

Yukarıdaki görseller oyun olmadan `tools\preview` ile üretilir (oyunun yerine geçen bir pencere ve sahte bir
`ScriptHookVI.dll`); menü böylece her dilde denetlenip görüntülenebilir.

Native'leri henüz bilinmeyen bir öğe *eşlenmedi* olarak gösterilir ve hiçbir şey yapmaz. Menü, oyunun
üzerinde tıklamaları geçiren küçük bir pencerede çizilir; yalnızca oyun penceresi odaktayken görünür.

## Yapılandırma

`<game>\mods\ScriptHookVI\ScriptHookVI.ini` (yoksa varsayılan değerlerle oluşturulur, oyun başlarken okunur):

| Anahtar (`[core]`) | Varsayılan | Anlamı |
| --- | --- | --- |
| `language` | `auto` | Trainer'ın ve `shviLanguage()` kullanan modların dili: `auto` (Windows görüntü dili), `en`, `tr`, `de`, `es`, `ru`. Bunların dışındaki her değerde İngilizceye dönülür. |
| `trace` | `1` | `ScriptHookVI_trace.tsv` ve `ScriptHookVI_events.tsv` dosyalarını yazar (oyunun script'lerinin hangi native'leri hangi argümanlarla çağırdığı). |
| `trace_returns` | `1` | İzlenen her native'in ne döndürdüğünü de kaydeder. |
| `trace_minutes` | `60` | Script tick kurulduktan sonra taramanın ne kadar süre devam edeceği. |
| `tick_native` | `0` | Script tick için hook'lanacak native'in hash'i (hex); `0` = otomatik seç. |
| `min_tick_ms` | `4` | İki script tick arasındaki en küçük aralık, ms cinsinden. |
| `load_asi` | `1` | `0` = hiçbir mod yüklenmez. |

`<game>\mods\ScriptHookVI\natives.ini`, ortak ad → hash tablosunu tutar (`[natives]`, hex olarak `NAME=HASH`).
Bir modun istediği her adla otomatik olarak doldurulur (`0` = henüz bilinmiyor). Buraya kayıt ekleyebilir ya da
mevcut kayıtları düzeltebilirsiniz; trainer'daki *Tanılama → Native eşlemelerini yeniden oku* dosyayı yeniden okur.

## Sorun giderme

Hook'un yaptığı her şey **`<game>\mods\ScriptHookVI\ScriptHookVI.log`** dosyasına yazılır (boyutu 1 MB'ı
geçince temizlenir). İşe oradan başlayın.

| Belirti | Neye bakmalı |
| --- | --- |
| Hiç log dosyası yok (darner) | `xinput1_4.dll` ve `ScriptHookVI.dll`, `darner.exe` ile aynı klasörde olmalı. |
| Hiç log dosyası yok (larp) | `winmm.dll`, `larp.exe`'nin yanında; `ScriptHookVI.dll` oyun klasöründe olmalı. larp yükleyiciyi gördüyse `logs\play.log` dosyası `mods  winmm.dll: ...` satırıyla başlar. |
| `no game code after 10 minutes` | İşlem oyunu çalıştırmıyor (ya da bu sürümün okuyamadığı bir oyun sürümünü çalıştırıyor). |
| Menüde *"Script tick henüz çalışmıyor"* yazıyor | Oyun dünyasına girene kadar bekleyin. Log'da `tick hook installed on native ...` görünmeli. Sürekli `no tick for 15 s` yazıyorsa, `tick_native` değerini `ScriptHookVI_trace.tsv` içinden her turda çağrılan bir native olarak ayarlayın. |
| Öğelerde *eşlenmedi* yazıyor | Native'leri bu oyun sürümü için bilinmiyor. `natives.ini`'ye bakın. |
| Bir mod yüklenmiyor | Log'da `NOT loaded` ya da `FAILED to load` arayın. Modlar `mods\<ModName>\` içinde olmalı. |
| Bir mod durdu | Log'da `crash: ...` satırları ve `script ... crashed`: o script durduruldu, oyun çalışmaya devam ediyor. Bu satırları modun yapımcısına gönderin. |
| Menü görünmüyor | Overlay yalnızca oyun penceresi öndeyken gösterilir. |

Bir sorun bildirirken `ScriptHookVI.log` dosyasını ekleyin ve hangi oyun sürümünü çalıştırdığınızı belirtin.

## Kaynaktan derleme

Gereksinimler: Windows 10/11 x64 ve *Desktop development with C++* iş yükü kurulu **Visual Studio 2022** ya da
**Build Tools for Visual Studio 2022**.

```bat
git clone https://github.com/nanoeray/ScriptHookVI.git
cd ScriptHookVI
build.bat test
test\run_selftest.bat
```

`build.bat`, Visual Studio'yu `vswhere` ile bulur ya da o an açık olan Developer Prompt'un derleyicisini
kullanır. Çıktı `out\` klasörüne gider: `ScriptHookVI.dll`, `ScriptHookVI.lib`, `xinput1_4.dll`,
`winmm\winmm.dll`, `NativeTrainerVI.asi`, `HelloVI.asi`, `test` ile ayrıca `fake_game.exe` ve `scan_test.exe`.

`test\run_selftest.bat`, çekirdeği `fake_game.exe`'ye yükler — bu, tıpkı oyundakiler gibi oluşturulmuş 2000
handler içeren vekil bir "oyun"dur — ve taramayı, survey'i, tick hook'unu, fiber'ları ve `nativeCall`'ı test
eder (çıkış kodu 0 = başarılı). Hiçbir oyun dosyası gerekmez. Sürüm zip'lerini oluşturmak için:
`tools\package.ps1 -Version vX.Y.Z`.

Her şey statik C çalışma zamanıyla (`/MT`) derlenir — nedenini
[geliştirici rehberinde](DEVELOPING.md#why-mt-is-required) bulabilirsiniz.

Sürekli entegrasyon (CI), her push'u ve pull request'i derler ve self-test'ten geçirir; bir `v*` etiketi push
edildiğinde sürüm zip'leri derlenir ve bir GitHub release yayımlanır.

Depo yapısı:

```
src/          core (ScriptHookVI.dll) and the two loaders (xinput1_4.dll for darner, winmm.dll for larp)
sdk/main.h    the mod SDK header
trainer/      NativeTrainerVI (lang.h holds all its texts)
examples/     HelloVI, a minimal example mod
test/         stand-in game and offline scanner test
tools/        packaging script
docs/         translated READMEs, developer guide, release notes
```

## Nasıl çalışır

1. `darner.exe` (bizim) `xinput1_4.dll`'imizi, `larp.exe` ise (bizim) `winmm.dll`'imizi yükler; ikisi de
   `ScriptHookVI.dll`'i yükler.
2. Çekirdek, oyunun kodu (`darner-image-*.dll` ya da `larp-image-*.dll`) belleğe eşlenene kadar bekler ve native handler'larını bulmak
   için onu tarar. Her handler kendi 64 bit hash'ini taşır, bu yüzden hash → handler tablosu doğrudan koddan
   okunur.
3. Bir süre boyunca oyunun script'lerinin hangi native'leri çağırdığını kaydeder (handler girişlerine tek
   seferlik breakpoint'ler) — native'ler bu şekilde tespit edilir — ve her karede çağrılan birini seçer.
4. O native'e küçük bir detour eklenir: **script tick**. Her tick'te kayıtlı mod script'leri, her biri kendi
   fiber'ında olmak üzere, oyunun script iş parçacığında çalışır — ScriptHookV ile aynı model.
5. Modlar `mods\<ModName>\` içinden yüklenir ve native'leri dışa aktarılan API üzerinden çağırır.

## Emeği geçenler ve sorumluluk reddi

- Alexander Blade'in ScriptHookV'sinden ve
  [ScriptHookVDotNet](https://github.com/scripthookvdotnet/scripthookvdotnet)'ten esinlenilmiştir. İkisinden
  de hiçbir kod kullanılmamıştır.
- [MIT Lisansı](../LICENSE) ile lisanslanmıştır.

**ScriptHookVI, resmî olmayan, hayranlar tarafından yapılmış bir projedir.** Rockstar Games, Take-Two
Interactive veya Microsoft ile hiçbir bağlantısı yoktur; bu şirketler tarafından onaylanmamıştır ve
desteklenmemektedir. *Grand Theft Auto* ve *GTA*, sahiplerinin ticari markalarıdır. Bu depo **hiçbir oyun
kodu, oyun verisi veya oyun içeriği (asset) içermez**: hook, ihtiyaç duyduğu şeyleri çalışma anında çalışan
oyunun belleğinden okur. Oyunun yasal yollarla edinilmiş kendi kopyanıza sahip olmanız gerekir. Kullanım
riski size aittir; yazarlar herhangi bir hasar, yasaklanma (ban) veya kayıp kayıt dosyası için hiçbir
sorumluluk kabul etmez.
