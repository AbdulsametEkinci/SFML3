# UI asset ve nine-patch referansı

Bu doküman `Assets/map.ldtk` içindeki top-level `Level_1` UI çalışma
alanının ve `Assets/UI Elements` altındaki ilgili PNG'lerin analizidir.
Amaç, runtime UI koduna geçmeden önce kaynak görsellerin gerçek patch
yapısını, layout ölçülerini ve bar dolum kurallarını sabitlemektir.

## 1. LDtk çalışma alanı

- Referans level: top-level `Level_1`
- Level UID: `2017`
- IID: `3ada60a0-96d0-11f1-b1cb-ddc18d47bbb4`
- Local boyut: `1664 x 1344`
- World konumu: `(0, 1080)`
- Güncel `map.ldtk` içinde top-level instance yaklaşık 9628. satırdadır.
  Satır numarası LDtk her kaydettiğinde değişebileceği için kodda UID veya
  identifier kullanılmalıdır.

Bu level bir runtime world level'ı değil, UI skin/layout çalışma tahtasıdır.
Mevcut `LdtkWorldLoader` ve `RenderSceneBuilder` yalnızca
`levels.front()` kullandığı için bu ikinci level şu anda oyun tarafından
yüklenmez. UI verisini world loader'a eklemek yerine ileride ayrı bir
`UiSkinRegistry` veya `UiReferenceLoader` oluşturulmalıdır.

LDtk layer listesi görselde yukarıdan aşağıya draw priority sırasındadır.
Örneğin `Banner_slots`, `Banner` katmanının; `Bigbar_fill` ise
`Bigbar_base` katmanının üstündedir. Runtime UI ağacında aynı ilişki açıkça
`base -> overlay -> content` şeklinde kurulmalıdır; world Y-sort
kullanılmamalıdır.

### Level_1 içinde doğrulanmış assetler

| LDtk layer | Tileset UID | PNG | PNG boyutu | Tileset tile | LDtk author grid | Referans target | Rol |
|---|---:|---|---:|---:|---:|---:|---|
| `Banner` | 2011 | `UI Elements/UI Elements/Banners/Banner.png` | 448x448 | 64 | 64 | 576x576 | Büyük tiled nine-patch panel |
| `Banner_slots` | 2020 | `UI Elements/UI Elements/Banners/Banner_Slots.png` | 192x192 | 64 | 64 | 320x320 | Banner content backplate'i |
| `Woodtable` | 2021 | `UI Elements/UI Elements/Wood Table/WoodTable.png` | 448x448 | 64 | 64 | 576x576 | Büyük tiled nine-patch panel |
| `Woodtable_slots` | 2022 | `UI Elements/UI Elements/Wood Table/WoodTable_Slots.png` | 192x192 | 64 | 64 | 320x320 | WoodTable content backplate'i |
| `Bigbar_base` | 2025 | `UI Elements/UI Elements/Bars/BigBar_Base.png` | 320x64 | 64 | 64 | 320x64 | Yatay three-patch bar çerçevesi |
| `Bigbar_fill` | 2028 | `UI Elements/UI Elements/Bars/BigBar_Fill.png` | 64x64 | 16 | **1** | 218x64 | Sola bağlı clipped progress fill |
| `Smallbar_base` | 2029 | `UI Elements/UI Elements/Bars/SmallBar_Base.png` | 320x64 | 64 | 64 | 256x64 | Yatay three-patch bar çerçevesi |
| `Smallbar_fill` | 2031 | `UI Elements/UI Elements/Bars/SmallBar_Fill.png` | 64x64 | 16 | **2** | 140x64 | Sola bağlı clipped progress fill |
| `Cursor_04` | 2033 | `UI Elements/UI Elements/Cursors/Cursor_04.png` | 128x128 | 16 | 16 | 192x128 | Dört köşeli selection frame |
| `Regularpaper` | 2039 | `UI Elements/UI Elements/Papers/RegularPaper.png` | 320x320 | 64 | 64 | 320x256 | Küçük tiled nine-patch panel |
| `Specialpaper` | 2041 | `UI Elements/UI Elements/Papers/SpecialPaper.png` | 320x320 | 64 | 64 | 320x256 | Küçük tiled nine-patch panel |
| `Swords` | 2043 | `UI Elements/UI Elements/Swords/Swords.png` | 448x640 | 64 | 64 | 448x128 | Yatay three-patch; ilk varyant |
| `Bigribbons` | 2045 | `UI Elements/UI Elements/Ribbons/BigRibbons.png` | 448x640 | 64 | 64 | 512x128 | Yatay three-patch; ilk varyant |
| `Smallribbons` | 2047 | `UI Elements/UI Elements/Ribbons/SmallRibbons.png` | 320x640 | 64 | 64 | 384x64 | Yatay three-patch; ilk varyant |
| `Bigbluebuttonregular` | 2049 | `UI Elements/UI Elements/Buttons/BigBlueButton_Regular.png` | 320x320 | 64 | 64 | 256x256 | Küçük tiled nine-patch button |

`Entities1` katmanında ayrıca `Barrack` instance'ı vardır. Kaynağı
`Assets/Buildings/Blue Buildings/Barracks.png`, selected source rect'i
`(0,48,192,208)` ve local konumu `(1296,512)`'dir. `Cursor_04` bunun
üzerinde selection/focus frame kullanımını örneklemektedir; Barrack bir UI
skin değildir.

## 2. PNG'ler klasik tek-parça sprite değildir

Ana bulgu budur: birçok kaynak PNG, aralarında şeffaf boşluklar bulunan bir
patch atlasıdır. Örneğin 448x448 `Banner.png` dosyasının ortasındaki her
pixel tek bir panelin devamı değildir. Kullanılan kaynak kolonları
`0, 64, 192, 320, 384`; satırları da aynı şekildedir. `128..191` ve
`256..319` aralıkları bilinçli atlas boşluklarıdır.

Bu nedenle yalnızca şu tarz bir API yeterli değildir:

```cpp
NineSlice(texture, leftBorder, topBorder, rightBorder, bottomBorder);
```

Definition dokuz kaynak rect'i açıkça taşımalıdır. Aksi halde atlas
boşlukları panelin içine çekilir.

Rect gösterimi aşağıda `(x, y, width, height)` biçimindedir.

## 3. Patch sözleşmeleri

### 3.1 LargePanel448: Banner ve WoodTable

Her iki asset aynı geometriyi kullanır:

| Patch | Source rect |
|---|---|
| Top-left | `(0, 0, 128, 128)` |
| Top | `(192, 0, 64, 128)` |
| Top-right | `(320, 0, 128, 128)` |
| Left | `(0, 192, 128, 64)` |
| Center | `(192, 192, 64, 64)` |
| Right | `(320, 192, 128, 64)` |
| Bottom-left | `(0, 320, 128, 128)` |
| Bottom | `(192, 320, 64, 128)` |
| Bottom-right | `(320, 320, 128, 128)` |

- Sabit border: `128 px` dört tarafta.
- Referans target: `576x576`.
- Referans center: `320x320`, yani `5x5` adet 64 px center tile.
- Önerilen mode: edge ve center için `Tile`, son parçada gerekirse clip.
- Tercih edilen ölçü: `256 + 64*n`, `n >= 1`.
- `contentRect = bounds.inset(128, 128, 128, 128)`.

Banner ve WoodTable'ın `_Slots` katmanı referansta tam bu `contentRect`
üzerine `(128,128)` local offset ile oturur.

### 3.2 InnerSlots192: Banner_Slots ve WoodTable_Slots

Bu iki PNG contiguous 3x3 atlas kullanır. Her patch `64x64`'tür:

```text
(0,0)   (64,0)   (128,0)
(0,64)  (64,64)  (128,64)
(0,128) (64,128) (128,128)
```

- Sabit border: `64 px`.
- Referans target: `320x320`.
- Referans center: `192x192`, yani `3x3` tekrar.
- Tercih edilen ölçü: `128 + 64*n`, `n >= 1`.
- Önerilen mode: `Tile`.

`*_Slots.png` dosyaları mantıksal/clickable item slot listesi değildir.
Bunlar panelin iç arka plan/backplate görselidir. Gerçek `SlotGrid` ve her
bir `Slot` widget'ı bu backplate'in çocukları olarak ayrıca yaratılmalıdır.

### 3.3 CompactPanel320: Paper ve Big Button

`RegularPaper`, `SpecialPaper` ve dört büyük button state'i aynı patch
geometrisine uygundur:

- Blue: `BigBlueButton_Regular`, `BigBlueButton_Pressed`
- Red: `BigRedButton_Regular`, `BigRedButton_Pressed`

Kaynak X ve Y bantları:

```text
left/top   = 0..63
center     = 128..191
right/bot  = 256..319
```

Dokuz patch'in her biri `64x64`'tür; aradaki 64 px bantlar atlas boşluğudur.

- Sabit border: `64 px`.
- Önerilen mode: `Tile`.
- Tercih edilen ölçü: `128 + 64*n`, `n >= 1`.
- Paper referansı: `320x256` (`3x2` center tekrarı).
- Big button referansı: `256x256` (`2x2` center tekrarı).
- Text/icon güvenli alanı başlangıçta `bounds.inset(64)` olmalıdır.

Pressed ve regular button skin'leri aynı layout ölçüsünü kullanmalıdır.
Button state değişimi layout'u veya hit rect'i değiştirmemelidir.

128x128 `Small*Button` dosyaları ve 64x64 `Tiny*Button` dosyaları bu
Level_1'de nine-patch olarak modellenmemiştir. Round button'lar özellikle
stretch edilmemelidir. İlk sürümde bunları fixed-size sprite kabul etmek en
güvenli davranıştır.

### 3.4 HorizontalLarge448: BigRibbons ve Swords

Her renk/varyant `448x128` logical şerittir. Kaynak PNG yüksekliği 640
olduğu için `5` varyant vardır. Level_1 ilk varyantı (`sourceY=0`) kullanır.

| Patch | Source rect (varyant 0) |
|---|---|
| Left cap | `(0, 0, 128, 128)` |
| Center | `(192, 0, 64, 128)` |
| Right cap | `(320, 0, 128, 128)` |

Diğer varyantlar için bütün rect'lerin Y değerine `variantIndex * 128`
eklenir.

- Yalnız yatay resize; yükseklik `128 px` sabit.
- Fixed horizontal cap: `128 + 128 px`.
- Tercih edilen genişlik: `256 + 64*n`, `n >= 1`.
- BigRibbons referansı: `512x128`, center dört kez.
- Swords referansı: `448x128`, center üç kez.
- Önerilen center mode: `Tile`.

### 3.5 HorizontalSmall320: SmallRibbons

Kaynak `320x640` ve her logical varyant `320x64` olduğundan `10` varyant
vardır. Level_1 ilkini kullanır.

| Patch | Source rect (varyant 0) |
|---|---|
| Left cap | `(0, 0, 64, 64)` |
| Center | `(128, 0, 64, 64)` |
| Right cap | `(256, 0, 64, 64)` |

Diğer varyantlarda Y offset `variantIndex * 64`'tür.

- Yükseklik `64 px` sabit.
- Tercih edilen genişlik: `128 + 64*n`, `n >= 1`.
- Referans: `384x64`, center dört kez.

### 3.6 HorizontalBarBase320: BigBar_Base ve SmallBar_Base

İki base skin aynı source patch koordinatlarına sahiptir:

| Patch | Source rect |
|---|---|
| Left | `(0, 0, 64, 64)` |
| Center | `(128, 0, 64, 64)` |
| Right | `(256, 0, 64, 64)` |

- Bu bir nine-patch değil, horizontal three-patch'tir.
- Yükseklik `64 px` sabit kalmalıdır.
- Center `Tile` edilmelidir.
- Tercih edilen genişlik: `128 + 64*n`.
- Big referans: `320x64`, üç center tekrarı.
- Small referans: `256x64`, iki center tekrarı.

### 3.7 Cursor_04: CornerFrame

Bu asset panel değildir. Sadece dört `32x32` köşe kullanılır:

| Corner | Source rect |
|---|---|
| Top-left | `(0, 0, 32, 32)` |
| Top-right | `(96, 0, 32, 32)` |
| Bottom-left | `(0, 96, 32, 32)` |
| Bottom-right | `(96, 96, 32, 32)` |

Level_1 referansı `192x128` target'tır. Edge ve center çizilmez. Runtime
`CornerFrame` dört köşeyi target rect'in köşelerine sabitler. Minimum target
boyutu `64x64` olmalıdır.

## 4. Progress bar ölçüleri ve dolum matematiği

Fill PNG'leri 9-slice değildir. Pixel analizi şunu gösterir:

- `BigBar_Fill.png`: bütün 64 kolon birebir aynıdır. Opaque bölge
  `y=20..43`, yani `24 px` yüksektir.
- `SmallBar_Fill.png`: bütün 64 kolon birebir aynıdır. Opaque bölge
  `y=30..32`, yani `3 px` yüksektir.

Dolayısıyla yatay scale/crop texture desenini bozmaz. Fill widget'ı base ile
aynı 64 px logical yüksekliğe sahip olabilir; PNG'nin şeffaf üst/alt alanı
dikey hizalamayı zaten taşır. Y ekseninde ayrıca scale yapılmamalıdır.

### Big bar

Level_1 ölçüleri:

```text
base bounds = x:1216..1536 = 320 px
fill bounds = x:1267..1485 = 218 px
left inset  = 51 px
right inset = 51 px
```

Genel kural:

```text
maxFillWidth = barWidth - 102
fillLocalX   = 51
fillLocalY   = 0
fillHeight   = 64
```

### Small bar

Level_1 ölçüleri:

```text
base bounds = x:1280..1536 = 256 px
fill bounds = x:1338..1478 = 140 px
left inset  = 58 px
right inset = 58 px
```

Genel kural:

```text
maxFillWidth = barWidth - 116
fillLocalX   = 58
fillLocalY   = 0
fillHeight   = 64
```

### Value -> pixel dönüşümü

```cpp
ratio = maxValue > 0
    ? std::clamp(currentValue / maxValue, 0.0f, 1.0f)
    : 0.0f;

visiblePixels = static_cast<int>(
    std::floor(maxFillWidth * ratio));
```

Örnek: `current=30`, `max=64`.

```text
Big:   floor(218 * 30 / 64) = 102 px
Small: floor(140 * 30 / 64) = 65 px
```

Kurallar:

1. Fill soldan anchor edilir; centered scale yapılmaz.
2. `visiblePixels == 0` ise fill çizilmez.
3. Pozitif değeri zorla 1 px gösterme ancak bilinçli bir UX kararıysa
   eklenmelidir; varsayılan matematik bunu yapmamalıdır.
4. Fill width integer pixel'e snap edilir.
5. Texture smoothing kapalı olmalıdır.
6. En temiz render, full fill quad'ını `maxFillWidth` ile üretip bir scissor
   rect veya vertex/texture rect clip ile `visiblePixels` kadar göstermektir.
7. Fill source kolonları aynı olduğu için alternatif olarak tek bir source
   kolonu yatay genişletilebilir; görsel sonuç aynıdır.

LDtk'de Big fill layer grid'inin `1 px`, Small fill layer grid'inin `2 px`
olması yalnızca bu tam görsel hizayı author etmek içindir. Runtime'da 72
ayrı BigBar tile'ı veya 36 ayrı SmallBar tile'ı çizilmemelidir.

## 5. Önerilen runtime sınıfları

### Flyweight skin verisi

```cpp
enum class PatchFillMode
{
    Stretch,
    Tile
};

struct NinePatchDefinition
{
    TextureId texture;
    std::array<sf::IntRect, 9> sourcePatches;
    UiInsets contentInsets;
    PatchFillMode edgeMode = PatchFillMode::Tile;
    PatchFillMode centerMode = PatchFillMode::Tile;
};
```

Definition immutable ve paylaşılır. Texture, source rect'ler ve content
inset her widget instance'ında kopyalanmaz.

```text
UiTextureCache
    texture path -> shared texture

UiSkinRegistry
    SkinId -> immutable NinePatchDefinition / ThreePatchDefinition

NinePatch widget instance
    SkinId + bounds + color/visibility
```

Aynı skin ve target size sık kullanılıyorsa üretilen vertex mesh de
`(SkinId, width, height)` anahtarıyla cache edilebilir. Ancak mutable
`sf::Sprite` veya input state flyweight içine konmamalıdır.

### Widget katmanı

Önerilen sorumluluklar:

- `UiElement`: local rect, parent/child transform, visibility, z-order.
- `NinePatchPanel`: yalnız skin ve bounds render eder.
- `ProgressBar`: base skin, fill style, value/max ve clip rect yönetir.
- `Button`: hit-test ve `Normal/Pressed/Disabled/Hover` state'i; her state
  yalnız başka bir skin ID seçer.
- `Menu`: child layout ve modal/input routing yönetir.
- `SlotGrid`: gerçek slot widget'larını content rect içinde dizer.
- `CornerFrame`: Cursor_04 gibi yalnız köşe görsellerini çizer.

`Banner + Banner_Slots` veya `WoodTable + WoodTable_Slots` tek dev texture
olarak bake edilmemelidir. Önerilen composition:

```text
PanelRoot (576x576)
├── BaseNinePatch (576x576)
├── SlotsBackplate (contentRect = 320x320, offset 128,128)
└── ContentRoot / SlotGrid (aynı content coordinate space)
```

Bu sayede slots katmanı olmayan metin paneli veya aynı base üzerinde farklı
content layout'ları üretilebilir.

## 6. Input, UI ve gameplay ayrımı

UI renderer gameplay state değiştirmemelidir:

```text
SFML event
  -> UiInputRouter
  -> Button/Slot event
  -> UI intent veya GameplayCommand
  -> gameplay/domain system
```

Health bar bunun ters yönündeki read-only binding'dir:

```text
HeroHealthComponent
  -> UiViewModel { currentHealth, maxHealth }
  -> ProgressBar::setValue(...)
```

`ProgressBar` Hero'yu, collision'ı veya gameplay component'ini bilmez;
yalnız `current/max` değerlerini bilir. Menu de unit training işlemini
doğrudan yapmaz; `TrainUnitRequest` gibi bir intent üretir.

UI için world camera/view kullanılmamalıdır. Ayrı bir pixel-coordinate
`sf::View` kullanılmalı ve resize sonrası logical UI scale/layout yeniden
hesaplanmalıdır.

## 7. İlk implementasyon sırası

1. `UiTextureCache` ve immutable `UiSkinRegistry`.
2. Explicit source rect destekleyen tiled `NinePatchRenderer`.
3. `HorizontalThreePatchRenderer`.
4. Banner ve WoodTable reference composition.
5. `ProgressBar` ve yukarıdaki exact Big/Small fill inset'leri.
6. Button state machine: Regular/Pressed skin değişimi.
7. `UiElement` tree, anchor/layout ve input hit-test.
8. `SlotGrid`, Castle/Barracks menu gibi gameplay intent'leri.

## 8. Dikkat edilmesi gerekenler

- World tile renderer şu anda source rect boyutu için layer `__gridSize`
  kullanır. UI fill layer'larında author grid `1/2`, gerçek tileset tile ise
  `16 px` olduğundan bu kod UI için doğrudan tekrar kullanılamaz.
- PNG atlas boşluklarını normal 9-slice border hesabına dahil etmeyin;
  source patch rect'leri explicit olsun.
- Tiled center'ın son tekrarı target'a sığmıyorsa clip edilmelidir.
- Pixel-art için bütün target koordinatları integer olmalı ve texture
  smoothing kapalı kalmalıdır.
- `Assets/UI Elements/UI Banners from the store page/...` altındaki ikinci
  Banner/Ribbon seti Level_1 referansında kullanılmıyor. Aynı dosya adlarına
  rağmen farklı skin ailesidir; path veya güçlü `SkinId` ile ayrılmalıdır.
- Avatars, Icons, round/small/tiny buttons şu anda fixed sprite kabul
  edilmelidir. Görsel referans eklenmeden otomatik nine-patch varsayımı
  yapılmamalıdır.
