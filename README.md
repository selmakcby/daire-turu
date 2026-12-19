# daire-turu

Bir dairenin kat planını tek bir `plan.json` dosyasına yazarsın; bu program ondan 20 saniyelik
beyaz bir 3D maket videosu üretir. Bu maket videosunu bir video modeline verdiğinde aynı duvarlar,
aynı eşyalar ve aynı kamera yoluyla gerçek, döşenmiş bir daire filmine dönüşür.

## Kimler için

- **Emlakçılar:** henüz çekimi yapılmamış ya da boş bir dairenin tanıtım videosu.
- **Mimarlık öğrencileri:** bir kat planını hızlıca üç boyutlu ve hareketli göstermek.
- **İç mimarlar:** eşya yerleşimini müşteriye bir tur halinde göstermek.

Kod bilmen gerekmez. Repoyu kendi yapay zeka ajanına (Claude vb.) verip çalıştırmasını
isteyebilirsin.

## Nasıl çalışır (3 adım)

1. **plan.json:** odalar, kapılar, pencereler, balkon, eşyalar ve kamera yolu metre cinsinden yazılır.
2. **Maket videosu:** program planı okur, beyaz maketi kurar ve iki planlı bir video çizer:
   - Plan 1 (8 sn): çatısı kaldırılmış dairenin etrafında yukarıdan dönen kamera.
   - Plan 2 (12 sn): içeride göz hizasında, sabit hızla yürüyen kamera.
3. **Video modeli gerçeğe çevirir:** maket videosunu bir video modelinin "video edit"
   (videodan videoya) özelliğine verirsin (ör. Seedance 2.6). Model duvarları, eşyaları ve
   kamera hareketini korur, malzeme, ışık ve dekor ekler. Prompt'lar için bkz. [Prompt'lar](#promptlar).

## Ajanına ver, çalıştırsın

Ajanına şunu söylemen yeterli: *"Bu repoda `./kur-ve-ciz.sh` komutunu çalıştır ve sonucu göster."*

```bash
./kur-ve-ciz.sh                              # kökteki plan.json'ı çizer
./kur-ve-ciz.sh ornekler/1+1-55m2.json       # başka bir planı çizer
```

Gereksinimler (başka hiçbir şey kurulmaz):

- Bir **C++17 derleyicisi:** `g++` ya da `clang++` (macOS'ta Xcode komut satırı araçları).
- **ffmpeg** (içinde `ffprobe` ve H.264 / libx264 kodlayıcısı olan sürüm).

Komut sırasıyla şunları yapar:

1. Programı derler (`build/daire-turu`, birkaç saniye).
2. Planı çizer, `cikti/daire-maket.mp4` (1280x720, 24 fps, 480 kare, 20 sn).
3. Videodan 6 kare seçip kontrol föyü yapar: `cikti/foy.jpg`.
4. Videonun özetini yazar (boyut, kare sayısı, süre).

Çizim süresi makineye bağlıdır: güncel bir dizüstünde yaklaşık 1 dakika, tek çekirdekli bir
bulut makinesinde 2-3 dakika. Kareler diske tek tek yazılmaz, doğrudan ffmpeg'e gider.

İleri kullanım (tek planı çizmek, deneme yaparken hızlıdır):

```bash
./build.sh
build/daire-turu --plan plan.json --shot 2 --out cikti/yuruyus.mp4
```

## Kendi dairen için plan.json

Kod değişmez, yalnız `plan.json` değişir. En kolay yol: `ornekler/` içinden dairene en yakın
olanı kopyala ve sayıları değiştir.

**Koordinatlar:** kat planına yukarıdan bak. `x` sağa (doğu), `z` aşağı (güney) büyür,
(0, 0) planın sol üst köşesidir. Birim metre, açı derecedir.

| Alan | Ne işe yarar | Örnek |
|---|---|---|
| `ad` | Planın adı, yalnız senin için | `"Ornek 1+1 daire"` |
| `video` | `genislik`, `yukseklik` (piksel), `fps` | `{ "genislik": 1280, "yukseklik": 720, "fps": 24 }` |
| `duvar` | Duvar `yukseklik` ve `kalinlik` | `{ "yukseklik": 2.7, "kalinlik": 0.15 }` |
| `odalar` | Her oda bir dikdörtgen: `x`, `z` sol üst köşesi, `en` x boyunca, `derinlik` z boyunca. Duvarlar oda kenarlarından kendiliğinden çıkar, ortak kenar tek duvar olur. | `{ "ad": "banyo", "x": 0.0, "z": 6.8, "en": 2.8, "derinlik": 1.8 }` |
| `acikliklar` | Kapı ve pencereler. `x`, `z` açıklığın ortası ve **tam bir oda kenarının üstünde** olmalı. Kapıda `yukseklik`, pencerede `alt` (denizlik) ve `ust`. | `{ "tip": "pencere", "x": 0.0, "z": 2.4, "en": 1.2, "alt": 0.9, "ust": 2.2 }` |
| `balkon` | İsteğe bağlı dikdörtgen. Binaya değmeyen kenarlarına `korkuluk` yüksekliğinde parmaklık konur. Balkon kapısını `acikliklar`a eklemeyi unutma. | `{ "x": 6.4, "z": 0.6, "en": 1.3, "derinlik": 2.2, "korkuluk": 1.0 }` |
| `esyalar` | `tip`, `x`, `z` (eşyanın taban ortası), `en`, `derinlik`, isteğe bağlı `yukseklik` ve `donus` | `{ "tip": "koltuk", "x": 4.9, "z": 3.3, "en": 2.0, "derinlik": 0.9, "donus": 180 }` |
| `planlar` | Kamera planları. Kareler 0'dan başlar, boşluksuz devam eder (`bas` ve `son` dahil). | aşağıya bak |

**Eşya tipleri:** `koltuk`, `sehpa`, `tv_unitesi`, `yemek_masasi`, `calisma_masasi`, `sandalye`,
`tezgah`, `ada`, `buzdolabi`, `yatak`, `gardirop`, `lavabo`, `dus`, `kutu` (genel amaçlı:
ayakkabılık, komodin, çamaşır makinesi vb.).

**`donus`:** eşyanın ön yüzünün baktığı yön. `0` = aşağı (güney), `90` = sağa (doğu),
`180` = yukarı (kuzey), `270` = sola (batı). Döndürünce `en` ile `derinlik` de döner.

**Kamera planları:**

- `yorunge` (dışarıdan dönüş): `merkez` [x, y, z], `yaricap`, `yukseklik_acisi`,
  `baslangic_acisi`, `donus_acisi`, `"tavan": false`. Açı 0 = kamera doğuda, 90 = güneyde,
  -90 = kuzeyde.
- `yuruyus` (içeride yürüyüş): `yol` = [[x, z], ...] noktaları, `goz_yuksekligi` (1.5),
  `ileri_bakis` (kameranın yolun kaç metre ilerisine baktığı, büyüdükçe dönüşler yumuşar),
  `bakis_egimi` (bakışın ne kadar aşağı eğik olduğu), `"tavan": true`. Hız sabittir.
- `lens`: mm cinsinden (küçük sayı = geniş açı). Örneklerde 28 ve 24.

### Örnek 1: oda eklemek

`odalar` listesine bir satır ekle; yeni oda mevcut odalardan birine kenarından yapışık olmalı.
Örneğin 1+1 planda yatak odasının altına 3.6 x 2.0 m bir çalışma odası:

```json
{ "ad": "calisma_odasi", "x": 2.8, "z": 8.6, "en": 3.6, "derinlik": 2.0 }
```

Odaya girilsin diye ortak duvara (`z` = 8.6, iki odanın ortak kenarı) bir kapı gerekir.
Yatak odasının o duvardaki penceresi artık iç duvarda kalacağı için pencere satırını kapıya çevir:

```json
{ "tip": "kapi", "x": 5.3, "z": 8.6, "en": 0.9, "yukseklik": 2.1 }
```

Yeni odanın dış duvarlarına pencere eklemeyi unutma (ör. `"z": 10.6` üzerinde).

### Örnek 2: eşya taşımak

1+1 planda koltuk satırı:

```json
{ "tip": "koltuk", "x": 4.90, "z": 3.30, "en": 2.0, "derinlik": 0.9, "donus": 180 }
```

`"z": 3.30` değerini `3.60` yaparsan koltuk 30 cm güneye kayar. `"donus": 180` değerini `270`
yaparsan koltuk sola (batıya) bakar.

### Örnek 3: kamera yolunu değiştirmek

1+1 planda yürüyüş yolu:

```json
"yol": [[1.45, 6.2], [1.4, 5.3], [1.45, 4.4], [2.0, 3.6], [2.6, 2.85], [3.1, 2.45], [3.5, 2.38]]
```

Son noktayı `[3.5, 2.38]` yerine `[3.8, 2.2]` yaparsan kamera balkon kapısına biraz daha yaklaşarak
biter. Dönüşleri yumuşak tutmak için köşeye tek nokta koyma; dönüşü iki üç noktaya yay.

**Deneme akışı:** planı değiştir, `build/daire-turu --plan plan.json --shot 2 --out cikti/deneme.mp4`
ile yalnız yürüyüşü çiz, yazdığı denetim satırına bak, sonra `./kur-ve-ciz.sh` ile tamamını çiz
ve `cikti/foy.jpg` föyüne göz at.

## Sık hatalar

| Mesaj | Anlamı | Ne yapmalı |
|---|---|---|
| `UYARI: kamera 0.50 m'den fazla yaklasiyor` | Yürüyüşte kamera bir duvara ya da eşyaya 50 cm'den fazla yaklaşıyor. Video yine üretilir ama video modeli bu karelerde duvarın içinden geçiyormuş gibi görüntü üretebilir. | Denetim satırında en yakın engelin adı yazar (ör. `koltuk`, `duvar`). Yakındaki `yol` noktasını o engelden uzaklaştır. |
| `JSON hatasi, satir N` | Dosyada virgül, parantez ya da tırnak eksik/fazla. | N. satıra ve hemen üstündeki satıra bak. Listenin son öğesinden sonra virgül olmaz. |
| `acikliklar[N] hicbir duvar cizgisinin uzerinde degil` | N. kapı/pencere bir oda kenarına denk gelmiyor (sayım 0'dan başlar). | `x` ya da `z` değerinden biri tam olarak bir oda kenarına eşit olmalı. |
| `bilinmeyen esya tipi` | Listede olmayan bir eşya tipi yazılmış. | Yukarıdaki tip listesinden birini kullan; yoksa `kutu` kullan. |
| `plan N kare araligi hatali` | Kamera planlarının kareleri boşluklu ya da çakışık. | İlk plan `bas: 0`; her planın `bas` değeri bir öncekinin `son` değerinin bir fazlası. |
| `ffmpeg bulunamadi` / `libx264` | ffmpeg kurulu değil ya da H.264 desteği yok. | Linux: `sudo apt-get install ffmpeg`, macOS: `brew install ffmpeg`. |
| `C++ derleyicisi bulunamadi` | Derleyici yok. | Linux: `sudo apt-get install g++`, macOS: `xcode-select --install`. |

Yürüyüş planında program her seferinde kendi denetimini yazar:

```
yol 4.80 m, hiz 0.40 m/sn, en yakin engel 0.58 m (duvar), en hizli donus 16 derece/sn
```

En yakın engel 0.5 m'nin altına inerse `UYARI` satırı gelir. Dönüş hızı ne kadar düşükse yürüyüş o kadar
rahat izlenir (örneklerde 16 ve 31 derece/sn).

## Prompt'lar

Maket videosunu gerçek bir daire filmine çevirirken video modeline vereceğin metinler
[`promptlar/`](promptlar/) klasöründedir. Önce `promptlar/OKU.md` dosyasını oku.

## Dosyalar

```
kur-ve-ciz.sh        tek komut: derle, çiz, föy, özet
build.sh             yalnız derleme (derleyiciyi kendisi seçer)
plan.json            çizilen plan (ornekler/2+1-84m2.json ile aynı)
ornekler/            hazır daire planları
promptlar/           video modeli için prompt'lar
src/                 çizici ve program (C++17, bağımlılıksız)
  main.cpp           kamera planları ve çalıştırma
  plan.*             plan.json okuma ve doğrulama
  maket.*            duvar, zemin, tavan, balkon; kamera yakınlık denetimi
  esyalar.*          eşya tipleri
  palet.h            maket renkleri
  renderer.*         perspektif kamera, z-buffer, kenar yumuşatma
  mesh.*, math3d.h   geometri
  smooth_path.*      yol noktalarından yumuşak, sabit hızlı kamera yolu
  json.*             küçük JSON okuyucu
  video_pipe.*       ffmpeg borusu (H.264)
```

## Lisans

Tüm hakları saklıdır. Ayrıntı için [LICENSE](LICENSE).
