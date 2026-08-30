# Dynamic Multi-Level Pathfinding Refactor Plan

## 1. Amaç

Bu planın amacı mevcut 8 px grid A* sistemini değiştirmek değil, onun üzerine
doğru sorumluluklara ayrılmış bir multi-level rota katmanı kurmaktır.

Çözülmesi gereken davranışlar:

- Pawn aynı level içindeki hedefe doğrudan veya gerekirse geçici bir ramp
  detour ile ulaşabilmeli.
- Level 0'dan Level 1 veya Level 2'deki hedefe giderken yalnızca rampın fiziksel
  doluluğu değil, ramp öncesi ve ramp sonrası local yollar da doğrulanmalı.
- Bir ramp veya o rampı kullanan local segment geçici olarak tıkanırsa başka
  bir ramp denenmeli.
- Daha kısa ramp Pawn henüz başka bir rampa girmeden önce yeniden açılırsa,
  toplam kalan rota anlamlı ölçüde kısalıyorsa Pawn o rotaya dönebilmeli.
- Pawn ramp koridoruna girdikten sonra fiziksel geçiş tamamlanmadan yeni A*
  veya yeni gameplay işi başlatılmamalı.
- Hiçbir arama tek frame'de sınırsız çalışmamalı; mevcut resumable A* ve global
  node budget korunmalı.

Bu çalışma navigation, dynamic collision occupancy ve worker target acquisition
sınırlarını düzenler. Ramp rendering, stencil/mask, `OnRampP1`, tile overlay ve
sprite ordering bu refactorun dışındadır.

## 2. Mevcut sistemdeki temel problem

Mevcut sistemde iki farklı bilgi tek karar gibi kullanılıyor:

1. `Navigation::Grid::findRampRoute` statik terrain component bağlantılarını ve
   yaklaşık Öklid maliyetini kullanarak bir ramp zinciri seçiyor.
2. `RoutePlanner` yalnızca Pawn'ın o anda yürüyeceği local segment için gerçek,
   dynamic obstacle mask kullanan A* çalıştırıyor.

Sonuç olarak şu rota seçilebiliyor:

```text
Pawn -> Ramp A girişi -> Ramp A çıkışı -> Target
```

ancak yalnızca `Pawn -> Ramp A girişi` segmenti doğrulanıyor. Ramp A'nın üst
çıkışından target'a giden yol dinamik bir entity tarafından kapanmışsa Pawn
bunu rampı geçtikten sonra öğreniyor.

`RampCorridorEvaluator` bu eksikliği gidermek için büyütülmemeli. Onun görevi
yalnızca rampın yakın fiziksel kullanım durumunu ölçmektir; bütün üst-level
yolu taramak değildir.

## 3. Zorunlu kavram ayrımı

### 3.1 Ramp availability

Bir rampın o anda fiziksel olarak kullanılabilir olup olmadığını ifade eder.

Kontroller:

- Seçilen yöndeki giriş kapsülü boş mu?
- Ramp koridorunda başka bir rider var mı?
- Seçilen yöndeki çıkış kapsülü boş mu?

Bu bilgi target'tan bağımsızdır. Bir ramp fiziksel olarak boş olduğu hâlde o
ramp üzerinden belirli bir target'a giden rota kapalı olabilir.

### 3.2 Local leg feasibility

Tek level üzerinde iki anchor/goal bölgesi arasındaki footprint-aware A*
sonucudur.

Örnekler:

- Pawn -> Ramp 0/1 girişi
- Ramp 0/1 çıkışı -> Ramp 1/2 girişi
- Ramp 1/2 çıkışı -> Target interaction goals

Sonuçları:

```text
Pending
Reachable(cost)
TemporarilyBlocked
Unreachable
```

`Pending`, aramanın node budget dolayısıyla sonraki frame devam edeceği
anlamına gelir. `TemporarilyBlocked`, statik topology geçerli olduğu hâlde
mevcut dynamic occupancy yüzünden yol bulunamadığını ifade eder.

### 3.3 Route candidate

Bir target'a ulaşmak için gerekli local leg ve ramp leg sırasıdır.

```text
RouteCandidate
  LocalLeg: Pawn -> Ramp01 entrance
  RampLeg:  Ramp01 lower -> upper
  LocalLeg: Ramp01 exit -> Ramp12 entrance
  RampLeg:  Ramp12 lower -> upper
  LocalLeg: Ramp12 exit -> target goals
```

Rampın kendisi ancak `RampLeg` durumunda değerlendirilir. Ramp öncesi veya
sonrası tıkanıklık ramp availability durumunu değiştirmez; yalnızca ilgili
route candidate'ı geçersiz veya geçici olarak bloklu yapar.

## 4. Hedef mimari

```text
Gameplay target acquisition
        |
        v
Navigation::System facade
        |
        +-- HierarchicalRoutePlanner
        |     +-- static portal candidate generation
        |     +-- lazy local-leg validation
        |     +-- verified total cost comparison
        |
        +-- RoutePlanner
        |     +-- single-level resumable A*
        |     +-- footprint NavigationSurface
        |     +-- dynamic AgentObstacleMask
        |
        +-- RouteExecutor
              +-- local path following
              +-- ramp commit/traverse/clear FSM

Physics
  CollisionWorld
  RampCorridorEvaluator
        |
        +-- physical ramp availability only
```

İlk iterasyonda bunların hepsinin ayrı class olması zorunlu değildir.
`Navigation::System` içindeki private fonksiyonlarla başlanabilir. Ancak
sorumluluk ve data modeli yukarıdaki sınırı korumalıdır.

### Sahiplik kuralları

- `Navigation::Grid`: immutable static level ve portal topology.
- `RoutePlanner`: yalnızca tek-level resumable A* job'ları.
- `HierarchicalRoutePlanner`: aday ramp zincirleri ve leg doğrulama sırası.
- `NavigationAgentComponent`: Pawn'a ait küçük, kalıcı execution state.
- Büyük A* buffer ve open/closed setler agent component'te tutulmaz;
  `RoutePlanner` job pool'da kalır.
- `CollisionWorld`: o frame'in authoritative geometry snapshot'ı.
- `RampCorridorEvaluator`: stateless fiziksel ramp availability sorgusu.

## 5. Route data modeli

Planlanan typed veri modeli:

```text
LocalRouteLeg
  level
  start anchor
  goal cells / goal anchor
  status
  verified cost
  validation stamp

RampRouteLeg
  ramp id
  entrance side
  exit side
  availability
  traversal cost

RouteCandidate
  stable signature
  ordered legs
  status
  estimated total cost
  verified total cost
  next leg index

AgentRouteExecution
  selected candidate signature
  active leg index
  route stage
  committed ramp and exit
  switch cooldown/hysteresis
```

`RouteCandidate` içinde bütün gelecekteki waypoint listelerini uzun süre
saklamak zorunlu değildir. Gelecek leg için doğrulanmış cost ve compact path
cell izi tutulabilir; gerçek yürüyüş yolu ilgili leg aktif olurken tekrar
planlanır. Böylece hareketli engeller yüzünden eski waypoint'lere güvenilmez.

## 6. Portal graph ve aday üretimi

### 6.1 Graph düğümleri

- Her rampın lower endpoint'i.
- Her rampın upper endpoint'i.
- Query'ye özel sanal start node.
- Query'ye özel sanal target node.

### 6.2 Graph edge türleri

`RampTraversalEdge`:

- Aynı rampın iki endpoint'ini bağlar.
- Statik olarak her zaman topology edge'idir.
- Runtime'da yön bazlı ramp availability ile doğrulanır.

`SameLevelTransferEdge`:

- Aynı level'daki iki portal endpoint arasında bulunur.
- İlk kaba filtre terrain component bağlantısıdır.
- Gerçek geçerlilik daha sonra local A* ile doğrulanır.

`StartEdge` ve `GoalEdge`:

- Start'tan aynı level'daki ramp girişlerine veya doğrudan target'a.
- Target level'daki ramp çıkışlarından target interaction goal hücrelerine.

### 6.3 Bounded candidate listesi

Bütün olası basit yollar üretilmemeli. Önce statik graph üzerinden yaklaşık
maliyete göre sınırlı bir shortlist üretilir.

Önerilen başlangıç sınırı:

```text
maximumCandidateCount = 3
```

İlk implementasyon iki şekilde yapılabilir:

1. Bounded K-shortest portal paths.
2. En iyi yolu bul, doğrulama başarısız olduğunda ilgili edge/rampı geçici
   dışlayıp bir sonraki adayı üret.

Mevcut kodla daha düşük riskli ilk adım ikinci seçenektir. İleride gerçekten
aynı anda alternatif maliyet karşılaştırması gerekirse bounded K-shortest
eklenebilir.

Graph yalnızca aday üretir. `found == true`, gerçek dynamic yolun bulunduğu
anlamına gelmemelidir.

## 7. Bir candidate'ın doğrulanma algoritması

Level 0'daki Pawn'ın Level 2 target'ına gittiği örnek:

```text
L0: A*(Pawn, Ramp01 entrance)
    + Ramp01 availability/traversal
L1: A*(Ramp01 exit, Ramp12 entrance)
    + Ramp12 availability/traversal
L2: A*(Ramp12 exit, target interaction goals)
```

### 7.1 Doğrulama sırası

Frame stall oluşturmadan güvenli karar vermek için:

1. Static graph en iyi candidate zincirini üretir.
2. Candidate'ın target tarafındaki gelecek local leg'leri mevcut resumable A*
   ile sırayla doğrulanır.
3. Her search global node budget'tan pay alır ve `Pending` durumunda sonraki
   frame devam eder.
4. Gelecek leg'ler doğrulandıktan sonra Pawn -> ilk ramp girişi local yolu
   planlanır.
5. Bu son arama da `Reachable` olduğunda candidate `Ready` olur ve Pawn hareket
   etmeye başlar.

Target tarafını önce doğrulamak, Pawn'ın rampı geçip sonra çıkışın kapalı
olduğunu öğrenmesini engeller. İlk yaklaşma yolu en son üretildiği için aynı A*
job kimliği gelecekteki doğrulama aramalarıyla çakışmaz.

### 7.2 Bir leg başarısız olduğunda

- Pawn -> ilk giriş başarısız: candidate'ın ilk approach edge'i bloklu.
- Ramp çıkışı -> sonraki ramp girişi başarısız: o transfer edge'i bloklu.
- Son ramp çıkışı -> target başarısız: target-side goal edge'i bloklu.
- Ramp evaluator başarısız: yalnızca ilgili ramp traversal edge'i bloklu.

İlk iterasyonda mevcut `RampCostOverride` geçici fallback olarak kullanılabilir
ama uzun vadede transfer edge rejection ile ramp rejection ayrılmalıdır. Aksi
hâlde bir target-side tıkanıklık rampı bütün target'lar için yanlışlıkla dolu
gösterebilir.

## 8. Dynamic obstacle ve invalidation politikası

### 8.1 Static ve dynamic bilgi ayrımı

Static ve cache'lenebilir:

- IntGrid terrain walkability.
- Bounds.
- Ramp corridor exclusion.
- Agent ellipse footprint'ine göre `NavigationSurface`.
- Static portal component bağlantıları.

Dynamic ve query/frame bağımlı:

- Pawn, Hero, unit ve collider taşıyan runtime entity pozisyonları.
- Entity'nin ramp boundary'ye göre effective collision level'ı.
- Spawn, depletion, removal ve building placement.
- Ramp corridor rider durumu.

### 8.2 Dynamic mask seviyesi

`AgentObstacleMask` obstacle filtrelerken yalnızca authored/raw
`CollisionBodyView::level` kullanmamalı. Ramp üzerindeki actor için:

```text
CollisionWorld::collisionLevel(entityId)
```

ile çözülen effective level kullanılmalı. Bulunamazsa body level fallback
olabilir.

Bu özellikle gelecekteki upper-level leg doğrulamasında, ramp üzerindeki bir
entity'nin yanlış level mask'ine eklenmesini engeller.

### 8.3 Stale search sonucu

Bir A* birkaç frame sürerken obstacle hareket edebilir. Bu yüzden search
başlangıcındaki mask tek başına sonsuza kadar authoritative değildir.

İlk güvenli politika:

- Search sonucu bulunduğunda path hücreleri current `CollisionWorld` ile tekrar
  kontrol edilir.
- Aktif yürüyüş sırasında sıradaki waypoint her frame kontrol edilir.
- Bloklanan aktif leg iptal edilir ve candidate yeniden değerlendirilir.
- Gelecek bir leg aktif olmadan hemen önce yeniden planlanır.

İleri optimizasyon:

- Haritayı küçük occupancy chunk'larına ayır.
- Her chunk için revision tut.
- Local leg, geçtiği chunk revision'larını kaydetsin.
- Yalnızca ilgili chunk değişirse leg validation stale sayılsın.

Global level revision, Hero her hareket ettiğinde bütün route'ları geçersiz
yapabileceği için önerilmez.

## 9. Ellipse collision politikası

Ellipse collider A* algoritmasının temel problemi değildir. Doğru katmanda
rasterize edildiğinde node expansion ucuz kalır.

Korunacak yöntem:

1. Agent footprint'i için static `NavigationSurface` bir kez üretilir.
2. Dynamic ellipse obstacle ile agent ellipse arasında Minkowski-benzeri
   birleşik radii kullanılır.
3. Yalnızca etkilenebilecek 8 px hücreler dynamic obstacle mask'e yazılır.
4. A* node expansion sırasında exact ellipse testi yapılmaz; bitmask lookup
   yapılır.

Dikkat edilmesi gerekenler:

- Büyük ellipse dar bir koridordan görsel olarak sığsa bile center cell çözümü
  geçersiz olabilir; footprint surface authoritative olmalı.
- Rectangle/tile-mask obstacle için ellipse-rectangle expansion korunmalı.
- Ramp helper/overlay tile'ları gameplay obstacle mask'e karışmamalı.
- Ramp giriş ve çıkış anchor'ları agent ellipse support distance ile portalın
  tamamen dışında üretilmeli.

Bu nedenle performans riski ellipse formülü değil, aynı target/ramp için kaç
kez mask ve A* job üretildiğidir.

## 10. Ramp availability'nin yön bazlı olması

Mevcut fiziksel değerlendirme lower tarafı entrance, upper tarafı exit gibi
sabit yorumlanmamalı. Descending rota için roller tersine döner.

Yeni sorgu semantiği:

```text
evaluate(world, agent, ramp, entranceSide)
```

`entranceSide == Lower`:

- lower kapsül = entrance
- upper kapsül = exit

`entranceSide == Upper`:

- upper kapsül = entrance
- lower kapsül = exit

Corridor kapasitesi başlangıçta bir actor olarak kalabilir. Bu gameplay
politikası ileride değişirse evaluator'a capacity profile verilebilir; A* veya
portal graph içine gömülmemelidir.

## 11. Route switching kuralları

### 11.1 Ramp commit öncesi

`ApproachingRamp` durumunda Pawn henüz fiziksel ramp koridoruna girmemiştir.
Bu aşamada candidate değiştirilebilir.

Switch koşulları:

- Current candidate hard-blocked ise doğrulanmış başka candidate'a hemen geç.
- Current candidate açık ise alternative yalnızca tamamen doğrulanmışsa ve
  toplam kalan maliyet hysteresis eşiğinden daha düşükse geç.
- Switch sonrası kısa cooldown uygula.

Başlangıç değerleri mevcut davranışla uyumlu tutulabilir:

```text
switchBenefit = 24 world px
switchCooldown = 0.5 s
```

Bu değerler profile/config konusu olabilir; algoritmanın içine dağılmamalı.

### 11.2 Ramp commit noktası

Commit, Pawn'ın footprint'i seçilen ramp corridor/portal alanıyla fiziksel
temasa geçtiği andır. Yalnızca waypoint'e yaklaşmak commit değildir.

Commit sonrasında:

- Başka ramp seçilmez.
- Yeni target/job mevcut fiziksel geçişi kesmez.
- Ön taraf bloke olursa Pawn entrance tarafına geri çıkar.
- Tamamen dışarı çıktıktan sonra yeni candidate planlanır.

### 11.3 Kısa ramp yeniden açılırsa

Pawn uzun ramp yolunda fakat henüz ramp koridoruna girmemişse:

1. İlgili occupancy revision/recheck kısa rampı yeniden candidate listesine
   alır.
2. Kısa route local leg'leri budgeted olarak doğrulanır.
3. Verified remaining cost mevcut rotadan anlamlı ölçüde düşükse switch edilir.
4. Mevcut local path iptal edilir, fakat aynı frame içinde unbounded yeni A*
   çalıştırılmaz.

## 12. Ramp FSM ve tam çıkış invariant'ı

Önerilen execution state'leri:

```text
Idle
ValidatingRoute
FollowingLocalLeg
WaitingForRamp
EnteringRamp
TraversingRamp
ClearingRamp
Replanning
```

Temel invariant:

```text
activeRampId var veya footprint seçili ramp ile overlap ediyorsa
normal target A* başlatılamaz.
```

Ramp tamamlanmış sayılma koşulu:

```text
entity level == committed exit level
AND activeRampId boş
AND entity footprint committed ramp ile overlap etmiyor
```

Pawn ramp altına geri dönmüş ama ellipse hâlâ ramp alanına temas ediyorsa
`Idle` yapılmamalı; `ClearingRamp` devam etmelidir. Yeni balta/kılıç işi yalnızca
bu invariant sağlandıktan sonra işlenir.

Target ramp üzerinde değişirse yeni target kaydedilebilir fakat navigation
hemen başlamaz. Önce boundary'nin belirlediği committed çıkıştan tamamen
çıkılır, sonra yeni start anchor ile normal route planning başlar.

## 13. Target acquisition refactoru

Multi-level route doğru olsa bile `ResourceTargetQuery` yalnızca static
`estimatedCost` ile target seçerse ulaşılamayan bir resource seçilebilir.

Target acquisition iki aşamalı olmalı.

### Aşama A: ucuz coarse filter

- Resource kind.
- Depleted/available durumu.
- Reservation.
- Acquisition radius.
- Target interaction slot varlığı.
- Static portal topology bağlantısı.
- Yaklaşık route cost.

En iyi sınırlı sayıda target shortlist'e alınır:

```text
maximumTargetCandidatesPerWorker = 3
```

### Aşama B: exact route qualification

- Her shortlisted target için hierarchical route candidate üretilir.
- Local leg'ler global pathfinding budget ile doğrulanır.
- Yalnızca `Ready` target kalıcı `GatherResourceOrder` ve reservation alır.
- `Pending` target worker'ı busy-loop'a sokmaz.
- `TemporarilyBlocked` target kısa rejection/retry süresine girer.
- `Unreachable` target topology değişene kadar elenir.

Reservation'ın route doğrulanmadan önce alınması gerekiyorsa provisional ve
timeout'lı olmalı. Aksi hâlde bir worker ulaşılamayan ağacı reserve ederek diğer
worker'ları da engelleyebilir.

## 14. Budget ve scheduling

Korunacak kurallar:

- Tek global `pathfindingNodesPerFrame` budget.
- Search başına küçük quantum ve round-robin ilerleme.
- Aynı request identity her frame yeniden seed edilmez.
- Bir agent için aynı anda yalnızca gerekli current validation job çalışır.
- Target acquisition başlangıçları worker'lar arasında stagger edilir.
- Failure aynı frame içinde `while retry until found` döngüsü üretmez.

Önerilen öncelik sırası:

1. Ramp üzerinde güvenli çıkış/clearance işi.
2. Aktif local leg blokajına karşı replan.
3. Seçili target'ın route validation işi.
4. Yeni target acquisition probe'ları.
5. Daha ucuz alternatif candidate background recheck'i.

Bu sıra üç Pawn aynı anda resource bitirdiğinde bütün target taramalarının aynı
frame'de başlamasını engeller.

## 15. Failure ve retry semantiği

`Unreachable` tek bir genel durum olarak kullanılmamalı.

```text
StaticUnreachable
  Terrain/portal topology ile mümkün değil.

DynamicBlocked
  Runtime entity occupancy yüzünden şu anda mümkün değil.

RampBusy
  Seçilen ramp giriş/koridor/çıkışı dolu.

SearchPending
  Budget nedeniyle arama tamamlanmadı.

InvalidTarget
  Target silindi, depleted oldu veya interaction goals değişti.
```

Retry politikası:

- `StaticUnreachable`: target/topology değişmeden retry yok.
- `DynamicBlocked`: ilgili occupancy değişiminde veya bounded recheck'te retry.
- `RampBusy`: ramp availability recheck ve alternatif portal seçimi.
- `SearchPending`: sonraki frame aynı job'a devam.
- `InvalidTarget`: order/reservation temizle ve acquisition'a dön.

## 16. Uygulama fazları

### Faz 0 - Terminoloji ve mevcut davranışı dondur

- Ramp availability, local leg ve route candidate kavramlarını typed isimlerle
  kesinleştir.
- Rendering kodunun bu çalışmanın dışında olduğunu belgelemeye devam et.
- Geçici debug görünüm/log varsa route stage, candidate signature, active leg,
  effective level ve blocked reason gösterecek şekilde planla.
- Yeni test framework ekleme; mevcut validator ve manuel senaryolar yeterli.

### Faz 1 - Collision ve ramp query doğruluğu

- Dynamic obstacle mask'te effective collision level kullan.
- `RampCorridorEvaluator` sorgusunu entrance side yönüne duyarlı yap.
- Ramp availability ile route failure'ı ayır.
- Agent footprint'in tam ramp dışına çıkış invariant'ını tek helper/query ile
  tanımla.

Beklenen sonuç: yanlış level'daki obstacle veya ters yöndeki portal kapsülü
rampı yanlışlıkla bloklamaz.

### Faz 2 - Route leg/candidate veri modeli

- Local ve ramp leg typed yapılarını ekle.
- Candidate signature'ı target, ramp step sırası, entrance sides ve goal
  revision'dan üret.
- Agent component'te yalnızca selected candidate/execution index ve küçük
  retry state tut.
- A* job buffer'ları planner'da bırak.

Beklenen sonuç: sistem hangi rampı değil, hangi doğrulanmış route'u takip
ettiğini bilir.

### Faz 3 - Static portal candidate üretimi

- Mevcut `findRampRoute` graph mantığını candidate üreticisine dönüştür.
- İlk iterasyonda en iyi candidate + blocked edge exclusion ile alternatif
  üret.
- Same-level ramp detour'u aynı graph modelinde koru.
- Hiçbir static result'ı doğrudan `Ready` sayma.

Beklenen sonuç: Level 0 -> 2 ve Level 0 -> 1 -> 0 zincirleri aynı modelden
çıkar.

### Faz 4 - Lazy local-leg validation

- Target-side ve intermediate local leg'leri resumable RoutePlanner ile sırayla
  doğrula.
- Son olarak current position -> first entrance path'ini üret.
- Search result bulunduğunda current dynamic collision snapshot ile post-check
  yap.
- Bir leg fail olduğunda yalnızca ilgili candidate edge'ini geçici reject et.

Beklenen sonuç: Pawn rampı geçmeden önce çıkıştan target'a gerçek yol olduğunu
biliyor.

### Faz 5 - Route execution ve dynamic switch

- `NavigationSystem` FSM'ini candidate leg execution ile bağla.
- Approach sırasında verified alternative switch ve hysteresis uygula.
- Ramp contact sonrası committed exit kuralını uygula.
- Blocked committed traversal'da entrance'a reverse + full clearance yap.
- Clearance tamamlanmadan yeni target route başlatma.

Beklenen sonuç: kısa ramp açıldığında güvenli switch olur; ramp üzerinde yeni
iş seçildiğinde Pawn yeşil ellipse temasında kilitli kalmaz.

### Faz 6 - Resource target qualification

- `ResourceTargetQuery`yi coarse shortlist üreticisi yap.
- `ResourceOrderAcquirer` içinde route qualification'ı frame'lere böl.
- Reservation'ın verified target'a verilmesini veya provisional timeout
  politikasını uygula.
- Target silinmesi/depletion durumunda candidate, order ve reservation'ı tek
  authoritative akışta temizle.

Beklenen sonuç: birden fazla worker aynı anda yeni resource ararken frame stall
ve ulaşılamayan target seçimi oluşmaz.

### Faz 7 - Ölçüm sonrası optimizasyon

- Candidate/leg sayısı ve expanded node sayaçlarını ölç.
- Gerekirse static portal-to-portal cost cache ekle.
- Gerekirse target level'da interaction goals'tan multi-source reverse distance
  field üret; birden fazla ramp çıkışını tek aramayla karşılaştır.
- Dynamic invalidation çok sık olursa spatial occupancy chunk revision ekle.

Bu faz profil olmadan spatial hash, navmesh, thread veya yeni pathfinding
algoritması eklememelidir.

## 17. Dosya bazlı değişiklik haritası

Planlanan ana sahipler:

- `src/Navigation/NavigationTypes.hpp`
  - Route leg, candidate ve failure reason vocabulary.
- `src/Entity/NavigationAgentComponent.hpp`
  - Selected candidate ve execution state; büyük path data yok.
- `src/Navigation/NavigationGrid.*`
  - Static portal candidate generation.
- `src/Navigation/RoutePlanner.*`
  - Single-level validation, effective-level dynamic mask ve result post-check.
- `src/Navigation/NavigationSystem.*`
  - Candidate coordination, FSM ve execution.
- `src/Physics/RampCorridorEvaluator.*`
  - Direction-aware local ramp availability.
- `src/Gameplay/ResourceTargetQuery.*`
  - Coarse target shortlist.
- `src/Gameplay/ResourceOrderAcquirer.*`
  - Budgeted exact route qualification ve reservation timing.

Değişmemesi gereken sahipler:

- Ramp render composer/mask kodu.
- LDtk visual helper layer semantiği.
- Resource hit/depletion/drop sistemi.
- Order/Intent/Event vocabulary.

## 18. Kabul senaryoları

Yeni automated test suite şart değildir; implementasyon sonunda aşağıdaki
manuel smoke senaryoları ve mevcut build/validator çalıştırılır.

1. Same-level açık target: ramp candidate üretmeden direct A*.
2. Level 0 -> 1 açık rota: entrance, ramp ve target-side leg tamamlanır.
3. Level 0 -> 2: iki ramp ve üç local leg doğru sırada tamamlanır.
4. Same-level detour: Level 0 -> 1 -> 0 ile engelin arkası bulunur.
5. İlk ramp yaklaşımı bloklu: alternatif ramp seçilir.
6. Ramp koridorunda rider: Pawn güvenli approach noktasında bekler veya
   alternatif ramp seçer.
7. Ramp çıkışı boş ama exit -> target yolu kapalı: Pawn o rampa commit etmeden
   başka candidate arar.
8. Intermediate Level 1 transfer yolu kapalı: Level 0 -> 2 zinciri geçersiz
   olur, uygun başka zincir denenir.
9. Kısa ramp Pawn yaklaşırken yeniden açılır: verified cost + hysteresis ile
   geri switch olur.
10. Pawn ramp koridoruna girdikten sonra kısa alternatif açılır: committed
    geçiş yarıda bırakılmaz.
11. Ramp üzerinde job değişir: Pawn seçilen tarafa tamamen çıkar, sonra yeni
    target planlanır.
12. Ramp aşağısına dönen Pawn'ın ellipse'i hâlâ ramp ile temas eder: yeni A*
    başlamaz, `ClearingRamp` tamamlanır.
13. Üç worker aynı anda target kaybeder: acquisition ve A* frame'lere yayılır,
    frame stall oluşmaz.
14. Ulaşılamayan resource: bounded failure/retry, busy-loop yok.
15. Hero ramp yakınında level boundary geçer: effective collision level doğru
    dynamic mask'e yansır.

## 19. Bilinçli olarak yapılmayacaklar

- A* yerine sebepsiz navmesh veya tamamen farklı algoritma koymak.
- Exact ellipse collision'ı her A* node expansion'da çalıştırmak.
- Global terrain/ramp collider'ı tek Pawn için modifiye etmek.
- Rampı target-side yol kapalı diye global olarak occupied işaretlemek.
- Bir frame içinde bütün target x bütün ramp kombinasyonlarını aramak.
- Navigation sorununu rendering layer değişiklikleriyle çözmek.
- Worker/resource özel durumlarını pure A* içine eklemek.
- Thread/async job sistemi eklemek; mevcut frame-budgeted resumable model yeterli.

## 20. Definition of done

Refactor aşağıdaki koşullar birlikte sağlandığında tamamdır:

- Portal graph result ile gerçek route reachability birbirinden ayrılmıştır.
- Her seçili multi-level candidate'ın ramp öncesi, ramp ve ramp sonrası parçaları
  doğrulanır.
- Dynamic blockage doğru local leg veya ramp edge'e aittir.
- Ramp availability direction-aware ve effective-level-aware çalışır.
- Pawn ramp temasından tamamen çıkmadan normal A* başlamaz.
- Approach aşamasında verified alternative switch mümkündür; traversal
  aşamasında committed exit korunur.
- Target acquisition yalnızca static Öklid/portal estimate'a güvenmez.
- Aramalar resumable, request-stable, staggered ve global budget içindedir.
- Ramp rendering davranışında değişiklik yoktur.
- Debug x64 build, map validator ve ilgili manuel smoke senaryoları tamamlanır.

