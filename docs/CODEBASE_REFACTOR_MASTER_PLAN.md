# Codebase refactor master plani

Tarih: 2026-08-29  
Durum: Uygulama devam ediyor; Faz 0 guardrail'lari, Faz 1 LDtk/render boundary
ve Faz 2 Pawn work responsibility split tamamlandi  
Kapsam: Faz 0 guardrail'lari ile Faz 1-6 mimari refactor programinin tamami

## 1. Bu dokumanin rolu

Bu dokuman projenin siradaki ana refactor programidir. Yalnizca LDtk'yi
anlatmaz. Asagidaki butun fazlari birlikte kapsar:

0. Davranisi characterization testleriyle sabitlemek.
1. LDtk ile rendering arasindaki raw JSON bagini temizlemek.
2. Pawn resource-work akisinin sorumluluklarini ayirmak.
3. Navigation'i yeni interface katmani eklemeden bolmek.
4. Gercek ihtiyac olusursa `GameManager` interaction/presentation
   sorumluluklarini ayirmak.
5. Combat genislerken target/effect/impact/projectile modelini buyutmek.
6. Yalnizca profiler sonucu gerektiginde storage ve runtime optimizasyonu
   yapmak.

Iliskili dokumanlar:

- `docs/GAMEPLAY_REFACTOR_MAP.md`: bugune kadar yapilan temel SoC
  refactorlarinin tarihcesi ve ownership haritasi.
- `docs/ECS_AND_PATTERN_DECISION.md`: neden simdilik full ECS ve pattern
  framework'u kullanilmadiginin karari.
- `docs/LDTK_RUNTIME_WORLD_REFACTOR_PLAN.md`: LDtk topology ile runtime entity
  lifecycle ayriminin odak plani.
- Bu dokuman: siradaki codebase-wide refactor fazlarinin execution plani.

Bu planin ana ilkesi:

> Once davranisi sabitle, sonra sinirlari daralt; yeni abstraction'i yalnizca
> gercek bir variation veya lifetime problemi varsa ekle.

## 2. Bugunku baseline

Projede hali hazirda dogru yonde kurulmus temeller var:

- `EntityRegistry`, runtime entity ownership'inin sahibidir.
- `BaseEntity`, behavior superclass'i degil transitional component
  aggregate'idir.
- `SimulationPipeline`, frame sirasini acik ve okunabilir tutar.
- Intent, order ve event kavramlari typed variant data ile temsil edilir.
- `WorldSnapshotBuilder`, live world ile rendering/UI arasinda immutable sinir
  kurar.
- A* aramalari budgetli/resumable `RoutePlanner` uzerinden calisir.
- Ramp physics, navigation ve rendering sorumluluklari ayri subsystem'lerde
  tutulur.
- Runtime pickup spawn ve collection akisi LDtk instance'ina ihtiyac duymaz.

Siradaki ana borclar:

- Otomatik characterization test katmani yoktur.
- `RenderSceneBuilder`, ham LDtk JSON'u yeniden parse eder.
- `PawnWorkSystem`, target acquisition ve execution state machine'i ayni
  yerde koordine eder.
- `Navigation::System::plan`, cok sayida route/ramp state transition'ini tek
  uzun methodda toplar.
- `GameManager`, world interaction ile presentation coordination'i birlikte
  tasir; su an yonetilebilir olsa da buyume noktasi bellidir.
- Combat target/effect modeli yeni enemy, damage ve projectile davranislari
  icin dardir.
- O(N) registry/collision/query akislari bugunku entity sayisinda kabul
  edilebilir; fakat henuz olculmus performans baseline'i yoktur.

## 3. Fazlar arasi bagimlilik

```text
Faz 0 - Characterization
  |
  +--> Faz 1 - LDtk/render boundary
  |
  +--> Faz 2 - Pawn work split
  |      |
  |      `--> Faz 3 - Navigation internal split
  |
  +--> Faz 4 - Conditional GameManager split
  |
  +--> Faz 5 - Feature-driven combat growth
  |
  `--> Faz 6 - Measurement-driven scaling
```

Faz 1 ile Faz 2 teknik olarak birbirinden bagimsizdir. Ancak ayni dirty
worktree'de paralel genis diffler yerine sirali ve validator-gated ilerlemek
onerilir.

Faz 3, Faz 2'den sonra yapilmalidir. Boylece navigation API'sini kullanan
worker execution akisi once daraltilir; navigation refactoru sirasinda caller
beklentisi daha nettir.

Faz 4, 5 ve 6 kosulludur:

- Faz 4 sadece `GameManager` gercekten buyumeye devam ederse.
- Faz 5 yeni combat feature'i uygulanacagi zaman.
- Faz 6 profiler kaniti olustuktan sonra.

## 4. Ortak mimari kurallar

Butun fazlar asagidaki kurallari korur.

### 4.1 Intent, order, event ve state ayrimi

```text
Input/UI/AI decision
  -> Intent: bu frame denenmesi istenen request
  -> System: authoritative validation ve mutation
  -> Event: gerceklesmis confirmed fact

Persistent AI goal
  -> Order
  -> execution state/FSM
  -> frame intentleri
```

- UI gameplay state mutate etmez.
- Intent execution davranisi tasimaz.
- Order bir frame request'i degil, persistent hedef bilgisidir.
- Event request degil, gerceklesmis sonuctur.
- Presentation event okuyabilir fakat gameplay karari vermez.

### 4.2 Entity ownership

- `EntityRegistry` tek runtime owner'dir.
- Cross-system reference `EntityId` kullanir.
- Systemler frame disina `BaseEntity*` cache etmez.
- Entity behavior `BaseEntity` virtual methodlarina tasinmaz.
- Component eklemek gercek bir runtime capability/state ihtiyacina dayanir.

### 4.3 Ramp siniri

- Physics: ramp entry, collision-level ve transition acceptance.
- Navigation: portal secimi ve route progression.
- Rendering: occlusion, stencil/mask ve draw order.
- Map/bootstrap: authored geometry normalization.

Bu sorumluluklar tek `RampAuthority` altinda birlestirilmez.

### 4.4 Refactor disiplini

- Her pass'te davranis korunur veya davranis degisikligi acikca belirtilir.
- Yeni interface, yalnizca ikinci implementation/test seam ihtiyaci varsa
  eklenir.
- Yeni class sayisi hedef degildir; once private function extraction
  tercih edilir.
- Performance optimization profiler olmadan yapilmaz.
- Yeni `.cpp/.hpp` dosyalari project ve filters dosyalarina eklenir.

## 5. Faz 0 - Davranisi sabitle

Oncelik: P0  
Tahmini efor: 1-2 gunluk ilk test harness + sonraki fazlarda incremental test  
Risk: Dusuk  
Sonraki butun fazlarin on kosulu: Evet

### 5.1 Amac

Yapisal refactorlarin ramp, A*, worker FSM, interaction slotlari ve resource
lifecycle davranisini sessizce bozmasini engellemek. Build basarisi davranis
dogrulamasi sayilmaz.

### 5.2 Test stratejisi

Harici buyuk bir framework zorunlu degildir. Ilk uygulama iki parcalidir:

1. Mevcut executable icinde window acmayan `--validate-gameplay` CLI modu.
2. Var olan CLI validator'larin structural map/animation kontrolleri.

Gameplay validator:

- Window acmaz.
- Texture/render context istemez.
- Kucuk synthetic world/collision/navigation fixture'lari kurar.
- Deterministic `dt`, grid ve entity ID kullanir.
- Basarisiz assertion'da non-zero exit code verir.

Validator:

- Gercek `Assets/map.ldtk` authoring/bootstrap zincirini kontrol eder.
- Asset/profile/prototype eksiklerini yakalar.
- Runtime behavioral unit test yerine gecmez.

### 5.3 Test proje yapisi

Baslangic yapisi:

```text
src/Validation/
  GameplayValidation.hpp/.cpp
```

Ilk iki A* characterization senaryosu bu dosyada tutulur. Senaryo sayisi
buyudukce `NavigationValidation`, `InteractionValidation` ve
`ResourceLifecycleValidation` olarak bolunur. Ayrica bir `SFML3Tests` project'i
ancak production executable link maliyeti veya fixture izolasyonu gercek bir
sorun olursa eklenir.

Test helper'lari production subsystemlerini taklit eden genis mock graph'i
kurmamalidir. Kucuk gercek `Navigation::Grid`, `CollisionWorld`,
`EntityRegistry` ve component aggregate'leri kullanmak daha degerlidir.

### 5.4 Oncelikli characterization senaryolari

#### A* budget ile `Pending -> Found`

Setup:

- Kucuk walkable 8 px grid.
- Baslangic ve hedef arasinda birden fazla node.
- Search quantum tek frame'de bitmeyecek kadar kucuk.

Assert:

- Ilk request `Pending` doner.
- Her update tanimli budget'tan fazlasini tuketmez.
- Sonlu sayida update sonra `Found` doner.
- Yol baslangic/goal ve walkability kurallarina uyar.

#### Ulasilamayan hedef bounded biter

Setup:

- Goal'u tamamen kapatan wall ring.
- Kucuk search budget.

Assert:

- Arama sonsuz `Pending` kalmaz.
- Sonuc `Unreachable`/esdeger terminal status olur.
- Ayni frame icinde sinirsiz retry yoktur.
- Cancel sonrasi active job/buffer temizlenir veya reuse pool'a doner.

#### Level 0 -> 1 ramp rotasi

Setup:

- Alt ve ust surface.
- Tek ramp link, iki portal ve gecerli corridor.
- Agent level 0, target level 1.

Assert:

- Route lower portal approach ile baslar.
- Agent ramp state'e commit olur.
- Exit level 1'dir.
- Exit tamamlaninca local target path devam eder.

#### Same-level 0 -> 1 -> 0 ramp detour

Setup:

- Level 0 direct path blocked.
- Iki ramp ile level 1 uzerinden gecis mumkun.
- Target tekrar level 0'dadir.

Assert:

- Planner same-level direct failure'dan sonra ramp detour secer.
- Ilk ramp cikisindan ikinci ramp girisine stage olusur.
- Agent hedef level'e geri doner.
- Ayni ramp'a aninda geri donen oscillation olusmaz.

#### Ramp uzerinde hedef degisimi

Setup:

- Agent ramp corridor icinde ve boundary'nin bir tarafinda.
- Aktif destination degistirilir.

Assert:

- Agent fiziksel konumuna uygun committed exit'i tamamlar.
- Ramp ortasinda ters direction flip/geri-inme loop'u olusmaz.
- Exit sonrasi yeni destination icin route yeniden planlanir.

#### Engellenen ramp yerine alternatif ramp

Setup:

- Iki uygun ramp.
- Ilk ramp entrance veya corridor dynamic entity ile blocked.
- Ikinci ramp acik.

Assert:

- Stall/rejection terminal olmayan loop yaratmaz.
- Rejected ramp state'i ayni query boyunca korunur.
- Alternatif ramp secilir.
- Retry budget frame spike yaratmaz.

#### Mirrored interaction/attack slot uretimi

Setup:

- Asimetrik authored/local cells.
- Facing left ve right.

Assert:

- Local X mirror pivot/width kuralina uyar.
- Tree gibi target'in uygun sag/sol slotlari uretilir.
- Actor target'in arkasindan veya gorsel olarak gecersiz yonden interact
  etmez.
- Lancer gibi 8-direction combat profili iki-direction worker varsayimina
  zorlanmaz.

#### Resource depletion -> drop -> Hero pickup

Setup:

- Worker, health'i bir hitte bitecek tree ve collector hero.
- Wood drop profile ve pickup collider.

Assert:

- Hit yalnizca impact intent aninda damage uygular.
- `EntityDefeatedEvent` ve `ResourceDroppedEvent` bir kez uretilir.
- Pickup runtime `EntityId` alir.
- Collector overlap sonrasi stockpile bir kez artar.
- Pickup collision ve registry'den kalkar.

#### Worker reservation temizligi

Setup:

- Ayni source'a reservation alan birden fazla worker.
- Source depletion veya order interruption.

Assert:

- Source reservation listesi temizlenir.
- Worker order/phase/navigation stale target tasimaz.
- Round-robin waiting queue duplicate worker biriktirmez.
- Sonraki acquisition baska source secebilir.

### 5.5 Test seam kurallari

- `friend test` veya production field'larini public yapmak son care olmalidir.
- Gerekirse algorithmic state'i kucuk value objectlere ayir.
- `std::chrono` wall-clock yerine explicit `dt` kullan.
- RNG gereken yerde seed inject et.
- Map/ramp fixture'lari production JSON'a bagli olmasin; gercek map ayrica
  validator ile test edilir.

### 5.6 Uygulama adimlari

1. [x] Headless `--validate-gameplay` target'i ekle.
2. [x] Basit assertion runner ve failure reporting yaz.
3. [x] A* pending/found ve dynamic-unreachable testlerini yesil yap.
4. Ramp route fixture helper'larini ekle.
5. Interaction slot tests ekle.
6. Resource lifecycle fixture ve reservation tests ekle.
7. [x] `validate.bat` gameplay, animation ve map validator'larini tek komutta
   calistiracak sekilde guncellendi.
8. Sonraki her faz, kendi refactorundan once eksik characterization testini
   ekler.

### 5.7 Kapsam disi

- Tum oyunu headless integration engine'e cevirmek.
- Pixel-perfect screenshot testleri.
- SFML window/input test automation'i.
- Coverage yuzdesini tek basina hedef yapmak.

### 5.8 Exit gate

- Yukaridaki dokuz kritik senaryo otomatik veya deterministic harness ile
  tekrar edilebilir.
- Full validation tek komutla calisir.
- Testler ramp/render algoritmasini yeniden implement etmez.
- Bir sonraki fazda yapisal split icin kirmizi/yesil feedback vardir.

## 6. Faz 1 - LDtk/rendering sinirini temizle

Oncelik: P1  
Tahmini efor: 2-4 gun, dar sub-pass'ler halinde  
Risk: Orta; ramp render ve layer order hassas  
On kosul: Faz 0 map/ramp/render guardrail'lari

### 6.1 Amac

Butun `SimpleJson` ve LDtk schema bilgisini `src/Map`/authoring katmaninda
tutmak. `RenderSceneBuilder` yalnizca typed authoring DTO'larini
`RenderScene`'e cevirmelidir.

Bu faz, runtime entity lifecycle planindan bagimsiz olarak raw data boundary
borcunu temizler. LDtk'nin uzun vadeli topology rolu icin ayrintili content
ownership kararlari `LDTK_RUNTIME_WORLD_REFACTOR_PLAN.md` icindedir.

### 6.2 Mevcut problem

- `AuthoredWorldDto` raw `LdtkProjectSource project` tasir.
- `RenderSceneBuilder.cpp` `SimpleJson::Value` kullanarak tileset, tile,
  definition ve instance verisini tekrar parse eder.
- Map loader ve renderer `Level_N`, entity identifier ve tileset kurallarini
  iki farkli yerde yorumlar.
- Asset path resolution rendering build'ine sizmistir.
- `RenderSceneBuilder` authored entity instance ile runtime ID eslestirir.
- Bos entity-instance level'i build failure sayilmaktadir.

### 6.3 Hedef DTO

```cpp
struct AuthoredWorldDto
{
    MapRuntime world;
    AuthoredRenderData render;
    std::vector<AuthoredEntityDto> entities; // gecis donemi
    std::vector<AuthoredRampDto> ramps;
};
```

`AuthoredRenderData` en az su typed verileri tasir:

- Resolved tileset asset path ve pixel dimensions.
- Terrain tile world position, source rect, level ve stable order.
- Layer category/offset sonucu; renderer identifier parse etmez.
- Entity visual prototype source rect, display size ve pivot.
- Gecis doneminde gerekli authored entity visual instance bilgisi.
- Resource overlay/depleted visual icin gereken asset references.
- Render ramp geometry ve occlusion mask.
- `OnRampP*` tile group baglantisi.
- Foam/shoreline builder icin normalize edilmis input.

### 6.4 Dependency hedefi

```text
LdtkProjectSource + SimpleJson
  -> LdtkWorldLoader / authoring translators
  -> AuthoredWorldDto + AuthoredRenderData
  -> WorldBootstrap
       |- GameWorld
       `- RenderSceneBuilder
            -> RenderScene
```

Forbidden:

```text
src/Rendering -> LdtkProjectSource
src/Rendering -> SimpleJson
src/Rendering -> LDtk identifier parsing
```

### 6.5 Hedef dosyalar

- `src/Map/AuthoredWorldDto.hpp`
- Yeni `src/Map/AuthoredRenderData.hpp` veya esdeger dar DTO dosyalari.
- `src/Map/LdtkWorldLoader.cpp`
- `src/Map/LdtkProjectSource.*`
- `src/Rendering/RenderSceneBuilder.*`
- `src/Rendering/RenderScene.*`
- `src/Rendering/ShorelineFoamBuilder.*` typed input gerekiyorsa.
- `src/Bootstrap/WorldBootstrap.*`
- Map validation entry point.

### 6.6 Sub-pass A - Tileset ve asset path translation

1. Renderer'in kullandigi tileset alanlarini listele.
2. Loader resolved path, UID, identifier ve pixel size'i DTO'ya yazar.
3. `RenderSceneBuilder` tileset JSON okumak yerine vector'u kopyalar/cevirir.
4. Runtime catalog assetlerinin eklenmesi rendering-owned kalabilir; fakat
   LDtk path resolution kullanmaz.
5. Missing asset error'u typed context ile raporlanir.

Exit:

- Tileset kurmak icin renderer raw project root okumaz.

### 6.7 Sub-pass B - Static tile/layer translation

1. Layer offset ve level index Map tarafinda resolve edilir.
2. `autoLayerTiles` ve `gridTiles` typed tile DTO'ya normalize edilir.
3. Stable order DTO'da explicit olur.
4. Wall/ground/render-layer semantic decision bir kez yapilir.
5. Foam input ayri typed DTO ise builder ona gecirilir.

Exit:

- `RenderSceneBuilder` `Level_` prefix veya layer identifier parse etmez.
- Terrain draw count/order baseline ile aynidir.

### 6.8 Sub-pass C - Entity prototype ve instance visual translation

1. Entity definition `kind`, tileset, rect, size ve pivot loader'da typed olur.
2. `EntityVisualCatalog` animation/partition policy'nin sahibi kalir.
3. Builder authored layout ile rendering catalogunu compose eder.
4. Runtime snapshot entity'si `EntityKind` prototype fallback kullanir.
5. Build basarisi authored `RenderScene::entities` listesinin dolu olmasina
   bagli olmaz.

Exit:

- Dummy LDtk entity instance olmadan runtime kind render edilebilir.

### 6.9 Sub-pass D - Ramp render DTO

1. Authored ramp geometry loader'da bir kez normalize edilir.
2. Physics ve rendering icin ayri typed outputs korunur.
3. Protected upper cells ve on-ramp tile group relation DTO'da explicit olur.
4. `RampOcclusionComposer` veya mask algoritmasi degistirilmez.

Exit:

- Render ramp kodu LDtk identifier/tag okumaz.
- Mevcut ramp mask characterization testleri yesildir.

### 6.10 Sub-pass E - Raw project'i sil

1. `src/Rendering` altinda `SimpleJson`/`LdtkProjectSource` aramasi yap.
2. Kalan her consumer typed DTO'ya tasinir.
3. `AuthoredWorldDto::project` silinir.
4. Raw source loader scope'u disina cikmaz.
5. Map validator typed outputlari dogrular.

### 6.11 Riskler

#### Tile stable order kaybi

Azaltma: Order'i renderer'da yeniden cikarmak yerine loader DTO'sunda tasir.

#### Pivot/source rect drift

Azaltma: Her entity kind icin authored prototype ile runtime render sonucu
validation/smoke test edilir.

#### Ramp render regression

Azaltma: Geometry value move edilir, algoritma ayni pass'te refactor edilmez.

#### Dev diff

Azaltma: A-E sub-pass'leri ayri logical commit olur. Bir sub-pass yesil olmadan
sonraki baslamaz.

### 6.12 Exit gate

- `src/Rendering` ham LDtk JSON bilmez.
- `AuthoredWorldDto` raw project saklamaz.
- Entity instance'i olmayan map validate olur.
- Runtime entity prototype fallback ile cizilir.
- Terrain, foam, ramp mask ve animation validation yesildir.

### 6.13 Uygulama sonucu - 2026-08-29

Durum: Tamamlandi.

- `AuthoredRenderData` tileset, layer/tile, entity prototype ve gecis donemi
  instance visual verisini typed olarak tasiyor.
- `LdtkWorldLoader`, LDtk identifier/schema bilgisini bir kez yorumlayip bu
  DTO'yu dolduruyor; asset path resolution Map/authoring sinirinda bitiyor.
- `RenderSceneBuilder` artik `SimpleJson`, `LdtkProjectSource`, `Level_N`,
  `OnRampP*` veya `Foam` identifier parsing'i yapmiyor.
- `AuthoredWorldDto::project` kaldirildi. Raw project source loader ve
  composition scope'u disina cikmiyor.
- Build basarisi authored entity instance listesinin dolu olmasina bagli
  degil; runtime prototype yolu authoritative olmaya devam ediyor.
- Ramp traversal, pentagon mask ve occlusion algoritmalari degistirilmedi;
  yalnizca mevcut authored girdiler typed boundary uzerinden tasindi.

Dogrulama:

- `validate.bat` basarili: Debug x64 build, gameplay characterization,
  animation validation ve map validation.
- Render characterization baseline'i korundu: `tiles=984`, `prototypes=24`,
  `resourceVisuals=4`, `entities=32`, `onRampGroups=2`.
- Ayrica typed zero-instance fixture `tiles=1`, `entities=0` ile basarili
  `RenderScene` build ettigi icin authored gameplay instance zorunlulugunun
  kalktigi otomatik olarak dogrulandi.
- `src/Rendering` ve `src/Bootstrap` altinda raw `SimpleJson`/
  `LdtkProjectSource` consumer'i kalmadi.
- Runtime penceresinde terrain/layer order ve ramp occlusion icin manuel
  gorsel smoke test halen release-oncesi checklist maddesidir; otomatik
  validator sayim ve schema/calisabilirlik guardrail'ini saglar.

## 7. Faz 2 - Pawn work akisini ayir

Oncelik: P1  
Tahmini efor: 2-3 gun  
Risk: Orta; resource selection, reservation ve attack cadence hassas  
On kosul: Faz 0 resource/reservation tests

### 7.1 Amac

`PawnWorkSystem` public facade olarak kalirken target acquisition ile mevcut
order execution sorumluluklarini ayirmak. Order, FSM state ve frame intent
kavramlarini kod yapisinda gorunur hale getirmek.

### 7.2 Mevcut sorumluluklar

Bugunku `PawnWorkSystem.cpp` su isleri birlikte yapiyor:

- Pawn/job/capability validation.
- Rejected target/ramp state'i.
- Round-robin waiting worker secimi.
- Resource candidate ve interaction slot query.
- Reservation alma/birakma.
- `GatherResourceOrder` yazma/okuma.
- Navigation request/cancel.
- Ramp uzerinde interruption settlement.
- `WorkerPhase` transition'lari.
- Move/stop intent uretme.
- Animation hit timinginde `ResourceHitIntent` uretme.
- Stale/depleted target cleanup.

Bu davranislar dogru olabilir; problem hepsinin tek orchestration akisinda
birbirine bagli olmasidir.

### 7.3 Hedef yapi

```text
PawnWorkSystem facade
  |
  |- ResourceOrderAcquirer
  |    |- worker/job eligibility
  |    |- ResourceTargetQuery
  |    |- fair acquisition budget
  |    |- reservation
  |    `- GatherResourceOrder creation
  |
  |- WorkerOrderExecutor
  |    |- order validation
  |    |- navigation progression
  |    |- WorkerPhase FSM
  |    |- facing/stop/move intent
  |    `- ResourceHitIntent at impact time
  |
  `- WorkerInterruption/Reset helper
       |- reservation release
       |- navigation cancel
       |- order reset
       `- deterministic stop/ramp settlement
```

Ilk pass'te bunlar yeni class olmak zorunda degildir. Ayni `.cpp` icinde
dar private functions/namespace collaborators ile baslanabilir. Cohesion ve
test ihtiyaci kanitlanirsa ayri `.hpp/.cpp` dosyasina tasinir.

### 7.4 Data contracts

#### Persistent order

```cpp
struct GatherResourceOrder
{
    EntityId source;
    ResourceKind resource;
};
```

Order su soruyu cevaplar: "Bu pawn hangi source'u gather etmeye calisiyor?"

#### Execution state

```cpp
enum class WorkerPhase
{
    Idle,
    Approach,
    Interact,
    Recover
};
```

FSM su soruyu cevaplar: "Mevcut order'in hangi adimindayiz?"

#### Frame intent

- `MoveIntent`: bu frame movement request'i.
- `ResourceHitIntent`: authored impact aninda authoritative harvest request'i.

Intent su soruyu cevaplar: "Bu frame hangi action denenmeli?"

### 7.5 `ResourceOrderAcquirer` sorumlulugu

Input:

- worker `EntityId` ve read-only entity state,
- job/work profile,
- navigation grid/collision query view,
- `ResourceAssignmentState`,
- frame acquisition budget/fair queue.

Output:

- `NoWorkAvailable`, `PendingSearch`, `OrderAcquired` veya typed esdeger.
- Basarida `GatherResourceOrder` ve reservation sonucu.

Kurallar:

- Source available ve resource kind uyumlu olmali.
- Worker zaten valid order tasiyorsa acquisition yapilmaz.
- Path/slot query basarisiz source reject listesine kontrollu eklenir.
- Ayni worker ayni frame duplicate waiting queue girisi alamaz.
- Reservation ancak order commit edilebiliyorsa alinir.
- Order creation yarim kalirsa reservation rollback edilir.
- Bir frame'de tum workerlarin tum source'lari taranmaz; mevcut fairness/budget
  korunur.

### 7.6 `WorkerOrderExecutor` sorumlulugu

Input:

- worker ID/state,
- mevcut `GatherResourceOrder`,
- collision/navigation services,
- `dt` ve animation/work profile,
- output intent buffer.

Akis:

1. Order source ID gecerli mi?
2. Source available, health/resource component uyumlu mu?
3. Reservation halen worker'a ait mi?
4. Interaction/attack overlap var mi?
5. Yoksa navigation destination/request ilerlet.
6. Varsa movement stop + facing + `Interact` phase.
7. Animation impact threshold bir kez gecildiyse `ResourceHitIntent` uret.
8. Attack clip tamamlaninca `Recover`.
9. Recovery tamamlaninca target halen validse tekrar `Interact`, degilse
   reset/acquisition.

Executor yeni target aramaz. Invalid order durumunda typed interruption
sonucu dondurur; facade reset ve sonraki acquisition'i koordine eder.

### 7.7 Reset/interruption contract'i

Tek helper asagidaki sirayi authoritative yapar:

1. Source reservation'i release et.
2. Navigation job/route'u cancel et.
3. Navigation agent transient destination/rejection state'ini temizle.
4. `OrderComponent` gather order'ini sil.
5. `WorkerComponent` phase/timer/impact-fired state'ini resetle.
6. Gerekliyse zero-direction `MoveIntent` ile ayni frame stop et.
7. Ramp uzerindeyse physics/navigation contract'ina gore guvenli settlement
   uygula; yeni ramp kurali icat etme.

Bu helper depletion, job change, manual interruption ve invalid target icin
ayni olmalidir.

### 7.8 Public facade akisi

```cpp
void PawnWorkSystem::collect(...)
{
    // 1. Existing orders execute/validate.
    // 2. Interruptions release all cross-system state.
    // 3. Fair budget ile idle workers acquire new orders.
    // 4. Newly acquired orders next frame veya explicit policy ile execute.
}
```

Execution ile acquisition sirasinin davranissal etkisi testle sabitlenmelidir.
Yeni order ayni frame hareket uretmeye basliyorsa bu davranis korunur; degilse
bir-frame gecikme acikca kabul edilmeden degistirilmez.

### 7.9 Hedef dosyalar

- `src/Gameplay/PawnWorkSystem.*`
- Yeni gerekirse `ResourceOrderAcquirer.*`
- Yeni gerekirse `WorkerOrderExecutor.*`
- `src/Gameplay/ResourceTargetQuery.*`
- `src/Gameplay/ResourceAssignmentState.hpp`
- `src/Entity/Order.hpp`
- `src/Entity/WorkerComponent.hpp`
- `src/Entity/NavigationAgentComponent.hpp`
- `src/Gameplay/SimulationPipeline.*` yalnizca signature/wiring gerekirse.

### 7.10 Uygulama sirasi

1. Characterization testlerini yesil yap.
2. Reset/interruption helper'ini tek noktaya cek.
3. Existing-order execution akisini ayri function'a cikar.
4. Acquisition akisini ayri function'a cikar.
5. Facade loop'u yalniz orchestration olarak birak.
6. Function parameter listeleri cok buyukse dar context/value type kullan;
   global service locator kullanma.
7. Ayri class ihtiyacini bu noktada degerlendir.
8. Class cikarsa stateless veya acik lifetime sahibi olsun; sistemi yeniden
   god object'e cevirecek reference bundle tutmasin.

### 7.11 Kapsam disi

- A* algoritmasini degistirmek.
- Resource selection tasarimini queue/manual selection'a cevirmek.
- Worker animation timingini yeniden dengelemek.
- Generic task graph/behavior tree framework'u.
- Harvest ile combat'i zorla tek super-system yapmak.

### 7.12 Exit gate

- `PawnWorkSystem::collect` orchestration seviyesinde okunur.
- Acquisition execution phase'i ilerletmez.
- Executor yeni target aramaz.
- Reservation/order/navigation cleanup tek contract kullanir.
- Order/FSM/intent ayrimi code review'da acikca gorulur.
- Resource lifecycle ve fairness tests yesildir.

### 7.13 Uygulama sonucu - 2026-08-29

Durum: Yapisal ayrim tamamlandi; runtime davranisi icin manuel smoke checklist
korunuyor.

- `PawnWorkSystem::collect` artik worker iteration, agent timer update,
  executor sonucu ve frame-sonu acquisition siralamasini yoneten facade'dir.
- `ResourceOrderAcquirer` queued worker icin target query, reservation ve
  `GatherResourceOrder` commit'ini yapar; execution phase'ini ilerletmez.
- `WorkerOrderExecutor` yalniz mevcut order'i validate eder; navigation/FSM
  ilerletir ve `MoveIntent`/`ResourceHitIntent` uretir. Yeni target aramaz.
- `WorkerOrderState` order + FSM cleanup contract'ini merkezilestirir.
  Caller rejection state'ini koruma, route temizleme veya tum agent state'ini
  temizleme politikasini typed enum ile acikca secer.
- Acquisition cadence degismedi: execution tum workerlar icin tamamlandiktan
  sonra queue'dan en fazla bir worker islenir; yeni order ilk hareketini
  sonraki frame uretir.
- `ResourceAssignmentState::takeNextPending` duplicate-free fairness queue
  secimini state sahibine tasidi ve deterministic validation'a acti.

Dogrulama:

- Duplicate acquisition enqueue, source capacity/reservation move/release ve
  queue order characterization kontrolleri eklendi.
- Lumberjack impact threshold ve butcher interact/recover cadence kontrolleri
  eklendi.
- `validate.bat` build, gameplay, animation ve map validator'lariyla yesil.
- Oyun icinde job degisimi, depletion sirasinda iki worker interruption'i,
  ramp uzerinde unassign ve wood/meat/gold attack cadence manuel smoke testte
  yeniden kontrol edilmelidir.

## 8. Faz 3 - Navigation'i interface eklemeden bol

Oncelik: P1/P2  
Tahmini efor: 3-5 gun, ramp testleriyle kucuk pass'ler  
Risk: Yuksek; oyunun en hassas state progression alanlarindan biri  
On kosul: Faz 0 navigation tests ve tercihen Faz 2 caller cleanup

### 8.1 Amac

Public `Navigation::System` API'sini koruyarak uzun `plan()` akisindaki
responsibility ve state transition'lari ayirmak. Yeni `INavigationSystem`
interface'i veya navigation framework'u eklememek.

### 8.2 Mevcut problem

`Navigation::System::plan` bugun su durumlari ayni methodda yonetiyor:

- Agent/destination validity.
- Active ramp detection ve traversal commit.
- Ramp stall progress takibi.
- Ramp exit waypoint ve completion.
- Direct/same-level local route.
- Cross-level ramp route request.
- Same-level ramp detour.
- Rejected ramp/destination state.
- `RoutePlanner` pending/found/unreachable sonucu.
- Path following ve arrival.

`RoutePlanner` budgetli search job tarafini zaten ayirmistir. Siradaki hedef
algorithm rewrite degil, progression orchestration'in parcalanmasidir.

### 8.3 Public API korunacak

Ilk pass boyunca su contract'lar degismemelidir:

- `beginFrame(const CollisionWorld&)`
- `plan(...) -> RouteSearchStatus`
- `cancel(EntityId)`
- Mevcut `NavigationAgentComponent` state semantics.
- `RoutePlanner` search budget/quantum davranisi.

Caller refactoru ile navigation internal refactoru ayni patchte yapilmaz.

### 8.4 Ilk extraction: private functions

Onerilen fonksiyonlar:

```cpp
continueActiveRamp(...)
completeRampExit(...)
planDirectDestination(...)
planRampApproach(...)
chooseSameLevelDetour(...)
handleBlockedSegment(...)
followCurrentPath(...)
resetRouteState(...)
```

Her helper:

- Tek bir progression state'ini ele alir.
- Explicit input/output tasir.
- Gizli global state kullanmaz.
- `NavigationAgentComponent` mutation'ini sinirli ve belgeli yapar.
- Terminal/pending/continue sonucunu typed bir internal enum ile dondurebilir.

Ornek internal sonuc:

```cpp
enum class PlanStepResult
{
    ContinuePlanning,
    Pending,
    Moving,
    Arrived,
    Unreachable
};
```

Bu enum public API olmak zorunda degildir.

### 8.5 Ikinci extraction: gercek cohesion varsa collaborators

Private functions netlestikten sonra asagidaki adaylar degerlendirilir:

#### `DestinationRouteCoordinator`

- Direct route mu ramp route mu kararini koordine eder.
- `RoutePlanner` request/status sonucunu agent stage'e cevirir.
- Physics ramp state'i mutate etmez.

#### `RampRouteExecutor`

- Secilmis ramp-route step'ini progression olarak uygular.
- Entrance approach, traversal commit ve exit completion state'lerini yonetir.
- Ramp secme algoritmasi degil, secilmis route execution sahibidir.

#### `PathFollower`

- Mevcut waypoint/path uzerinden movement direction ve arrival uretir.
- Ramp/topology secimi bilmez.

#### `RoutePlanner`

- Mevcut budgetli A* job ownership'ini korur.
- Entity behavior veya FSM bilmez.

Yeni class ancak state/lifetime siniri gercekten netse eklenir. Sadece method
sayisini azaltmak icin class eklenmez.

### 8.6 State ownership tablosu

| State | Sahip |
| --- | --- |
| A* open/closed/job buffers | `RoutePlanner` |
| Current destination/path/waypoint | `NavigationAgentComponent` + System |
| Rejected ramp/destination query state | Navigation progression |
| Physical on-ramp/transition acceptance | Physics ramp systems |
| Ramp render mask/order | Rendering |
| Worker target/order | Gameplay worker/order systems |

### 8.7 Ramp progression invariants

- Agent ramp corridor'e girdikten sonra hangi exit'e commit oldugu acik state
  ile temsil edilir.
- Hedef degisimi ramp ortasinda fiziksel olarak anlamsiz ani reversal
  yaratmaz.
- Stall timeout tek yerde hesaplanir.
- Stall sonrasi ayni rejected ramp'a ayni frame yeniden girilmez.
- Exit level/waypoint tamamlanmadan direct destination planlanmaz.
- Physics'in accepted transition sonucu navigation tarafinda tahmin edilmez.
- Same-level ramp detour, cross-level route ile ayni state'i farkli anlamda
  kullanmaz.

### 8.8 Uygulama sub-pass'leri

#### A - Guard clauses ve reset

- Invalid actor/destination ve cancel/reset akisini tek noktaya cek.
- Davranis degistirmeden testleri yesil tut.

#### B - Active ramp progression

- `continueActiveRamp` ve `completeRampExit` ayir.
- Ramp target-change testlerini calistir.

#### C - Current path following

- Waypoint arrival/movement generation'i ayir.
- Direct same-level testleri calistir.

#### D - Route request coordination

- Local direct, cross-level ramp ve same-level detour branchlerini ayir.
- `Pending/Found/Unreachable` mapping'ini tek yerde tut.

#### E - Rejection/stall recovery

- Blocked segment ve alternate ramp kararini ayir.
- Retry ve job cancellation testlerini calistir.

#### F - Collaborator karari

- Private functions yeterliyse dur.
- Net state owner ciktiysa en fazla gerekli collaborators'i olustur.

### 8.9 Hedef dosyalar

- `src/Navigation/NavigationSystem.*`
- `src/Navigation/RoutePlanner.*`
- `src/Navigation/NavigationAgentComponent` entity tarafindaki header.
- Gerekirse yeni internal navigation files.
- `src/Navigation/NavigationGrid.*`
- Tests.

Physics ve rendering dosyalari bu fazin normal edit scope'u degildir.

### 8.10 Kapsam disi

- Yeni A* implementasyonu.
- HPA* veya navmesh migration.
- Async/threaded pathfinding.
- Ramp collision veya occlusion degisikligi.
- `INavigationSystem`/DI container.
- AI behavior tree.

### 8.11 Exit gate

- Public API ve caller behavior korunur.
- `plan()` high-level progression okunabilirligine iner.
- A* job ownership `RoutePlanner`da kalir.
- Ramp traversal, direct route ve recovery ayri testable akislardir.
- Physics/render ramp kodunda ilgisiz diff yoktur.
- Frame budget ve unreachable safety baseline'i yesildir.

## 9. Faz 4 - GameManager'i ihtiyac olusursa ayir

Oncelik: Kosullu P2  
Tahmini efor: 1-2 gun  
Risk: Orta; application wiring ve presentation flow etkilenir  
On kosul: Snapshot/UI action davranisi karakterize edilmeli

### 9.1 Neden kosullu

`GameManager` bugun tamamen kontrolsuz bir god object degildir. Session,
renderer ve UI alt sistemlerine delegasyon yapar. Ancak iki dogal
sorumlulugu ayni facade icinde koordine eder:

1. World UI action -> gameplay intent cevirisi.
2. Event/snapshot/visual feedback/render coordination.

Yeni building production menuleri, selection modes, hover feedback veya farkli
presentation pass'leri geldikce dosya buyurse ayrim anlamli olur. Sirf line
count icin simdiden bolunmemelidir.

### 9.2 Refactor trigger'lari

Asagidakilerden en az ikisi gerceklesirse faz baslatilir:

- `enqueueWorldUiAction` yeni actionlarla buyuk switch/visitor haline gelir.
- UI interaction state birden fazla gameplay menu/mode yonetir.
- Snapshot request kurallari gameplay action mapping ile karisir.
- Render/visual feedback lifecycle yeni presentation effect sistemleriyle
  buyur.
- `GameManager` testinde session kurmadan interaction mapping test edilemez.
- Bir degisiklik hem UI mapping hem render coordination koduna dokunmayi
  gerektirir.

### 9.3 Hedef yapi

```text
GameManager facade
  |
  |- WorldInteractionController
  |    |- WorldUiAction -> Gameplay::Intent
  |    |- interaction mode/cancel policy
  |    `- immutable WorldUiViewModel input
  |
  `- GamePresentation
       |- snapshot request/build coordination
       |- VisualFeedbackSystem consume/update
       |- WorldRenderer + debug renderer
       `- WorldUiRenderer
```

`GameApplication` window loop, camera, screen UI ve application-state
ownership'ini korur. Bu fazda bolunmez.

### 9.4 `WorldInteractionController`

Sorumluluklar:

- Typed `WorldUiAction` kabul etmek.
- Current interaction/view model context'ine gore typed gameplay intent
  uretmek.
- UI cancel/selection mode coordination.
- Entity mutation yapmamak.
- `EntityRegistry` okumamak; immutable view model/snapshot kullanmak.

Ornek API:

```cpp
void handle(
    const UI::WorldUiAction& action,
    const UI::WorldUiViewModel& view,
    Gameplay::GameSession& session);
```

Session'a dogrudan bagimlilik fazla gelirse output `IntentBuffer` olabilir.
Interface eklemek yerine once concrete dar collaborator tercih edilir.

### 9.5 `GamePresentation`

Sorumluluklar:

- Session eventlerini `VisualFeedbackSystem`e iletmek.
- `WorldSnapshotRequest` olusturmak.
- `WorldSnapshotBuilder` ile immutable snapshot yenilemek.
- World, debug ve UI renderer coordination.
- Presentation initialization ve asset failure reporting.

Gameplay intent uretmez ve live entity mutate etmez.

### 9.6 `GameManager` facade sonrasi

Facade su seviyede kalir:

```cpp
initialize(map/scenario)
update(dt, input)
render(target, camera)
handleWorldUiAction(action)
snapshot/view accessors
```

Uygulama disindaki caller'lar alt collaborator'lari bilmek zorunda degildir.

### 9.7 Uygulama sirasi

1. Mevcut `GameManager` methodlarini responsibility tablosuna ayir.
2. Once pure action->intent mapping'i extract et.
3. Davranis yesilse presentation lifecycle'i extract et.
4. `GameManager` delegating facade yap.
5. Include ve ownership'i daralt.
6. `GameApplication` diffini minimum tut.

### 9.8 Kapsam disi

- Application framework/scene graph.
- Service locator veya DI container.
- `GameApplication`i birden fazla manager'a bolmek.
- Renderer abstraction/interface'i.
- UI toolkit rewrite.

### 9.9 Exit gate

- UI action mapping presentation renderer'larini bilmez.
- Presentation gameplay mutation yapmaz.
- `GameManager` public facade stabil kalir.
- `GameApplication` window/input/state sahibi olmaya devam eder.
- Snapshot ve visual feedback davranisi degismez.

## 10. Faz 5 - Combat buyurken genislet

Oncelik: Feature-driven  
Tahmini efor: Ilk melee damage slice 2-4 gun; projectile/status sonraki slices  
Risk: Yuksek; animation timing, targeting ve physics etkilesir  
On kosul: Yeni combat requirement'i ve Faz 0 combat tests

### 10.1 Neden simdi yapilmamali

Mevcut combat modeli sinirlidir ama bugunku behavior icin calisabilir:

- Target filter optional tek `EntityKind`.
- Effect `None` veya `Knockback`.
- Resolver belirli target kind ve interaction geometry tarar.

Yeni enemy, faction, damage, status veya ranged feature'i yokken buyuk
`AbilitySystem` kurmak speculative olur. Faz, gercek bir sonraki combat
feature'i ile baslatilir.

### 10.2 Hedef capability modeli

Entity kind, gameplay relation'in tek ifadesi olmamalidir. Hedef secimi
ileride su typed verileri kullanabilir:

```cpp
enum class FactionRelation
{
    Friendly,
    Hostile,
    Neutral
};

struct AttackTargetFilter
{
    std::optional<FactionRelation> relation;
    TargetCapabilityMask requiredCapabilities;
    TargetTagMask requiredTags;
    TargetTagMask excludedTags;
};
```

Ilk slice tum tag/faction framework'unu kurmak zorunda degildir. Ornegin ilk
enemy combat feature'i sadece `FactionComponent` + `Damageable` capability ile
baslayabilir.

### 10.3 Effect modeli

Tek `AttackEffectProfile` yerine ihtiyac buyudukce typed effect listesi:

```cpp
struct DamageEffect
{
    float amount;
    DamageType type;
};

struct KnockbackEffect
{
    float distance;
    float duration;
};

struct StatusEffect
{
    StatusKind kind;
    float duration;
    float magnitude;
};

using CombatEffect = std::variant<
    DamageEffect,
    KnockbackEffect,
    StatusEffect>;
```

Attack profile bir veya daha fazla effect tasiyabilir. Her effect kendi
resolver/policy'sine gidebilir. Dev bir switch farkli sistem sorumluluklarini
tekrar tek dosyada toplamamalidir.

### 10.4 Authoritative impact timing

Combat sonucu input/attack baslangicinda uygulanmamalidir.

Hedef akis:

```text
AttackIntent
  -> Action/Attack state starts
  -> validated animation timeline advances
  -> impact marker crossed once
  -> AttackImpactIntent { attacker, attackInstance/sequence }
  -> TargetQuery
  -> Effect resolvers
  -> EntityDamaged/Knockback/Status events
```

Kurallar:

- Impact marker Aseprite validation/timing metadata ile tutarli olur.
- Bir animation cycle ayni impact'i iki kez uygulamaz.
- Low FPS'de marker atlanirsa crossing logic impact'i yine bir kez uretir.
- Presentation swing/hit effect authoritative damage karari vermez.

### 10.5 Target query

Target query su adimlari ayirir:

1. Candidate source: collision/spatial query.
2. Level/faction/capability filter.
3. Authored attack range geometry overlap.
4. Facing/direction rule.
5. Selection policy:
   - first hit,
   - closest,
   - all in area,
   - pierce limit.

Resolver candidate tarama ile effect application'i ayni loopta hardcode
etmemelidir.

### 10.6 Melee damage ilk slice

1. `HealthComponent`/damageable capability target filter'e baglanir.
2. `DamageEffect` eklenir.
3. Impact intent/state timing test edilir.
4. Damage resolver health mutation ve `EntityDamagedEvent` uretir.
5. Defeat handling ayri lifecycle/event akisi olur.
6. Existing knockback ayni attack profile'da ikinci effect olabilir.

Resource harvest ile combat damage ayni health primitive'ini kullanabilir,
fakat worker order/FSM ile combat target acquisition zorla birlestirilmez.

### 10.7 Projectile slice

Projectile, attack resolver icinde anlik ray/teleport effect olmamalidir.

```text
Ranged impact/release marker
  -> SpawnProjectile mutation
  -> Projectile runtime entity/component
  -> ProjectileSystem movement/collision
  -> hit -> CombatImpact/effects
  -> projectile remove
```

Projectile profile:

- speed,
- lifetime/range,
- collision radius/mask,
- owner/faction,
- on-hit effects,
- pierce count,
- visual kind/profile.

Projectile da normal runtime entity lifecycle ve snapshot rendering yolunu
kullanir. `AttackResolver` projectile movement sahibi olmaz.

### 10.8 Status effect slice

Status feature'i gercekten gerektiginde:

- Active status runtime component/state.
- Stack/refresh/replace policy profile data.
- `StatusSystem` duration ve periodic tick sahibi.
- Movement/attack modifiers consumer-owned query/policy ile uygulanir.
- Presentation event/snapshot status'u cizer.

Simdiden generic modifier graph kurulmaz.

### 10.9 Hedef dosyalar

Gercek feature'a gore:

- `src/Entity/AttackComponent.hpp`
- `src/Entity/FactionComponent.hpp` gerekirse.
- `src/Entity/ProjectileComponent.hpp` gerekirse.
- `src/Gameplay/AttackResolver.*`
- Yeni `CombatTargetQuery.*`
- Yeni `DamageSystem/Resolver.*`
- Yeni `ProjectileSystem.*`
- `src/Gameplay/GameplayIntent.hpp`
- `src/Gameplay/GameplayEvent.hpp`
- `src/Gameplay/SimulationPipeline.*`
- Entity/collision/visual catalogs.

### 10.10 Kapsam disi

- Tum olasi ability'leri onceden modellemek.
- Scriptable ability language.
- Network prediction.
- Combat, harvest, building ve pickup'i tek generic interaction engine'e
  cevirmek.

### 10.11 Exit gate

- Target filter yeni enemy kind eklemek icin resolver switch'i gerektirmez.
- Damage authoritative impact aninda bir kez uygulanir.
- Multiple effects typed ve testable sekilde resolve edilir.
- Projectile varsa ayri runtime entity/systemdir.
- Existing hero/lancer animation/range baseline'i korunur.

## 11. Faz 6 - Yalnizca profiler sonucu olcekle

Oncelik: Olcum sonrasi  
Tahmini efor: Bulgulara bagli  
Risk: Orta/yuksek; premature optimization complexity ekler  
On kosul: Repeatable workload ve instrumentation

### 11.1 Amac

Bugunku kucuk entity sayisinda calisan basit data structures'i varsayimsal
gelecek icin degistirmemek. Ancak gercek workload performans limiti
olusturdugunda en dar optimizasyonu kanitla uygulamak.

### 11.2 Once olculecekler

Frame timing icinde en az su kategoriler ayrilmalidir:

- Input/intent collection.
- Pawn target acquisition.
- Navigation job update ve A* expanded node sayisi.
- Collision body snapshot build.
- Movement/external motion collision queries.
- Resource/pickup full registry scans.
- Snapshot build.
- Render-plan build.
- Draw call/sprite count.

Counters:

- Active entity count by capability/kind.
- Active path jobs ve frame basina expanded node.
- Target acquisition candidate count.
- Collision body count ve query candidate count.
- Spawn/remove count.
- Render items/draw calls.
- Worst frame ve p95/p99 timing.

Instrumentation release behaviorini degistirmemeli; debug flag veya lightweight
rolling metrics olabilir.

### 11.3 Repeatable workload'lar

En az uc profile scene:

1. Current normal map ve bugunku entity sayisi.
2. Hedef yakin gelecek scale'i: ornegin birden fazla worker, unit ve resource.
3. Stress scene: karar vermek icin normal hedefin birkac kati.

Random resource/AI davranisi fixed seed ile calisir. Tek bir anlik FPS degeri
yerine ayni workload birden fazla kez olculur.

### 11.4 Optimization A - EntityRegistry ID index

Bugun linear `find(EntityId)` yeterli olabilir. Hash/index ancak su kosullarda
eklenir:

- Registry lookup profiler'da anlamli pay aliyor.
- Entity sayisi hedef workload'da belirgin buyuyor.
- Bir frame'de ID lookup sayisi yuksek.

Onerilen yapi:

- Owning `std::vector<Record>` korunabilir.
- Ayri `unordered_map<EntityId, index>` lookup index tutulabilir.
- Add/remove sirasinda index tek ownership noktasinda guncellenir.
- Swap-remove kullanilirsa moved record index'i duzeltilir.
- Iteration order gameplay/render semantigi ise korunur veya stable order
  ayri tutulur.

Exit metric:

- Lookup time dusmeli; add/remove complexity ve memory artisi raporlanmali.

### 11.5 Optimization B - Spatial hash/broad phase

Yalnizca collision/resource/selection candidate scan profiler'da bottleneck
olursa.

Onerilen ilk kullanimlar:

- Nearby collision body candidates.
- Resource target candidate query.
- Pickup contact candidates.
- World UI entity hit candidates gerekiyorsa.

Kurallar:

- Cell size collider/8 px nav grid ile otomatik ayni kabul edilmez; olculur.
- Multi-cell collider tum kapsadigi bucket'lara kaydolur.
- Dynamic movement update cost'u olculur.
- Level index spatial key'in parcasi olur.
- Ramp corridor/dual-level collision semantics kaybolmaz.
- Query sonucu authoritative geometry overlap ile yine dogrulanir.

Spatial hash gameplay target policy sahibi olmaz; yalnizca candidate azaltir.

### 11.6 Optimization C - Persistent CollisionWorld

Bugun pipeline her frame registry'den collision body view kuruyor. Persistent
world ancak su kosullarda dusunulur:

- Snapshot rebuild profiler'da anlamli maliyet.
- Entity sayisi ve dynamic body update sayisi persistent yapidan fayda
  saglayacak dengede.
- Spawn/remove/movement synchronization contract'i nettir.

Gerekli invariantlar:

- Her transform/collider/level mutation collision body'yi gunceller.
- Stale body kalmaz.
- Spawn/remove tek mutation checkpoint'i kullanir.
- Ramp collision level transition'i ayni frame sync olur.

Bu invariantlar Phase 4 runtime mutation lifecycle olmadan guvenli degildir.

### 11.7 Optimization D - ECS yeniden degerlendirmesi

Full ECS ancak su evidence ile yeniden acilir:

- Yuzlerce/binlerce entity ve component-filtered iteration bottleneck'i.
- BaseEntity optional component pointer chasing profiler'da maliyetli.
- Systemlerin cogunda ayni component seti query ediliyor.
- Runtime entity composition/serialization ihtiyaci mevcut storage'i ciddi
  zorluyor.

ECS karari su anki behavior/system ayrimini bozmaz; storage migration'i olur.
Once registry index veya capability cache gibi daha dar cozumler denenir.

### 11.8 Optimization E - Render batching/atlas

Yalnizca draw-call veya texture switching GPU/CPU profiler'da bottleneck ise.

Olasiliklar:

- Same-texture sprite batching.
- Prebuilt static terrain vertex buffers.
- Texture atlas.
- Static/dynamic render plan ayrimi.

Ramp stencil/mask pass'leri ve entity depth order batching ugruna
bozulmamalidir. Once static terrain gibi semantigi basit pass'lerde uygulanir.

### 11.9 Degerlendirme kaydi

Her optimization icin kucuk decision record:

- Workload.
- Onceki p50/p95/p99 veya subsystem timing.
- Degisiklik.
- Sonraki timing.
- Memory/complexity maliyeti.
- Rollback kosulu.

Olcum kazanc gostermiyorsa optimization merge edilmez veya geri alinir.

### 11.10 Kapsam disi

- Varsayimsal scale icin full rewrite.
- Async multithreading'i ilk cozum yapmak.
- HPA*/navmesh migration'ini olcumsuz yapmak.
- Cache-friendly gorundugu icin ECS eklemek.
- Render batching ugruna draw-order correctness'i kaybetmek.

### 11.11 Exit gate

Bu fazin tek global exit gate'i yoktur; her optimization bagimsizdir. Her biri
icin:

- Bottleneck profiler ile kanitlanmistir.
- Baseline ve hedef workload kayitlidir.
- En dar cozum uygulanmistir.
- Characterization tests yesildir.
- Olculebilir iyilesme vardir.
- Ek complexity dokumante edilmistir.

## 12. Faz bazli commit/pass plani

Onerilen logical siralama:

### Faz 0

1. `Add minimal headless test runner`
2. `Characterize budgeted path search outcomes`
3. `Characterize ramp route progression`
4. `Characterize interaction slots and resource lifecycle`

### Faz 1

1. `Introduce typed authored tileset data`
2. `Translate static LDtk tiles before rendering`
3. `Translate entity visual prototypes into authored DTOs`
4. `Translate ramp render data without changing mask behavior`
5. `Remove raw LDtk project access from rendering`

### Faz 2

1. `Centralize worker interruption cleanup`
2. `Extract existing-order execution from PawnWorkSystem`
3. `Extract fair resource order acquisition`
4. `Reduce PawnWorkSystem to orchestration facade`

### Faz 3

1. `Extract navigation reset and guard flow`
2. `Extract active ramp progression`
3. `Extract direct path following`
4. `Extract route request and detour coordination`
5. `Extract blocked-route recovery`
6. `Evaluate internal collaborator classes`

### Faz 4

Yalnizca trigger olusursa:

1. `Extract world UI action controller`
2. `Extract game presentation coordinator`
3. `Keep GameManager as application-facing facade`

### Faz 5

Gercek feature'a gore:

1. `Add authoritative combat impact timing`
2. `Introduce damageable/faction target filtering`
3. `Resolve typed combat effects`
4. `Add runtime projectile lifecycle`
5. `Add status lifecycle if required`

### Faz 6

Her profiler bulgusu ayri decision/commit:

1. `Instrument subsystem timings and workload counters`
2. `Optimize measured registry lookups` veya gercek bulgu
3. `Add measured spatial broad phase` veya gercek bulgu
4. Digerleri yalnizca kendi kanitiyla

## 13. Validation matrisi

| Faz | Build | Automated tests | Map validator | Animation validator | Manuel smoke |
| --- | --- | --- | --- | --- | --- |
| 0 | Evet | Testin kendisi | Evet | Evet | Baseline kaydi |
| 1 | Evet | Authoring DTO tests | Evet | Evet | Terrain/ramp/render |
| 2 | Evet | Worker/reservation tests | Evet | Evet | Multi-worker gather |
| 3 | Evet | Navigation/ramp tests | Evet | Gerekirse | Ramp + unreachable |
| 4 | Evet | Action mapping/snapshot tests | Evet | Hayir | UI + render flow |
| 5 | Evet | Combat impact/effect tests | Evet | Evet | Melee/projectile |
| 6 | Evet | Tum regression tests | Evet | Ilgiliyse | Profile workload |

Preferred complete validation:

```powershell
rtk cmd /c validate.bat
```

Focused validators:

```powershell
rtk .\x64\Debug\SFML3.exe --validate-map
rtk .\x64\Debug\SFML3.exe --validate-animations
```

Test executable eklendiginde `validate.bat` tarafindan cagrilmalidir.

## 14. Risk siralamasi

| Alan | Risk | Neden | Koruma |
| --- | --- | --- | --- |
| Characterization harness | Dusuk | Production behavior degismez | Kucuk gercek fixtures |
| LDtk/render DTO | Orta | Layer order, pivot, mask | Typed stable data + validator |
| PawnWork split | Orta | Reservation/FSM cadence | Resource lifecycle tests |
| Navigation split | Yuksek | Ramp ve recovery state | Sub-pass + ramp tests |
| GameManager split | Orta | Wiring/lifecycle | Kosullu ve facade korunur |
| Combat growth | Yuksek | Timing/target/physics | Feature slices + impact tests |
| Scaling optimization | Degisken | Complexity/stale cache | Profiler + rollback metric |

## 15. Ozellikle yapilmayacaklar

- Fazlari tek bir mega branch/diff icinde birlestirmek.
- Characterization olmadan navigation veya worker FSM'i tasimak.
- Her concrete subsystem icin interface yazmak.
- Full ECS migration'ini bu planin varsayilan sonucu yapmak.
- Tek `RampAuthority` olusturmak.
- `BaseEntity`ye behavior virtual methodlari eklemek.
- Intent, order ve event'i tek generic command tipine indirgemek.
- Combat feature'i olmadan dev `AbilitySystem` kurmak.
- Profiler sonucu olmadan spatial hash/persistent collision/ECS/batching
  uygulamak.
- Refactor sirasinda mevcut kullanici degisikliklerini resetlemek.

## 16. Program definition of done

Bu master plan tamamlandiginda:

- Kritik gameplay/ramp/resource davranislari otomatik characterization
  altindadir.
- Rendering ham LDtk JSON veya schema identifier'i bilmez.
- `PawnWorkSystem` acquisition ile execution'i ayri sorumluluklarda koordine
  eder.
- Order, WorkerPhase ve frame intent rolleri kodda aciktir.
- Navigation public facade arkasinda direct route, ramp progression, path
  following ve recovery akislari okunabilir bicimde ayridir.
- `GameManager` yalnizca gercek buyume ihtiyaci varsa interaction ve
  presentation collaborators'ina ayrilmistir.
- Combat yeni feature'lar geldikce faction/capability target ve typed effect
  modeline buyuyebilir; impact authoritative timingde uygulanir.
- Projectile varsa normal runtime entity/system lifecycle'indadir.
- Storage/collision/render optimizationlari varsayima degil olcume dayanir.
- Ramp physics/navigation/render ownership sinirlari korunur.
- Yeni bir feature eklemek ilgisiz cok sayida giant switch'e dokunmayi
  gerektirmez.

## 17. Ilk uygulama onerisi

Ilk calisma paketi:

1. Faz 0 icin minimal headless test executable.
2. `RoutePlanner` pending/found/unreachable tests.
3. Ramp 0->1 ve same-level detour tests.
4. Mirrored interaction slot tests.
5. Resource depletion/drop/pickup ve reservation cleanup tests.

Bu paket yesil olmadan Faz 1 veya Faz 2 structural refactoruna baslanmamasi
onerilir. En yuksek deger, once bugunku hassas davranisi tekrar edilebilir
hale getirmektir.
