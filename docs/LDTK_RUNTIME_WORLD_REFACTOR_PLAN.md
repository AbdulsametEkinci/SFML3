# LDtk ve runtime world ayrimi refactor plani

Tarih: 2026-08-29 icin uygulama plani  
Durum: Uygulama basladi; typed LDtk/render boundary tamamlandi, runtime world
ownership ve scenario/bootstrap fazlari bekliyor  
Ana hedef: LDtk'yi level topolojisinin kaynagi; `GameWorld` ve
`EntityRegistry`'yi tum canli gameplay instance'larinin tek sahibi yapmak.

## 1. Alinan mimari karar

Bu projede LDtk'nin uzun vadeli rolu level tasarimidir. LDtk bir save-game,
runtime entity registry veya resource lifecycle veritabani olmayacak.

LDtk'nin authoritative oldugu veriler:

- Harita genisligi, yuksekligi ve temel grid bilgisi.
- Her level'a ait IntGrid hucreleri ve bunlarin terrain semantigi.
- Terrain tile ve statik level gorselleri.
- Ramp'in authored geometrisi:
  - alt ve ust level,
  - giris/cikis portallari,
  - vertical/collision level boundary,
  - front/back barrier,
  - render pivot,
  - occlusion mask,
  - `OnRampP*` ile iliskili protected/render tile gruplari.
- Yalnizca somut bir gameplay ihtiyaci ortaya cikarsa typed bolge veya anchor
  metadata'si. Bu veri menu mockup'lari icin degil, runtime sistemlerinin
  gercekten sorguladigi level semantigi icin eklenir.

### UI referans level'lari

LDtk icinde menu gorunumunu tasarlamak icin acilan level veya tile duzenleri
yalnizca gorsel referanstir. Runtime loader bu level'dan UI widget'i, anchor,
boyut veya konum okumaz. Ana menu yerlesiminin mevcut otoritesi
`MainMenuProfile`'dir. Bu profil ileride JSON'a tasinacaksa, LDtk world
loader'ina eklenmek yerine UI'ya ait ayri ve typed bir configuration siniri
olarak ele alinmalidir.

LDtk'nin authoritative olmayacagi veriler:

- Canli `Hero`, `Pawn`, `Warrior`, `Lancer`, tree, bush, sheep, gold veya
  building instance'lari.
- Runtime `EntityId` degerleri.
- Health, job, order, intent, cooldown, animation state veya selection.
- Barrack/castle production queue'lari.
- Resource depletion ve respawn timer'lari.
- Drop ve pickup instance'lari.
- Save/load sirasinda korunmasi gereken mutable world state.

Bu ayrim su anlama gelir:

> LDtk "nerede yurunebilir, level nerede degisir ve dunya nasil gorunur?"
> sorularini cevaplar. Runtime world ise "su anda dunyada hangi entity'ler
> yasiyor ve ne yapiyor?" sorusunu cevaplar.

## 2. Uc farkli entity kavramini ayir

`entity` kelimesi mevcut kodda birden fazla anlamda kullaniliyor. Refactor
boyunca asagidaki uc kavram birbirine karistirilmamali.

### 2.1 Prefab/archetype tanimi

Bir `Tree1`, `Pawn` veya `Barrack` turunun hangi component'lere, collision
profiline, interaction alanina ve gorsel profile sahip oldugudur.

Mevcut sahipler:

- `EntityAssemblyCatalog`
- `CollisionProfileCatalog`
- `EntityVisualCatalog`
- `ResourceVisualCatalog`
- `EntityPrefabGeometry`
- `EntityFactory`

Bu veri instance degildir ve `EntityId` tasimaz. Bir turden kac tane
uretildiginden bagimsizdir.

### 2.2 Scenario/starting seed

Yeni oyun baslarken bulunmasi zorunlu baslangic durumudur. Ornegin bir hero,
ilk castle ve baslangic pawn'lari bu katmanda tanimlanabilir. Bu veri level
topolojisi degildir.

Hedefte bu veri `ScenarioDefinition` veya benzeri typed bir katalogdan gelir.
Save-game yukleniyorsa scenario seed yerine save state kullanilir.

### 2.3 Runtime instance

Oyun calisirken registry'de yasayan somut entity'dir. Barrack'tan uretilen bir
warrior, yeniden dogan bir tree ve dusen wood pickup bu gruptadir.

Kurallar:

- Sahibi yalnizca `EntityRegistry`'dir.
- Kimligi yalnizca runtime'da uretilen `EntityId`'dir.
- Olusturma `GameWorld::spawn(...)` sinirindan gecmelidir.
- Silme kontrollu bir frame asamasinda yapilmalidir.
- Rendering, snapshot'taki `EntityKind` ve runtime state'i bir visual
  prototype ile eslestirmelidir; LDtk level instance'i aramamalidir.

## 3. Mevcut kodda gorulen karisimlar

### 3.1 `MapRuntime` birden fazla sorumluluk tasiyor

`src/Map/MapRuntime.hpp` icinde su anda birlikte duran alanlar:

```cpp
std::vector<TerrainLevel> levels;
std::vector<EntitySpawn> entitySpawns;
std::vector<EntityPrefabGeometry> entityPrefabGeometries;
std::vector<RampTraversalGeometry> ramps;
```

`levels` ve `ramps` level topolojisidir. `entitySpawns` scenario/instance
verisidir. `entityPrefabGeometries` ise prefab katalog verisidir. Bu uc veri
ayni runtime modelde tutulmamali.

### 3.2 `GameWorld::initialize` haritayi entity listesi gibi kullaniyor

`GameWorld::initialize` su anda `m_map.entitySpawns` uzerinden registry'yi
dolduruyor. Bunun sonucu olarak level dosyasi dolayli bicimde runtime entity
lifetime'ini belirliyor.

Hedefte `GameWorld` once yalnizca topology/collision/navigation verisini
kuracak; sonra scenario, save-game veya gameplay system ayni public spawn
yolunu kullanarak entity olusturacak.

### 3.3 `WorldBootstrap` authored instance'a runtime ID veriyor

`WorldBootstrap`, `AuthoredEntityDto` listesine `EntityId` atayip bunu
`MapRuntime::entitySpawns` listesine ekliyor. Bu gecis compatibility olarak
kisa sure korunabilir, fakat nihai mimaride LDtk instance ID ile runtime
`EntityId` arasinda zorunlu bir bag olmayacak.

Ramp ID atamasi ise farkli bir konudur. Ramp level topolojisinin parcasidir;
bootstrap'ta typed `RampId` almasi dogrudur.

### 3.4 AI route kurulumu authored spawn listesine bagli

`AiIntentSystem::configure`, `world.map().entitySpawns` icindeki
`movementPoints` degerlerini okuyor. Runtime uretilen unit'ler icin bu kaynak
yoktur.

Hedefte patrol/route verisi su iki yerden birine ait olmalidir:

- spawn sirasinda entity'ye eklenen bir route component'i, veya
- unit'e verilen persistent bir patrol/move order'i.

AI sistemi level dosyasindaki entity instance listesini taramamali.

### 3.5 Rendering authored entity instance'larina gereksiz yere bagli

`RenderSceneBuilder`:

- ham `SimpleJson`/`LdtkProjectSource` verisini tekrar parse ediyor,
- authored instance ID ile runtime `EntityId` eslestiriyor,
- `RenderScene::entities` icinde per-instance visual tutuyor,
- build sonucunu `!outScene.entities.empty()` kosuluna bagliyor.

Bu, hic entity instance'i olmayan ama runtime'da entity uretecek gecerli bir
level'in load edilememesine yol acar.

Olumlu temel zaten mevcut: `RenderScene::entityPrototypes` ve
`resolveEntityVisual(entityId, kind, state)` runtime-spawned entity'leri
destekliyor. Refactor bu yolu authoritative hale getirmeli.

### 3.6 Dokumantasyon yeni kararla uyusmuyor

Root `AGENTS.md` su anda `Assets/map.ldtk` dosyasini entity instance'larinin da
authored kaynagi olarak tarif ediyor. Kod gecisi tamamlandiginda bu bolum,
LDtk'nin topology/ramp/static render kaynagi oldugunu soyleyecek sekilde
guncellenmeli.

## 4. Hedef veri akisi

```text
Assets/map.ldtk
  -> LdtkProjectLoader
  -> LdtkWorldLoader
       |- WorldTopologyDefinition
       |    |- dimensions/grid
       |    |- IntGrid terrain levels
       |    `- authored ramp definitions
       |
       |- AuthoredRenderDefinition
       |    |- static terrain tiles
       |    |- ramp render geometry/masks
       |    `- tileset asset references
       |
       `- EntityPrefabGeometryCatalog   [gecis donemi]

ScenarioDefinition veya SaveGame
  -> EntitySpawnSpec listesi
  -> GameWorld::spawn
  -> EntityRegistry

Runtime gameplay
  UI/Input -> Intent
  AI goal  -> Order -> Intent
  Intent   -> authoritative System
  System   -> GameWorld::spawn/remove veya component mutation
  Result   -> GameplayEvent

EntityRegistry
  -> WorldSnapshotBuilder
  -> EntityKind/state + RenderScene prototype
  -> render plan
```

Burada klasik bir `ICommand::execute()` hiyerarsisi zorunlu degildir.
Mevcut typed variant intent/order/event modeli bu proje icin daha basit ve
uygundur:

- Intent: bu frame denenmesi istenen request.
- Order: birden fazla frame suren persistent AI hedefi.
- Event: gerceklesmis authoritative sonuc.
- Spawn spec: yeni runtime entity kurmak icin gerekli data.

## 5. Hedef runtime modelleri

Isimler implementasyon sirasinda mevcut naming ile uyarlanabilir; onemli olan
sorumluluk ayrimidir.

### 5.1 Topology modeli

```cpp
struct WorldTopology
{
    int width = 0;
    int height = 0;
    int gridSize = 64;
    std::vector<TerrainLevel> levels;
    std::vector<RampTraversalGeometry> ramps;
};
```

`MapRuntime` adi ilk pass'te korunabilir. Ancak icinde entity spawn veya
prefab katalog verisi kalmamalidir. Rename genis bir diff yaratacaksa son
adima ertelenmelidir.

### 5.2 Prefab geometry katalogu

```cpp
class EntityPrefabGeometryCatalog
{
public:
    const EntityPrefabGeometry* find(EntityKind kind) const;
};
```

Ilk asamada mevcut LDtk entity definition/tag verisinden doldurulabilir. Bu,
runtime instance'larin LDtk'den geldigi anlamina gelmez. Definition ile
instance birbirinden ayridir.

Uzun vadede collision/interaction/attack geometry verisinin LDtk yerine
typed gameplay/physics kataloglarina tasinip tasinmayacagi ayri bir karardir.
Yarinki refactor bunu zorunlu kilmamalidir.

### 5.3 Spawn modeli

`EntitySpawn` hem authored ID hem runtime creation input'u olmamalidir. Yeni
creation input'u ID tasimamalidir:

```cpp
struct EntitySpawnSpec
{
    EntityKind kind = EntityKind::Unknown;
    sf::Vector2f position;
    int level = 0;

    // Yalnizca gercek ihtiyac dogdukca eklenir:
    // facing, faction/owner, patrol route, initial order, variant seed...
};
```

`GameWorld::spawn(const EntitySpawnSpec&)`:

1. Assembly profile'i bulur.
2. Prefab geometry'yi bulur.
3. `EntityFactory` ile component aggregate'i kurar.
4. Registry'den yeni `EntityId` alir.
5. Basari veya bos ID dondurur.

ID atama sorumlulugu LDtk loader veya scenario katalogunda olmaz.

### 5.4 Scenario modeli

```cpp
struct ScenarioDefinition
{
    std::vector<EntitySpawnSpec> startingEntities;
    std::uint32_t randomSeed = 0;
};
```

Ilk uygulama C++ katalogu olabilir. JSON/mod/plugin sistemi simdiden
kurulmamali. Save-game geldiginde ayni spawn/state restore siniri tekrar
kullanilabilir.

## 6. Runtime uretim akislari

### 6.1 Building'den unit uretme

Hedef akis:

```text
UI building action
  -> QueueProductionIntent { producer, unitKind }
  -> ProductionSystem validation
       |- producer hayatta mi?
       |- bu unit'i uretebilir mi?
       |- cost yeterli mi?
       `- queue capacity uygun mu?
  -> ProductionComponent queue/timer
  -> timer tamamlanir
  -> SpawnPointResolver uygun ayni-level nokta bulur
  -> GameWorld::spawn(EntitySpawnSpec)
  -> EntitySpawnedEvent / ProductionCompletedEvent
```

Profil verisi:

```cpp
struct ProductionRecipe
{
    EntityKind producerKind;
    EntityKind outputKind;
    float durationSeconds;
    ResourceCost cost;
};
```

Kurallar:

- Castle/Pawn ve Barrack/Warrior eslesmeleri system icindeki switch zincirine
  hardcode edilmemeli; katalog verisi olmali.
- UI entity spawn etmemeli. UI yalnizca intent uretmeli.
- Uretilen unit'in AI order'i spawn sonrasinda atanabilir.
- Uygun spawn noktasi yoksa sonsuz arama yapilmamali; production `Blocked`
  state'inde kalip budgetli araliklarla yeniden denenmelidir.

### 6.2 Resource regeneration

Resource instance'lari mapte sonsuza kadar duran authored objeler olmayacak.
Hedefte bir `ResourcePopulationSystem` veya esdeger sorumluluk gerekir.

Profil ornegi:

```cpp
struct ResourcePopulationProfile
{
    EntityKind sourceKind;
    int desiredAliveCount;
    float minRespawnDelay;
    float maxRespawnDelay;
    int placementAttemptBudgetPerFrame;
};
```

Placement girdileri:

- `WorldTopology` uzerindeki walkable/allowed IntGrid semantigi.
- Hedef level.
- Static terrain collision.
- Mevcut entity collision snapshot'i.
- Resource footprint/prefab geometry.
- Ileride opsiyonel authored spawn region veya biome maskesi.

Kurallar:

- A* resource spawn noktasi bulmak icin kullanilmaz.
- Random candidate aramasi frame basina kesin bir attempt budget ile sinirli
  olur; unreachable pathfinding benzeri frame spike uretilmez.
- RNG seed scenario/save state tarafindan verilir; ayni seed ile davranis
  tekrar edilebilir olmalidir.
- Depletion `EntityDefeatedEvent` ile population state'e bildirilir.
- Tree stump kalacaksa bu `ResourceDepletionPolicy`; tamamen kalkacaksa
  `RemoveEntity` davranisidir. Population sistemi bu gorsel karari vermez.
- Respawn yeni bir entity instance'i ve yeni bir `EntityId` uretir.

### 6.3 Drop ve pickup

Bu akis halihazirda dogru yonde ilerliyor:

```text
ResourceHitIntent
  -> ResourceHarvestSystem
  -> source depleted
  -> GameWorld::spawn(WoodPickup)
  -> ResourceDroppedEvent
  -> collector ellipse overlap
  -> PickupSystem
  -> stockpile deposit + entity removal
  -> PickupCollectedEvent
```

Bu akisin LDtk instance'ina ihtiyaci yoktur. Refactor sirasinda korunmasi,
runtime spawning'in acceptance scenario'larindan biri olmalidir.

## 7. Yarin icin gercekci implementasyon kapsami

Tum production ve procedural respawn sistemini topology refactoruyla ayni
gun yazmak risklidir. Yarinin hedefi davranisi koruyan sinir refactoru
olmalidir.

Oncelik ve gun sonu kesme kurali:

| Oncelik | Is | Gun sonu beklentisi |
| --- | --- | --- |
| P0 | Milestone A + B | Mutlaka tamamlanmali |
| P0 | Milestone C | `MapRuntime` AI spawn bagini tamamen kaldirmali |
| P1 | Milestone D1 | Entity instance'i olmayan map validate olmali |
| P2 | Milestone D2/D3 | Yalnizca P0/P1 yesilse baslanmali |
| Stretch | Milestone E | Kod siniri kesinlestikten sonra yapilmali |

Production ve resource population sistemi yarinki topology diffine
eklenmeyecek. Yarin onlar icin yalnizca bu dokumandaki contract'lar korunacak.

### Milestone A - Baseline'i dondur

Tahmini sure: 30-45 dakika.

- Dirty worktree kaydedilir; hicbir mevcut degisiklik resetlenmez.
- Debug x64 build alinir.
- `--validate-map` calistirilir.
- `--validate-animations` calistirilir.
- Manuel baseline notlari:
  - Hero ve unit'ler gorunuyor.
  - Level 0 A* calisiyor.
  - Ramp giris/cikis, collision ve mask davranisi degismemis.
  - Tree depletion wood pickup drop ediyor.
  - Hero pickup'i topluyor.

Bu milestone basarisizsa refactor baslatilmaz; once mevcut branch'in baseline
hatasi ayrica kaydedilir.

### Milestone B - Topology, prefab ve seed verisini ayir

Tahmini sure: 2-3 saat.

Hedef dosyalar:

- `src/Map/MapRuntime.hpp`
- `src/Map/AuthoredWorldDto.hpp`
- `src/Map/LdtkWorldLoader.cpp`
- `src/Bootstrap/WorldBootstrap.cpp`
- `src/World/GameWorld.hpp/.cpp`
- Gerekirse yeni kucuk typed header'lar.

Adimlar:

1. `MapRuntime::entitySpawns` kaldirilir veya compatibility disinda ayri bir
   `InitialWorldSeed` yapisina tasinir.
2. `MapRuntime::entityPrefabGeometries` ayri bir prefab geometry kataloguna
   tasinir.
3. `GameWorld::initialize` registry'yi `map.entitySpawns` okuyarak doldurmaz.
4. Bootstrap topology'yi kurduktan sonra initial seed'i
   `GameWorld::spawn(EntitySpawnSpec)` ile uygular.
5. Registry ID'yi kendi uretir. Loader runtime `EntityId` uretmez.
6. Ramp `RampId` ve geometry akisi oldugu gibi korunur.

Gecis stratejisi:

- Mevcut oyun bos acilmasin diye LDtk entity placement'lari ilk pass'te
  `LegacyAuthoredScenarioSeed` benzeri bir compatibility DTO'ya parse
  edilebilir.
- Bu compatibility DTO topology'nin parcasi olmaz.
- Sonraki milestone'da baslangic entity'leri `ScenarioDefinition` kataloguna
  tasindiginda compatibility yolu silinir.

Acceptance criteria:

- `GameWorld::map()` entity instance listesi sunmaz.
- Runtime pickup halen `GameWorld::spawn` ile olusur.
- Ilk level mevcut entity'lerle acilir.
- Ramp/navigation diffi yoktur.

### Milestone C - AI route bagimliligini kaldir

Tahmini sure: 60-90 dakika.

Hedef dosyalar:

- `src/Gameplay/AiIntentSystem.*`
- route/order/component sahibi olan mevcut entity dosyalari.

Adimlar:

1. `AiIntentSystem::configure` artik `world.map().entitySpawns` taramaz.
2. Compatibility seed'deki `movementPoints`, entity spawn edildikten sonra
   typed route binding ile AI sistemine veya route component'ine aktarilir.
3. Runtime uretilen unit icin ayni binding API'si kullanilabilir.

Acceptance criteria:

- AI sistemi `MapRuntime` entity placement verisini bilmez.
- Authored patrol kullanan mevcut test entity'leri varsa davranis korunur.
- Yeni runtime unit route olmadan normal idle/order state'inde baslayabilir.

### Milestone D - Renderer'i instance'siz level'a hazirla

Tahmini sure: 2-3 saat. Zaman yetmezse ayri commit/pass yapilir.

Hedef dosyalar:

- `src/Map/AuthoredWorldDto.hpp`
- `src/Map/LdtkWorldLoader.cpp`
- `src/Rendering/RenderSceneBuilder.*`
- `src/Rendering/RenderScene.*`

Adimlar:

1. `RenderSceneBuilder` build basarisini per-instance
   `outScene.entities` listesinin dolu olmasina baglamaz.
2. Snapshot entity'leri icin authoritative lookup
   `entityPrototypes/resourceVisuals` olur.
3. Authored entity instance'a bagli `RenderScene::entities` yolu once
   fallback/legacy olarak isaretlenir, sonra guvenli ise kaldirilir.
4. Ham `LdtkProjectSource` ve `SimpleJson` parsing'i rendering katmanindan
   typed `AuthoredRenderDefinition` ureten Map/authoring katmanina tasinir.
5. `AuthoredWorldDto::project` bootstrap sonrasina sizmaz.

Bu adim tek seferde dev bir rewrite olmamali. Onerilen alt siralama:

- D1: Empty-instance level validation ve prototype fallback.
- D2: Typed tileset/tile/entity-prototype DTO'lari.
- D3: Raw project alanini ve renderer JSON parsing'ini silme.

Acceptance criteria:

- LDtk level'inda hic gameplay entity instance'i olmasa da map validate olur.
- Runtime-spawned hero/unit/resource/pickup dogru visual prototype ile cizilir.
- Terrain ve ramp occlusion ciktisi degismez.
- `src/Rendering` altinda `SimpleJson` veya `LdtkProjectSource` kullanimi
  kalmaz.

### Milestone E - Dokumantasyonu senkronize et

Tahmini sure: 20-30 dakika.

- `AGENTS.md` LDtk ownership maddesi guncellenir.
- `docs/GAMEPLAY_REFACTOR_MAP.md` icine yeni topology/runtime instance karari
  eklenir.
- Compatibility seed'in gecici oldugu acikca yazilir.

## 8. Tum refactor fazlari

Bu bolum refactor programinin tamamidir. Fazlarin hepsinin ayni gun
bitirilmesi hedeflenmez. Bir fazin exit gate'i yesil olmadan sonraki faza
gecilmez. Bolum 7'deki yarin programi, Phase 0 ile Phase 1'in ilk work
package'idir.

Genel sira:

```text
Phase 0  Baseline ve characterization
   |
Phase 1  Topology/prefab/instance ownership ayrimi
   |
Phase 2  Typed LDtk render boundary
   |
Phase 3  Scenario ve runtime spawn bootstrap
   |
Phase 4  Runtime world mutation lifecycle
   |\
   | +--> Phase 5  Runtime AI/order initialization
   | +--> Phase 6  Building production
   | `--> Phase 7  Resource population/respawn
   |
Phase 8  Save/load-ready world state siniri
   |
Phase 9  Legacy LDtk instance yolunu silme
   |
Phase 10 Prefab authoring kaynagi karari ve son temizlik
```

Phase 5, 6 ve 7 ayni temel runtime spawn/mutation contract'ini kullanir.
Kod sahipligi cakismazsa birbirinden bagimsiz ilerleyebilirler; ancak mevcut
dirty worktree ve ramp hassasiyeti nedeniyle bu repoda sirali ilerlemek daha
guvenlidir.

### Phase 0 - Baseline ve characterization guardrail'lari

Tahmini efor: yarim gun.  
Bagimlilik: Yok.  
Blokladigi fazlar: Hepsi.

#### Amac

Refactor davranisi degistirdiginde bunu build basarisindan once fark
edebilmek. Ozellikle ramp, A*, runtime spawn ve render prototype davranisinin
bilinen bir baseline'ini kaydetmek.

#### Mevcut problem

- `tests/` altinda checked-in otomatik test suite yok.
- Map validator yukleme zincirini kontrol ediyor, fakat tum runtime lifecycle
  davranislarini karakterize etmiyor.
- Ramp ve navigation hatalari cogunlukla manuel oynanista goruluyor.
- Dirty worktree'de hangi hatanin refactordan once var oldugu kolayca
  karisabilir.

#### Yapilacaklar

1. `rtk git status --short` ciktisi baseline notuna kaydedilir; dosyalar
   temizlenmez veya resetlenmez.
2. `validate.bat`, `--validate-map` ve `--validate-animations` calistirilir.
3. Map validator'in mevcut raporu kaydedilir:
   - map dimensions,
   - terrain level sayisi,
   - ramp sayisi,
   - entity prototype sayisi,
   - authored compatibility seed sayisi,
   - runtime-spawned pickup prototype'inin varligi.
4. Validator'a framework kurmadan kucuk structural assertion'lar eklenir:
   - her ramp'in lower/upper portal geometrisi gecerli,
   - her `EntityKind` assembly profile'i icin gereken visual prototype var,
   - runtime-only entity kind dummy level instance istemiyor,
   - prefab geometry duplicate kind icermiyor.
5. Manuel smoke-test checklist'i tarih ve sonuc ile doldurulur.

#### Characterization senaryolari

- Hero normal collision ile level 0'da hareket eder.
- Pawn ayni level resource'a A* ile yaklasir.
- Worker attack/recover zamanlamasi ve hit frame'i degismez.
- Tree depletion wood pickup olusturur.
- Hero pickup ellipse overlap ile toplar.
- Sheep/remove-on-depletion entity registry ve collision'dan kalkar.
- Runtime pickup herhangi bir LDtk level instance'i olmadan render edilir.
- Ramp giris, vertical boundary gecisi, level transition ve cikis tamamlanir.
- Ramp occlusion/mask baseline ile aynidir.
- Unreachable path frame'i sonsuz veya sinirsiz calistirmaz.

#### Kapsam disi

- Yeni gameplay feature eklemek.
- A* heuristic veya ramp davranisini duzeltmek.
- Yeni unit/resource tanimlamak.
- Full unit-test framework kurmak.

#### Risk ve azaltma

Risk: Baseline zaten kirmizi olabilir.  
Azaltma: Hata refactor disi mevcut sorun olarak kaydedilir. Refactorun basari
kriteri bu davranisi kotulestirmemektir; ayni diffte ilgisiz bug fix yapilmaz.

#### Exit gate

- Debug x64 build sonucu bilinmektedir.
- Validator sonuclari kayitlidir.
- Hassas ramp/navigation/resource smoke testlerinin beklenen ciktisi
  yazilmistir.
- Sonraki fazlarda kullanilacak structural validation maddeleri nettir.

### Phase 1 - Topology, prefab ve runtime instance ownership ayrimi

Tahmini efor: 1-2 gun.  
Bagimlilik: Phase 0.  
Blokladigi fazlar: Phase 2-10.

#### Amac

`MapRuntime` icindeki uc farkli veri ailesini ayirmak:

1. level topology,
2. entity prefab geometry,
3. initial entity placement/seed.

Bu faz davranisi koruyan structural refactordur. LDtk instance'lari hemen
silinmez; compatibility seed olarak izole edilir.

#### Mevcut problem

- `MapRuntime` topology ile entity instance listesini birlikte tasiyor.
- `EntitySpawn` runtime ID, geometry ve authored route bilgisini bir arada
  tutuyor.
- `GameWorld::initialize` map icinden registry dolduruyor.
- `WorldBootstrap` authored entity'ye runtime `EntityId` atiyor.
- Runtime spawn prefab geometry'ye `GameWorld::map()` uzerinden ulasiyor.

#### Hedef contract'lar

```cpp
struct WorldTopology
{
    int width = 0;
    int height = 0;
    int gridSize = 64;
    std::vector<TerrainLevel> levels;
    std::vector<RampTraversalGeometry> ramps;
};

struct EntitySpawnSpec
{
    EntityKind kind = EntityKind::Unknown;
    sf::Vector2f position;
    int level = 0;
};

struct InitialWorldSeed
{
    std::vector<InitialEntitySpec> entities;
};
```

`InitialEntitySpec`, runtime creation icin `EntitySpawnSpec` ve gecici route
metadata'si tasiyabilir; `EntityId` tasimaz.

#### Hedef dosyalar

- `src/Map/MapRuntime.hpp`
- `src/Map/AuthoredWorldDto.hpp`
- `src/Map/LdtkWorldLoader.cpp`
- `src/Bootstrap/WorldBootstrap.hpp/.cpp`
- `src/World/GameWorld.hpp/.cpp`
- `src/Entity/EntityFactory.hpp/.cpp`
- Yeni typed model gerekiyorsa `src/World/WorldTopology.hpp`,
  `src/Entity/EntitySpawnSpec.hpp` veya sahipligi en dar esdeger header.

#### Uygulama adimlari

1. `EntityAreaCell` map runtime dosyasindan entity/world geometry sahibine
   tasinir. Bu mechanical move ayri patch olabilir.
2. `EntitySpawn` ikiye ayrilir:
   - ID'siz runtime `EntitySpawnSpec`,
   - gecici authored/initial seed metadata'si.
3. `entityPrefabGeometries` ayri bir katalog/container olur.
4. `MapRuntime` yalnizca dimensions, terrain levels ve ramps tasir.
5. `GameWorld::initialize` su girdileri ayri alir:
   - topology,
   - terrain collision,
   - assembly profiles,
   - prefab geometry catalog.
6. `GameWorld::initialize` entity spawn etmez.
7. `GameWorld::spawn(const EntitySpawnSpec&)` registry ID'sini alir ve
   geometry/profile lookup yapar.
8. `WorldBootstrap`, world initialize tamamlandiktan sonra compatibility
   seed'i ayni runtime spawn yoluyla uygular.
9. Runtime spawn failure log/return degeri belirgin olur; yarim kurulmus entity
   registry'ye girmez.
10. Ramp ID atamasi topology bootstrap'inda kalir.

#### Dependency direction

```text
Map loader -> topology DTO
Map loader -> compatibility seed DTO
Bootstrap  -> GameWorld topology initialization
Bootstrap  -> GameWorld runtime spawn
GameWorld  -> EntityFactory + prefab/assembly catalogs
```

`EntityFactory` map loader veya LDtk tipi bilmez.

#### Migration notlari

- Ilk pass'te `MapRuntime` adi korunabilir. Rename, davranissal ayrimdan sonra
  yapilir.
- Compatibility seed'in kaynagi gecici olarak `map.ldtk` olabilir.
- Existing authored `MovesTo` route verisi kaybolmaz; initial spawn sonucunda
  ilgili entity'ye bind edilir.
- Renderer per-instance ID eslestirmesi Phase 2 tamamlanana kadar bootstrap
  tarafinda gecici bir mapping kullanabilir.

#### Kapsam disi

- LDtk entity instance'larini dosyadan silmek.
- Resource regeneration.
- Production queue.
- Raw render JSON parsing'ini bu fazda tamamen tasimak.
- Ramp geometry alanlarini yeniden hesaplamak.

#### Risk ve azaltma

Risk: Spawn ID sirasi degisirse control selection veya render mapping
bozulabilir.  
Azaltma: Sistemler numeric ID sirasina guvenmemeli. Phase boyunca mevcut
control assignment ve kind lookup smoke-test edilir.

Risk: Runtime spawn collider geometry alamaz.  
Azaltma: Her runtime-spawnable kind icin prefab geometry lookup validator'i
eklenir.

#### Exit gate

- `GameWorld::map()` entity instance listesi sunmaz.
- Loader/runtime creation input'u `EntityId` tasimaz.
- `GameWorld::initialize` registry doldurmaz.
- Initial compatibility seed ayni `GameWorld::spawn` yolunu kullanir.
- Existing map ayni entity setiyle acilir.
- Ramp, A* ve pickup baseline'i yesildir.

### Phase 2 - Typed LDtk authoring ve rendering boundary

Tahmini efor: 1-2 gun.  
Bagimlilik: Phase 1.  
Blokladigi fazlar: Phase 9; diger runtime feature'lar icin tavsiye edilir.

Uygulama durumu (2026-08-29): Tamamlandi. Bu faz, compatibility authored
entity seed'leri kaldirilmadan once uygulanabildi; per-instance visual yol
gecis fallback'i olarak typed DTO icinde korunuyor. Raw JSON/rendering bagi,
raw `AuthoredWorldDto::project` alani ve entity-listesine bagli build kosulu
kaldirildi. Runtime entity ownership'i bu dokumanin Phase 1 ve sonraki
scenario/respawn fazlarinin konusu olmaya devam ediyor.

#### Amac

Rendering katmaninin ham LDtk JSON parse etmesini bitirmek ve authored entity
instance'i olmayan bir level'i birinci sinif desteklemek.

#### Mevcut problem

- `AuthoredWorldDto` raw `LdtkProjectSource` sakliyor.
- `RenderSceneBuilder` `SimpleJson` uzerinden tileset, layer, entity definition
  ve instance verisini tekrar yorumluyor.
- Map ve rendering ayni LDtk identifier kurallarini ayri yerlerde parse ediyor.
- `RenderSceneBuilder::build`, `outScene.entities` bos ise basarisiz oluyor.
- Per-instance visual listesi runtime registry ile authored placement'i
  bagliyor.

#### Hedef typed DTO'lar

Tam isimler mevcut naming'e uyarlanabilir:

```cpp
struct AuthoredTilesetDto
{
    int uid;
    std::string identifier;
    std::filesystem::path resolvedPath;
    sf::Vector2i pixelSize;
};

struct AuthoredTerrainTileDto
{
    int level;
    int tilesetUid;
    sf::IntRect sourceRect;
    sf::Vector2f position;
    bool wall;
    std::size_t stableOrder;
};

struct AuthoredEntityPrototypeDto
{
    EntityKind kind;
    int tilesetUid;
    sf::IntRect sourceRect;
    sf::Vector2f displaySize;
    sf::Vector2f pivot;
};

struct AuthoredRenderDefinition
{
    std::vector<AuthoredTilesetDto> tilesets;
    std::vector<AuthoredTerrainTileDto> tiles;
    std::vector<AuthoredEntityPrototypeDto> entityPrototypes;
    std::vector<AuthoredRampRenderDto> ramps;
    std::vector<AuthoredOnRampTileGroupDto> onRampTileGroups;
};
```

#### Hedef dosyalar

- `src/Map/AuthoredWorldDto.hpp`
- `src/Map/LdtkWorldLoader.cpp`
- Gerekirse `src/Map/AuthoredRenderDefinition.hpp`
- `src/Rendering/RenderSceneBuilder.hpp/.cpp`
- `src/Rendering/RenderScene.hpp/.cpp`
- `src/Rendering/EntityRenderPlanner.cpp`
- `src/Rendering/WorldTextureStore.cpp`
- Map validation/composition entry point.

#### Uygulama adimlari

1. Renderer'in ham JSON'dan okudugu alanlar envanterlenir:
   - tilesets,
   - static tiles/auto tiles,
   - level/layer offsets,
   - entity prototype source rect/display size/pivot,
   - ramp render geometry,
   - `OnRampP*` tile groups,
   - shoreline/foam girdileri.
2. Bu veriler `src/Map` tarafinda typed DTO'lara bir kez parse edilir.
3. Asset path resolution loader/authoring boundary'de tamamlanir.
4. `RenderSceneBuilder`, typed DTO -> `RenderScene` converter olur.
5. `RenderSceneBuilder` gameplay kind/lifetime karari vermez.
6. `RenderScene::entityPrototypes` snapshot rendering icin authoritative olur.
7. `RenderScene::entities` gecici fallback olarak tutulur, fakat build
   basarisi buna bagli olmaz.
8. Runtime resource/pickup prototype'lari katalogdan eklenmeye devam eder.
9. Raw `AuthoredWorldDto::project` alani tum consumer'lar typed veriye
   gectiginde silinir.
10. `src/Rendering` altinda `SimpleJson` ve `LdtkProjectSource` include/search
    sonucu sifirlanir.

#### Ramp koruma stratejisi

- `RampTraversalGeometry` physics/navigation tarafinda degismez.
- `RenderRampGeometry` presentation tarafinda degismez.
- Loader yalnizca ayni authored veriyi iki typed output'a normalize eder.
- Pentagon mask, protected cells ve `OnRampP*` baglantisi mevcut algoritmanin
  ciktisiyla karsilastirilir.
- Bu fazda ramp sort/mask algoritmasi refactor edilmez.

#### Empty-instance level davranisi

Gecerli build kosulu su kavramlara dayanmalidir:

- topology gecerli,
- gerekli static tileset/terrain verisi mevcut,
- runtime-spawnable entity kinds icin prototype/catalog verisi mevcut.

`outScene.entities.empty()` tek basina hata degildir.

#### Kapsam disi

- Yeni render backend.
- Ramp mask algoritmasini optimize etmek.
- Animation timing verisini yeniden tasarlamak.
- EntityVisualCatalog'u generic asset framework'e cevirmek.

#### Risk ve azaltma

Risk: Stable tile order veya layer offset kaybolabilir.  
Azaltma: Typed DTO stable order ve resolved world position'i explicit tasir;
builder tekrar layer semantigi cikarmaya calismaz.

Risk: Prototype ile authored instance boyut/pivot farki gorunumu degistirir.  
Azaltma: Entity definition'daki display size ve pivot prototype'a normalize
edilir; her kind icin visual smoke-test yapilir.

#### Exit gate

- Entity instance'i olmayan map validate olur.
- Runtime hero/unit/resource/pickup prototype ile render edilir.
- `RenderSceneBuilder` ham LDtk JSON bilmez.
- `AuthoredWorldDto` raw project saklamaz.
- Terrain, foam, ramps ve occlusion baseline ile aynidir.

### Phase 3 - ScenarioDefinition ve runtime bootstrap

Tahmini efor: 1 gun.  
Bagimlilik: Phase 1; tercihen Phase 2.  
Blokladigi fazlar: Phase 8-10.

#### Amac

Yeni oyun baslangic durumunu level dosyasindan ayirmak. Hero, ilk castle ve
baslangic unit'leri typed scenario verisi ile runtime spawn etmek.

#### Mevcut problem

- Compatibility seed halen LDtk entity placement'larindan geliyor.
- Map dosyasi olmadan baslangic roster'i tanimlanamiyor.
- Save-game ile new-game arasinda ortak restoration/spawn contract'i yok.
- Control slot ve AI route binding initial placement akisi ile dolayli bagli.

#### Hedef model

```cpp
enum class ScenarioRole
{
    None,
    PlayerHero,
    StartingCastle,
    StartingWorker
};

struct ScenarioEntitySpec
{
    EntitySpawnSpec spawn;
    ScenarioRole role = ScenarioRole::None;
    std::optional<PatrolRouteDefinition> patrol;
    std::optional<Order> initialOrder;
};

struct ScenarioDefinition
{
    std::string id;
    std::uint32_t randomSeed = 0;
    std::vector<ScenarioEntitySpec> startingEntities;
    std::vector<ResourcePopulationProfileId> populations;
};
```

#### Hedef dosyalar

- Yeni `src/Gameplay/ScenarioDefinition.hpp` veya daha uygun bootstrap-owned
  typed model.
- `src/Bootstrap/ScenarioCatalog.*`
- `src/Bootstrap/WorldBootstrap.*`
- `src/Gameplay/GameSession.*`
- `src/Gameplay/ControlAssignments.*` varsa ilgili dosya.
- `src/Gameplay/AiIntentSystem.*`
- `main.cpp`/composition yalnizca scenario secimi gerekiyorsa.

#### Uygulama adimlari

1. Mevcut level acilisinda gerekli minimum initial entity seti belirlenir.
2. Bu set `DefaultScenario` typed kataloguna kopyalanir.
3. Scenario entity'leri `GameWorld::spawn` ile olusturulur.
4. Spawn sonucu `ScenarioRole -> EntityId` mapping'i kurulur.
5. `ControlAssignments`, numeric ID veya registry sirasi yerine role sonucunu
   kullanir.
6. Patrol route ve initial order spawn sonrasi ilgili component/system'e bind
   edilir.
7. Compatibility LDtk seed config flag veya ayri adapter arkasina alinir.
8. Default runtime flow scenario'yu authoritative yapar.
9. Validator hem scenario'lu hem entitiesiz map boot senaryosunu calistirir.

#### Baslangic pozisyonu karari

Baslangic entity position'lari uc sekilde tanimlanabilir:

1. Tam koordinat scenario katalogunda.
2. LDtk'de gameplay entity olmayan named anchor noktasi + scenario offset.
3. Save-game'den restore edilen world position.

Oneri: Ilk pass'te tam koordinat typed katalogda kullanilsin. Level designer
icin anchor ihtiyaci gercekten ortaya cikarsa `PlayerStart`, `CastleStart`
gibi topology metadata'si eklenebilir. Anchor, canli entity instance'i
degildir.

#### Kapsam disi

- Save serialization implementasyonu.
- Production/resource population feature'lari.
- Generic scenario scripting dili.
- Runtime mod/plugin loader.

#### Risk ve azaltma

Risk: Map layout degisince scenario koordinatlari gecersiz kalir.  
Azaltma: Scenario spawn validator terrain level, footprint ve collision
uygunlugunu boot sirasinda kontrol eder. Gerekirse daha sonra authored anchor
kullanilir.

#### Exit gate

- New game LDtk gameplay instance'i olmadan hero/castle/initial roster ile
  acilir.
- Control slots scenario role uzerinden baglanir.
- Runtime unit route olmadan guvenli idle olur.
- Compatibility seed default flow'da kullanilmaz.
- Scenario spawn failure acik hata verir; sessiz eksik world olusmaz.

### Phase 4 - Runtime world mutation lifecycle

Tahmini efor: 1-2 gun.  
Bagimlilik: Phase 1 ve Phase 3.  
Blokladigi fazlar: Phase 6-8.

#### Amac

Birden fazla gameplay sistemi entity spawn/remove etmeye basladiginda registry,
collision, navigation reservations ve event'lerin ayni frame icinde tutarli
kalmasini saglamak.

#### Neden bu faz gerekli

Bugun zaten farkli mutation yollari var:

- building placement `world.spawn` kullaniyor,
- harvest pickup spawn ediyor,
- depleted source registry ve collision'dan kaldiriliyor,
- pickup collection entity'yi kaldiriyor.

Production ve resource population eklendiginde bu sayi artacak. Her sistemin
`entities.remove`, `collisionWorld.removeBody` ve event sirasini kendi basina
yonetmesi drift yaratir.

#### Hedef model

```cpp
struct SpawnEntityMutation
{
    EntitySpawnSpec spec;
    SpawnReason reason;
    EntityId requestedBy;
};

struct RemoveEntityMutation
{
    EntityId entity;
    RemovalReason reason;
};

using WorldMutation = std::variant<
    SpawnEntityMutation,
    RemoveEntityMutation>;

using WorldMutationBuffer = std::vector<WorldMutation>;
```

Bu buffer UI intent'i veya AI order'i degildir. Authoritative system'in
onaylanmis lifecycle sonucunu guvenli frame noktasinda uygulamak icin
transient mutation datasidir.

#### Pipeline checkpoint'leri

Mevcut pipeline davranisini korumak icin iki acik checkpoint gerekebilir:

1. Pre-physics mutations:
   - confirmed building placement,
   - tamamlanmis production,
   - suresi dolmus resource respawn.
   Bunlar collision snapshot kurulmadan once uygulanir ve ayni frame collider
   olabilir.
2. Post-interaction mutations:
   - harvest drop,
   - depleted entity removal,
   - pickup removal.
   Bunlar iteration bittikten sonra toplu uygulanir. Collision view ya
   kontrollu update edilir ya da sonraki frame yeniden kurulur.

Checkpoint sayisi ihtiyac kadar olmalidir; generic scheduler kurulmaz.

#### Hedef dosyalar

- `src/Gameplay/SimulationPipeline.*`
- Yeni `src/Gameplay/WorldMutation.hpp`
- Gerekirse `src/Gameplay/WorldMutationSystem.*`
- `src/World/GameWorld.*`
- `src/Gameplay/BuildingPlacementSystem.*`
- `src/Gameplay/ResourceHarvestSystem.*`
- `src/Gameplay/PickupSystem.*`
- `src/Gameplay/CollisionBodyAdapter.*`

#### Uygulama adimlari

1. Mevcut spawn/remove cagrilari ve gereken same-frame davranis listelenir.
2. Mutation data turleri eklenir; gereksiz generic payload kullanilmaz.
3. Systems registry'yi iteration ortasinda silmek yerine buffer'a yazar.
4. `WorldMutationSystem` veya pipeline helper mutation'lari sirayla uygular.
5. Spawn sonucunda ID gerekiyorsa result listesi/event ile producer'a
   bildirilir.
6. Collision body ekleme/cikarma tek checkpoint sahibine tasinir.
7. Resource reservation ve navigation cancellation removal oncesi temizlenir.
8. Duplicate remove ve gecersiz ID idempotent/no-op kuraliyla ele alinir.
9. `EntitySpawnedEvent` ve `EntityRemovedEvent` yalnizca mutation basariliysa
   uretilir.

#### Event kurali

- Request/mutation basarisizsa confirmed event yoktur.
- `EntityDefeatedEvent`, entity remove edilmeden onceki gameplay fact'tir.
- `EntityRemovedEvent`, registry lifetime sonucudur.
- Presentation/audio confirmed eventleri okuyabilir; lifecycle karari vermez.

#### Kapsam disi

- Transactional database.
- Undo/redo command sistemi.
- Her component mutation'ini buffer'a tasimak.
- Movement/health gibi normal per-frame state degisimlerini world mutation
  yapmak.

#### Risk ve azaltma

Risk: Bir frame gecikme animation veya collision davranisini degistirebilir.  
Azaltma: Pre/post checkpoint mevcut pipeline yorumlari ve same-frame building
blocking davranisina gore konumlandirilir.

Risk: Spawn result ID producer'a gec ulasir.  
Azaltma: Applied mutation result/event buffer'i ayni pipeline update'i icinde
doner; system raw pointer saklamaz.

#### Exit gate

- Systems registry'den iteration ortasinda entity silmez.
- Spawn/remove collision synchronization tek policy izler.
- Existing building, drop ve pickup davranisi korunur.
- Production ve population yeni lifecycle yolu disinda mutation yapamaz.
- Duplicate/stale remove frame'i bozmaz.

### Phase 5 - Runtime AI, route ve order initialization

Tahmini efor: yarim-1 gun.  
Bagimlilik: Phase 3; Phase 4 tavsiye edilir.  
Blokladigi fazlar: Runtime uretilen AI unit davranislari.

#### Amac

Runtime uretilen pawn/warrior/lancer'in LDtk `MovesTo` veya authored spawn
listesine ihtiyac duymadan guvenli state ile baslamasi.

#### Mevcut problem

- `AiIntentSystem::configure` `world.map().entitySpawns` tarayarak route bind
  ediyor.
- Runtime uretilen entity bu listede yok.
- Route, order ve intent sinirlari kolayca karisabiliyor.

#### Hedef davranis

- Spawn edilen controllable/player entity: input intent producer tarafindan
  kontrol edilir.
- Spawn edilen AI unit, initial order yoksa `Idle` olur.
- Persistent gorev `OrderComponent` icinde tutulur.
- AI/order system her frame order'i transient intent'lere cevirir.
- Patrol route gerekiyorsa route data component/order icinde yasar.
- A* ve ramp navigation, actor kind'dan bagimsiz mevcut navigation agent
  contract'ini kullanir.

#### Hedef dosyalar

- `src/Gameplay/AiIntentSystem.*`
- `src/Entity/Order.hpp`
- `src/Entity/OrderComponent.hpp`
- `src/Entity/NavigationAgentComponent.hpp`
- `src/Gameplay/OrderSystem.*` mevcutsa veya eklenecekse.
- `src/Bootstrap/EntityAssemblyCatalog.cpp`
- Scenario/production spawn initialization sahibi.

#### Uygulama adimlari

1. Existing order ve intent turlerinin sorumluluk tablosu yazilir.
2. `AiIntentSystem::configure(world)` map spawn taramasindan temizlenir.
3. Spawn sonrasi initialization typed bir request/result ile yapilir:
   - initial order,
   - optional route,
   - faction/control role.
4. Route-following state entity/component tarafinda stable ID ile saklanir.
5. Unit death/removal order ve navigation state'ini temizler.
6. Order target remove olursa stale order reset/fallback policy'si uygulanir.
7. Runtime produced unit icin no-order idle smoke test eklenir.

#### Order ve intent kurali

```text
"Barrack B, Warrior uret"        -> UI/gameplay intent
"Warrior W, area A'yi patrol et" -> persistent order
"W bu frame saga hareket et"     -> MoveIntent
"W hit frame'inde vurdu"         -> impact intent / confirmed event
```

Order, sadece AI'ya ozel bir pattern degildir; birden fazla frame yasayan
hedef bilgisidir. Player-controlled hero'nun anlik WASD hareketi order'a
cevrilmek zorunda degildir.

#### Kapsam disi

- Behavior tree framework.
- Goal-oriented action planning.
- Navigation algoritmasini yeniden yazmak.
- Her player inputunu persistent order yapmak.

#### Exit gate

- AI sistemi `MapRuntime` entity spawn verisini bilmez.
- Runtime spawned AI unit idle veya initial order ile deterministik baslar.
- Target removal stale order/navigation state birakmaz.
- Existing A* ve ramp traversal baseline'i korunur.

### Phase 6 - Building production sistemi

Tahmini efor: 1-2 gun.  
Bagimlilik: Phase 3, Phase 4 ve runtime AI icin Phase 5.  
Blokladigi fazlar: Gelismis economy/army gameplay.

#### Amac

Castle'dan pawn, barrack'tan warrior ve ileride archery'den uygun unit'leri
data-driven, queue tabanli ve runtime spawn kullanan bir sistemle uretmek.

#### Hedef veri modeli

```cpp
struct ProductionRecipe
{
    ProductionRecipeId id;
    EntityKind producerKind;
    EntityKind outputKind;
    float durationSeconds = 0.0f;
    ResourceCost cost;
};

struct ProductionQueueEntry
{
    ProductionRecipeId recipe;
    float remainingSeconds = 0.0f;
};

struct ProductionComponent
{
    std::deque<ProductionQueueEntry> queue;
    std::size_t capacity = 1;
    ProductionState state = ProductionState::Idle;
};
```

#### Intent ve eventler

Requests:

- `QueueProductionIntent { producer, recipe }`
- `CancelProductionIntent { producer, queueIndex }` gerekirse daha sonra.

Confirmed facts:

- `ProductionQueuedEvent`
- `ProductionBlockedEvent` yalnizca UI feedback gerekiyorsa.
- `ProductionCompletedEvent { producer, spawnedEntity }`
- Genel `EntitySpawnedEvent` lifecycle tarafindan uretilir.

#### Hedef dosyalar

- Yeni `src/Entity/ProductionComponent.hpp`
- Yeni `src/Gameplay/ProductionProfileCatalog.*`
- Yeni `src/Gameplay/ProductionSystem.*`
- `src/Gameplay/GameplayIntent.hpp`
- `src/Gameplay/GameplayEvent.hpp`
- `src/Bootstrap/EntityAssemblyCatalog.cpp`
- `src/Gameplay/SimulationPipeline.*`
- `src/UI/WorldUiInteraction.*` ve ilgili view model/menu profilleri.
- `SFML3.vcxproj` ve `.filters`.

#### Uygulama adimlari

1. Producer capability assembly profile'a `ProductionComponent` olarak
   eklenir.
2. Recipe catalog producer/output/cost/time bilgisini tutar.
3. UI mevcut selected building view modelinden recipe butonlari uretir.
4. UI yalnizca `QueueProductionIntent` gonderir.
5. `ProductionSystem` su validasyonlari yapar:
   - producer ID gecerli,
   - producer tamamlanmis ve aktif,
   - recipe producer'a ait,
   - queue capacity uygun,
   - economy cost yeterli.
6. Cost tek authoritative noktada dusulur.
7. Timer yalnizca simulation dt ile ilerler.
8. Completion'da `SpawnPointResolver` candidate noktalarini bounded olarak
   dener.
9. Uygun nokta yoksa queue entry silinmez; `Blocked` olur ve sabit aralik/
   budget ile yeniden denenir.
10. Spawn mutation basarili olunca queue pop edilir ve event uretilir.
11. Runtime AI unit Phase 5 contract'i ile idle/initial order alir.

#### Spawn point kurali

- Producer ile ayni logical level.
- Producer collider'inin disinda.
- Terrain ve static collision acisindan gecerli.
- Diger entity footprint'leriyle cakismiyor.
- Ramp portal/corridoru bloke etmiyor.
- Sinirli candidate seti; sinirsiz spiral/while loop yok.

#### Economy atomicity

Cost'un queue aninda mi completion'da mi odenecegi gameplay karari olmalidir.
Oneri: queue kabul edildiginde reserve/deduct et. Cancel varsa refund policy
profilde tanimlanir. Spawn blocked ise maliyet tekrar alinmaz.

#### Kapsam disi

- Generic crafting framework.
- Upgrade tree.
- Network replication.
- Unit cap sistemi; gercek ihtiyacla ayri eklenir.

#### Risk ve azaltma

Risk: Spawn point aramasi frame spike yapar.  
Azaltma: Candidate sayisi ve frame basina test budget'i profilde sinirlidir.

Risk: UI recipe catalogu ile gameplay catalogu drift eder.  
Azaltma: UI immutable production view modelini authoritative gameplay/catalog
projection'undan alir; duplicate recipe listesi tutmaz.

#### Exit gate

- Castle/Pawn ve Barrack/Warrior switch hardcode olmadan uretilir.
- UI dogrudan entity spawn etmez.
- Blocked producer oyunu dondurmaz.
- Spawned unit collision/render/AI initialization ile tam entity olur.
- Cost ve queue state tek authoritative system tarafindan yonetilir.

### Phase 7 - Resource population, depletion ve respawn

Tahmini efor: 2-3 gun.  
Bagimlilik: Phase 3 ve Phase 4.  
Blokladigi fazlar: Dynamic economy balancing ve persistence.

#### Amac

Tree, bush, sheep ve gold gibi resource source'larin LDtk'de sonsuz kalan
statik instance'lar yerine runtime population olarak uretilmesi, tukenmesi ve
yenilenmesi.

#### Sorumluluk ayrimi

- `ResourceHarvestSystem`: hit, damage, depletion ve drop sonucu.
- `ResourcePopulationSystem`: hedef population, respawn timer ve yeni source
  placement'i.
- `ResourceProfileCatalog`: source gameplay stats/depletion policy.
- `ResourcePopulationCatalog`: kac tane, nerede, ne siklikta dogabilecegi.
- `GameWorld`/mutation lifecycle: gercek spawn/remove.
- Renderer: snapshot state'ini cizer; respawn karari vermez.

#### Hedef modeller

```cpp
struct ResourcePopulationProfile
{
    ResourcePopulationId id;
    EntityKind sourceKind;
    int level = 0;
    int desiredAliveCount = 0;
    float minRespawnDelay = 0.0f;
    float maxRespawnDelay = 0.0f;
    int placementAttemptBudgetPerFrame = 0;
    ResourcePlacementRuleId placementRule;
};

struct PendingResourceRespawn
{
    ResourcePopulationId population;
    float remainingSeconds = 0.0f;
};
```

#### Placement region secenekleri

1. Tum levelde belirli `CellRole` kosullari.
2. Scenario tarafinda typed rectangle/polygon region.
3. LDtk'de canli entity olmayan dedicated spawn-zone IntGrid/region
   metadata'si.

Oneri: Terrain collision `CellRole` degerlerini resource semantigiyle
sisirmenin yerine ayri `ResourceSpawnZone` maskesi kullan. Bu maske level
design verisidir, runtime resource instance'i degildir.

#### Placement validator kurallari

- Candidate hedef level'in allowed zone'unda.
- Prefab footprint map bounds icinde.
- Terrain/static collision ile cakismiyor.
- Mevcut entity collider'lariyla cakismiyor.
- Ramp portal/corridor/protected cell uzerinde degil.
- Building exclusion radius'ina uyuyor.
- Gerekirse ayni kind minimum spacing'e uyuyor.

A* bu validatorin parcasi degildir. Spawn edilecek source'un player veya pawn
tarafindan hemen ulasilabilir olmasi isteniyorsa pahali path query her
candidate icin yapilmaz. Bunun yerine topology connected-component etiketi
veya seyrek background validation kullanilir. Ilk implementasyonda allowed
zone tasarimi reachable alanlari garanti etmelidir.

#### Hedef dosyalar

- Yeni `src/Gameplay/ResourcePopulationProfile.hpp`
- Yeni `src/Gameplay/ResourcePopulationCatalog.*`
- Yeni `src/Gameplay/ResourcePopulationSystem.*`
- Yeni/ortak `src/Gameplay/EntityPlacementValidator.*` gerekirse.
- `src/Gameplay/GameplayEvent.hpp`
- `src/Gameplay/SimulationPipeline.*`
- `src/Gameplay/GameSession.*` population runtime state icin.
- `src/Map` spawn-zone typed DTO gerekiyorsa.
- Project ve filters dosyalari.

#### Uygulama adimlari

1. Her resource source kind icin population profile yazilir.
2. Scenario hangi population profile'larinin aktif oldugunu secer.
3. Initial population ayni bounded placement sistemiyle spawn edilir veya
   scenario fixed seed ile baslatilir.
4. `EntityDefeatedEvent` population tarafindan gozlemlenir.
5. Remove/replace policy tamamlaninca pending respawn timer eklenir.
6. Timer doldugunda candidate search frame budget ile ilerler.
7. Candidate bulunduysa spawn mutation uretilir.
8. Spawn basarisizsa timer sifirlanmaz; sonraki retry kontrollu devam eder.
9. Spawn basariliysa active count ve deterministic RNG state guncellenir.
10. Population system stale entity ID saklamaz; removal event veya registry
    query ile temizlenir.

#### Depletion policy ile iliski

- `RemoveEntity`: source gider; population yeni instance'i daha sonra baska
  yerde spawn edebilir.
- `LeaveDepletedCollider/visual`: stump gibi kalinti ayri lifetime policy ile
  kalabilir. Yeni source ayni entity olmak zorunda degildir.
- Gelecekte `RecoverInPlace` gerekiyorsa ayri policy olarak eklenir; ilk
  implementasyonda tum kind'lara zorla uygulanmaz.

#### Determinizm ve performans

- RNG seed `ScenarioDefinition` veya save state'ten gelir.
- Candidate iteration ve RNG call sayisi budget disinda buyumez.
- Birden fazla population ayni frame aktifse round-robin veya global budget
  paylasimi kullanilir.
- Uc pawn ayni anda resource bitirdiginde population sistemi ayni frame buyuk
  pathfinding taramasi yapmaz.

#### Kapsam disi

- Biome simulation.
- Growth animation stages; ayri feature.
- Ecosystem AI.
- Her candidate icin A* reachability aramasi.

#### Risk ve azaltma

Risk: Random placement hic nokta bulamayip her frame pahali tarama yapar.  
Azaltma: Global/per-population budget, retry cooldown ve diagnostics sayaci.

Risk: Resource ramp veya building icinde dogar.  
Azaltma: Tek `EntityPlacementValidator`, footprint-aware checks ve ramp
exclusion metadata'si.

#### Exit gate

- Map entity instance'i olmadan tree/sheep/gold population olusur.
- Depletion sonrasi configured delay ile yeni ID spawn edilir.
- Ulasilamayan/dolu zone frame spike yaratmaz.
- Drop/pickup davranisi degismez.
- Population state deterministic seed ile tekrar edilebilir.

### Phase 8 - Save/load-ready runtime world state

Tahmini efor: 1-2 gun contract tasarimi; serialization daha genis olabilir.  
Bagimlilik: Phase 3, 4, 6 ve 7'nin state contract'lari.  
Blokladigi fazlar: Gercek save-game feature'i.

#### Amac

LDtk'nin mutable runtime state icin kullanilmasini tamamen engelleyecek
persistence sinirini tanimlamak. Bu fazda tam UI/save slot sistemi zorunlu
degildir; once hangi state'in saklanacagi typed hale gelir.

#### Authoritative save state

- Scenario/map ID ve schema version.
- Runtime entity instance'lari:
  - stable save ID veya serialized runtime identity,
  - kind,
  - transform/level/facing,
  - health/resource state,
  - building/production state,
  - relevant order/navigation destination state.
- Stockpile/economy.
- Resource population timers ve RNG state.
- Scenario progression.

Save state'e girmemesi gerekenler:

- SFML texture/sprite/render command.
- Raw LDtk JSON.
- Collision broadphase/body cache.
- A* open/closed working set; route yeniden hesaplanabilir.
- Frame-local intents/events.
- UI hover/pressed state.

#### Hedef akis

```text
New Game:
LDtk topology + ScenarioDefinition -> GameWorld

Load Game:
LDtk topology + SavedWorldState -> GameWorld

Her iki yol:
same EntityFactory + GameWorld spawn/restore boundary
```

#### Uygulama adimlari

1. `SavedWorldState` typed DTO'su rendering/gameplay objectlerinden bagimsiz
   tanimlanir.
2. Her component icin persistence gereksinimi tablosu cikarilir.
3. Runtime `EntityId` ile save identity ayni kabul edilmez; reference remap
   plani tanimlanir.
4. Ilk pass in-memory capture/restore validator'i olabilir.
5. Restore iki geciste yapilir:
   - entity'leri spawn et ve old-save-ID -> new-EntityId mapping kur,
   - orders/targets/references mapping ile bagla.
6. Population RNG/timer state restore edilir.
7. Collision/navigation runtime cache'leri restored entity registry'den
   yeniden kurulur.

#### Kapsam disi

- Cloud save.
- Backward compatibility'nin tum surumleri.
- Binary compression.
- UI save slot tasarimi.

#### Exit gate

- Runtime world state LDtk dosyasina yazilmaz.
- In-memory capture/restore ayni temel entity/population/production state'ini
  kurar.
- Raw pointers veya render resources save DTO'ya sizmaz.
- Reference remap stale target uretmez.

### Phase 9 - Legacy LDtk entity instance yolunu kaldir

Tahmini efor: yarim-1 gun.  
Bagimlilik: Phase 2, Phase 3 ve Phase 7.  
Blokladigi fazlar: Final architecture cleanup.

#### Amac

Compatibility amacli tutulan authored entity placement ve runtime ID mapping
yolunu tamamen silmek. `map.ldtk` gameplay boot icin entity instance gerektirmez.

#### Silinecek veya sadeleşecek alanlar

- `AuthoredEntityDto` instance mapping'i.
- `LegacyAuthoredScenarioSeed`.
- `MapRuntime::entitySpawns` kalmissa tamamen.
- `EntitySpawn` icindeki authored ID/movement metadata legacy'si.
- `RenderScene::entities` per-instance visual yolu gereksizse.
- `RenderSceneBuilder::findEntityId` benzeri source-instance lookup.
- `AiIntentSystem` authored route compatibility code'u.
- Map validator'daki "en az bir entity instance" varsayimi.

#### Map content temizligi

- Tree, bush, sheep ve gold placements runtime population tarafindan gelir.
- Warrior/lancer/pawn runtime scenario veya production tarafindan gelir.
- Building'ler scenario veya building placement/production gameplay'inden
  gelir.
- Debug reference entity'leri gerekiyorsa gameplay loader tarafindan ignore
  edilen acik bir authoring category/tag olur.
- Ramp entity/metadata'si topology oldugu icin kalir.

#### Uygulama adimlari

1. Runtime'da compatibility path kullanimi telemetry/log ile sifir oldugu
   dogrulanir.
2. Kod referanslari `rg` ile bulunur ve dar patchlerle silinir.
3. Mapin kopyasi veya version control recovery imkani teyit edilmeden LDtk
   instance'lari topluca silinmez.
4. Code cleanup validator'lardan once tamamlanir.
5. Entity instance'i olmayan `map.ldtk` ile full validation ve smoke test
   calistirilir.
6. Documentation ownership maddeleri guncellenir.

#### Risk ve azaltma

Risk: Bir kind'in tek visual prototype kaynagi dummy instance olabilir.  
Azaltma: Phase 2 prototype coverage validator'i Phase 9'un on kosuludur.

Risk: Initial gameplay content kaybolur.  
Azaltma: Scenario ve population entity count/kind raporu compatibility
baseline ile karsilastirilir.

#### Exit gate

- Gameplay boot LDtk entity instance'i parse etmez.
- Map bos entity layer'larla veya entity layer olmadan acilir.
- Tum runtime entity'ler scenario/production/population/drop yoluyla gelir.
- Source instance ID -> runtime EntityId mapping yoktur.

### Phase 10 - Prefab authoring kaynagi karari ve son temizlik

Tahmini efor: karar icin yarim gun; migration secenege gore 1-3 gun.  
Bagimlilik: Phase 9.  
Blokladigi fazlar: Yok; final architecture karari.

#### Amac

Entity collision, interaction ve attack-range cell geometry'sinin uzun vadeli
authoring kaynagini bilincli secmek. Runtime instance'larin LDtk'den gelmemesi,
prefab geometry'nin LDtk editoruyle hazirlanamayacagi anlamina gelmez.

#### Secenek A - `map.ldtk` entity definitions'ini prefab editoru olarak tut

Avantajlar:

- Mevcut 8 px enum-tag workflow korunur.
- Interaction/attack alanlari gorsel olarak author edilir.
- Yeni asset formatina gerek yoktur.

Dezavantajlar:

- Level project'i prefab katalogunu da tasir.
- Map loader topology ve prefab definition cikarmaya devam eder.
- Levelden bagimsiz unit/resource library yonetimi zorlasabilir.

#### Secenek B - Ayri `entity_prefabs.ldtk` authoring projesi

Avantajlar:

- `map.ldtk` saf level topology/render kaynagi olur.
- LDtk'nin gorsel enum authoring rahatligi korunur.
- Prefab library birden fazla map tarafindan paylasilir.

Dezavantajlar:

- Iki LDtk assetinin validation/composition akisi gerekir.
- Tileset path ve kind mapping kurallari acikca yonetilmelidir.

Bu proje icin uzun vadeli tavsiye, geometry authoring LDtk'de kalacaksa
Secenek B'dir.

#### Secenek C - Typed catalog/ayri data assetine tasi

Avantajlar:

- Runtime cataloglar tek kaynaktan gelir.
- LDtk tamamen level editoru olur.
- CI validation daha basit olabilir.

Dezavantajlar:

- 8 px interaction/attack cell'lerini elle veya yeni editorle tanimlamak daha
  zahmetli olabilir.
- Mevcut gorsel authoring avantajini kaybettirebilir.

#### Karar calismasi

1. Son eklenen uc entity kind icin kac dosyada degisiklik yapildigi olculur.
2. Geometry editinin ne kadar sik oldugu ve LDtk preview degeri yazilir.
3. Multi-map/prefab reuse ihtiyaci belirlenir.
4. Secenek A/B/C icin bir kind'lik spike yapilir; tum katalog migrate edilmez.
5. Validator maliyeti ve authoring ergonomisi karsilastirilir.
6. Karar `AGENTS.md` ve architecture docs'a yazilir.

#### Son cleanup

- `MapRuntime` adi gercekte yalniz topology ise `WorldTopology` olarak rename
  edilebilir.
- Transitional comments ve compatibility types silinir.
- Catalog ownership tekrar kontrol edilir; mega `EntityDefinition` yapisinda
  her seyi toplamak yerine consumer-owned catalogs korunur.
- Content addition checklist yeni runtime generation modeline gore
  guncellenir.

#### Exit gate

- Prefab geometry icin tek documented source of truth vardir.
- Runtime entity instance lifetime'i bu karardan bagimsiz kalir.
- Yeni kind eklemek dummy map instance'i gerektirmez.
- Map, prefab ve runtime state ownership'i dokumantasyonda celismez.

## 9. Degistirilmemesi gereken hassas davranislar

Bu refactor sirasinda asagidaki sistemlerin davranisi degistirilmeyecek:

- A* algoritmasi, node budget'i ve retry safety'leri.
- Navigation route/ramp secim kurallari.
- Ramp collision/traversal state machine.
- Ramp render occlusion ve pentagon mask kurallari.
- `OnRampP*`, `Tiles*` ve protected upper cell render semantigi.
- Interaction/attack enum alanlarinin mirror/facing kurallari.
- Worker hit timing ve attack/recover cadence.
- Tree stump ile remove-on-depletion policy farki.
- Wood drop/pickup akisi.

Topology modelini tasimak bu davranislari yeniden yazmak icin yetki degildir.

## 10. Ozellikle yapilmayacaklar

- Her servis icin `IWorld`, `INavigation`, `ICollision` interface'i eklemek.
- Tek bir `RampAuthority` god object olusturmak.
- Full ECS migration.
- Generic plugin/mod/JSON entity-definition framework'u kurmak.
- Resource respawn icin A* calistirmak.
- Sinirsiz random placement veya while-loop aramasi yapmak.
- UI'dan dogrudan `GameWorld::spawn` cagirmak.
- Runtime entity'yi yeniden LDtk instance ID ile tanimlamak.
- Topology refactoru ile ramp render/physics algoritmasini ayni diffte
  degistirmek.

## 11. Commit/pass sinirlari

Dirty worktree nedeniyle implementasyon dar ve geri izlenebilir pass'lere
ayrilmali. Onerilen logical commit sirasi:

1. `Document LDtk topology and runtime instance ownership`
2. `Separate topology, prefab geometry, and initial spawn seed`
3. `Spawn initial entities through GameWorld runtime path`
4. `Detach AI route binding from MapRuntime entity spawns`
5. `Allow render scenes without authored entity instances`
6. `Translate LDtk render JSON into typed authoring DTOs`
7. `Move initial world state into ScenarioDefinition`

Mevcut kullanici degisiklikleri bu commitleri hazirlamak icin resetlenmemeli
veya rewrite edilmemelidir.

## 12. Validation matrisi

| Degisiklik | Build | Map validator | Animation validator | Manuel smoke test |
| --- | --- | --- | --- | --- |
| DTO/header ayrimi | Evet | Evet | Gerekirse | Load + entity count |
| Bootstrap/spawn yolu | Evet | Evet | Hayir | Hero/unit/resource/pickup |
| AI route binding | Evet | Evet | Hayir | Patrol + runtime idle unit |
| Render prototype yolu | Evet | Evet | Evet | Tum kinds + depleted state |
| Typed render DTO | Evet | Evet | Evet | Terrain + ramp mask |
| Production sistemi | Evet | Evet | Ilgiliyse | Queue/block/spawn/cost |
| Resource population | Evet | Evet | Ilgiliyse | Deplete/delay/respawn/budget |

Komutlar:

```powershell
rtk cmd /c validate.bat
rtk .\x64\Debug\SFML3.exe --validate-map
rtk .\x64\Debug\SFML3.exe --validate-animations
```

Ek smoke-test senaryolari:

1. Authored entity instance'i olmayan level acilir.
2. Scenario seed hero ve castle'i runtime ID ile spawn eder.
3. Castle/Pawn ve Barrack/Warrior uretimi ayni spawn yolunu kullanir.
4. Ayni kind'dan birden fazla runtime entity prototype fallback ile cizilir.
5. Tree depleted olur, pickup duser, hero toplar ve pickup registry'den silinir.
6. Remove-on-depletion resource daha sonra yeni ID ile respawn olur.
7. Spawn noktasi doluysa oyun donmaz; budget sonraki frame'e aktarilir.
8. Ramp giris/cikis, collision level ve render mask baseline ile aynidir.

## 13. Definition of done

Bu roadmap tamamlandiginda:

- `GameWorld::map()` yalnizca topology/runtime terrain verisi sunar.
- LDtk loader runtime `EntityId` uretmez.
- `GameWorld::initialize` LDtk entity instance listesi taramaz.
- Initial entity'ler scenario/save state tarafindan spawn edilir.
- Runtime production, resource respawn ve pickup ayni entity creation sinirini
  kullanir.
- AI route/order state'i entity veya gameplay tarafinda yasar.
- Renderer ham LDtk JSON parse etmez.
- Entity cizmek icin level'a dummy instance koymak gerekmez.
- Entity silmek veya yeniden uretmek map authored state'ini degistirmez.
- Ramp ve IntGrid, LDtk level design'in authoritative omurgasi olarak kalir.

## 14. Yarin sabah ilk karar noktasi

Implementasyona baslarken ilk teknik karar su olmalidir:

> Mevcut LDtk entity placement'larini bir sure compatibility scenario seed
> olarak mi tutacagiz, yoksa hero/castle/ilk pawn pozisyonlarini hemen typed
> `ScenarioDefinition` kataloguna mi tasiyacagiz?

Onerilen secim: once compatibility seed ile davranisi koru, topology
ayrimini bitir ve validator'i yesil tut. Ardindan ayri bir pass'te
`ScenarioDefinition`'a gec. Bu, hassas ramp/render koduyla runtime generation
degisikligini ayni anda debug etme riskini azaltir.
