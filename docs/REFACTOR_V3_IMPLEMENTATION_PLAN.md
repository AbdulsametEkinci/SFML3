# REFACTOR V3 — Implementation Plan

Kapsam: `docs/REFACTOR_V3.md` içindeki mimari audit bulgularına dayanarak koddaki
zayıflık ve eksiklikleri gidermek için adım adım bir implementasyon planı.

**Yaklaşım:** Önce düşük risk / yüksek değer (event tabanlı UI/VFX, tekilleştirme,
küçük refactor'lar) → sonra orta risk yapısal değişiklikler → en son büyük yeni
sistemler (audio, persistence). Her adımda bağımsız çalışan bir baseline korunur.

**Kural:** Her adımdan sonra `SFML3.sln` Debug x64 build + 3 validator
(`check_exit.ps1`) + `git diff --check` geçmeli. SFML3.exe kapatılarak build
yapılmalı (LNK1168/PDL lock önlemek için).

---

## TIER 1 — Düşük risk / yüksek değer (hemen)

### 1.1 `ResourceDepositedEvent` ile kaynak HUD'unu event-driven yap
- **Durum:** TAMAMLANDI — B1.1 implemente edildi, HUD event-driven çalışıyor.
- **Bulgu:** `ResourceStockpile` (`src/Gameplay/ResourceStockpile.hpp`) mutablesession state; `ResourceHarvestSystem` depozito yapar, HUD her frame `GamePresenter.cpp:54-60` üzerinden snapshot polling eder (`ResourceHud::setModel` ← `WorldUiRenderer`).
- **Plan:**
  1. `src/Gameplay/GameplayEvent.hpp`'e `ResourceDepositedEvent { ResourceKind kind; int amount; }` ekle; `GameplayEvent` variant'ına ekle.
  2. `ResourceHarvestSystem.cpp` (~satır 82) `stockpile.deposit(...)` sonrası `state.events` (HarvestContext::outEvents) içine `ResourceDepositedEvent` bas.
  3. `GameplayEventPublisher.hpp`'e `subscribeDeposited` ekle; `route(const ResourceDepositedEvent&)` overload'u ekle.
  4. `GamePresenter` içinde UI'ya bir `ResourceHud` aboneliği ekle (veya `ResourceHud`'ın model değerlerini event ile güncelle).
- **Neden (SoC):** HUD'un her frame stockpile'i okuması (polling) yerine sadece depozito olduğunda güncellenir; Gameplay → UI için aynı decoupled pattern genişletilir.
- **Risk:** Düşük. Mevcut snapshot path'i bozulmaz; ek bir bilgilendirme kanalı eklenir.
- **Doğrulama:** HUD sayıları depozito sonrası artar; build + validator geçer.

### 1.2 `ResourceDepletedEvent` ile ağaç → stump geçişini netleştir (mevcut bug)
- **Durum:** TAMAMLANDI — B1.2 implemente edildi, `ResourceDepletedEvent` emission aktif.
- **Bulgu:** `DefeatedSystem.cpp:40-48` artık `RemainInWorld` ağaçları kaldırmıyor (düzeltildi), ancak stump görseli hâlâ `WorldSnapshotBuilder.cpp:82-85`'in her frame `ResourceSourceComponent::state()` okumasına bağlı.
- **Plan:**
  1. `EntityDefeatedEvent` zaten var; ağaçlar için `ResourceHarvestSystem.cpp:90` `deplete()` sonrası ayrıca `ResourceDepletedEvent` basmak, "ağaç devrilir ama dünyada kalır (stump)" gerçeğini açık bir event'e dönüştürür.
  2. `WorldSnapshotBuilder` bu event'i dinleyip (opsiyonel) entity'yi işaretleyebilir veya mevcut `state()` polling'i korur. En az değişiklik: polling'i koru, sadece event'i bilgilendirme amacıyla ekle (ileride VFX/ses için).
- **Neden:** Depletion'ı "removed" yerine "RemainInWorld" olarak açıkça kodlar; ileride ses/VFX aboneliği için hazır olur.
- **Risk:** Düşük.
- **Doğrulama:** Kesilen ağaç stump'a dönüşür; build + validator geçer.

### 1.3 UI snapshot polling'ini belgele & minimal event abonelikleri
- **Durum:** TAMAMLANDI — `EVENT_AND_UI_COMMUNICATION.md` güncellendi.
- **Bulgu:** `git diff` ile görülen `EVENT_AND_UI_COMMUNICATION.md` pattern'i; ancak UI hâlâ `WorldUiRenderer.draw` tarafında snapshot okuyor.
- **Belgeleme:** WorldUiRenderer snapshot polling'i analiz edildi; neyi degrade ettiği, migration path'i (SelectionChangedEvent, EntitySpawned/Despawned, HealthChangedEvent) dokümante edildi. Resource HUD B1.1 ile event-driven'a geçti; WorldUiRenderer polling'i şimdilik korunuyor.
- **Risk:** Yok.

### 1.4 Dokümantasyon / ownership netleştirme (mutable component state)
- **Durum:** TAMAMLANDI — `REFACTOR_V3.md`'ye "4. Component Ownership" bölümü eklendi.
- **Bulgu:** Hangi sistemin hangi component'i mutate ettiği net değil (ör. `WorkerComponent` 5 farklı sistem tarafından mutate ediliyor).
- **Belgeleme:** 14 component için ownership haritası çıkarıldı: authoritative writer'lar, creation-time vs runtime mutation, immutable data components (AttackComponent, InteractionArea) tespit edildi.
- **Risk:** Yok.

---

## TIER 1.5 — Entity Prefab with UI Children (Unity-like architecture)

### 1.5 EntityVisual'ı prefab'a dönüştür + UI children ekle
- **Durum:** TAMAMLANDI — Unity-like entity prefab pipeline çalışıyor.
- **Bulgu:** `EntityVisual` sadece sprite verisi taşıyor. UI elementleri (health bar, tool palette, building menu) `EntityUiProfile`'te hardcoded offset'lerle tanımlı ve `WorldUiRenderer` ayrı bir pass'ta bağımsız draw ediyor. Entity sprite ve UI child'ları birbirinden habersiz. Yeni UI child eklemek için 3 dosya değiştirmek gerekiyor: `EntityUiProfile`, `WorldUiRenderer`, `WorldSnapshotBuilder`.
- **Hedef:** Unity gibi — `EntityVisual` bir "prefab" olsun, içine `uiChildren[]` vektörü eklensin. Her child kendi `draw()` method'unu bilsin. Yeni UI child eklemek sadece 2 dosya: yeni child tipi + profile ekleme.
- **Plan:**
  1. `UI/EntityUiChild.hpp` — abstract interface: `draw(target, assets, renderers, font, entityPosition, ctx)`
  2. `UI/HealthBarChild.hpp/cpp` — mevcut health bar draw mantığını taşır
  3. `UI/ToolPaletteChild.hpp/cpp` — mevcut tool palette draw mantığını taşır
  4. `UI/BuildingMenuChild.hpp/cpp` — mevcut building menu draw mantığını taşır
  5. `Rendering/RenderScene.hpp` — `EntityVisual`'a `std::vector<std::unique_ptr<EntityUiChild>> uiChildren` ekle
  6. `Rendering/EntityRenderPlanner.cpp` — entity draw loop'una child draw ekle (sprite parts'dan sonra)
  7. `UI/WorldUiRenderer.cpp` — entity-bound draw'u kaldır; sadece placement grid + cursor kalsın
  8. `Presentation/WorldSnapshotBuilder.cpp` — `WorldUiEntityState` polling'i kaldır (child'lar kendi verilerini component'den okur)
  9. `Presentation/WorldSnapshot.hpp` — `WorldUiViewModel` minimalleştirilecek veya kaldırılacak
- **DI pattern:** Rendering sistemi `EntityUiChild` interface'ini bilir, concrete tipleri bilmez. `UI/` folder'daki children kendi draw mantığını taşır.
- **Neden:** Yeni UI child eklemek (ör. speech bubble) sadece 2 dosya: `UI/SpeechBubbleChild.hpp` + `EntityUiProfile.cpp`. Renderer, planner, snapshot builder hiç değişmez.
- **Risk:** Orta. `EntityRenderPlanner`, `RenderPlan`, `WorldSnapshotBuilder` ve `WorldUiRenderer`'a dokunmak gerekir. Mevcut behavior korunarak, kademeli geçiş yapılmalı.
- **Doğrulama:** Health bar, tool palette, building menu aynı görünür; build + 3 validator geçer.
- **Not:** WorkerComponent'in 5 writer'ı olduğu tespit edildi (B1.4). Bu refactor sırasında WorkerComponent ownership'i korunmalı.

### 1.6 World clickable — prefab'a gömülü interaction shape (Unity Collider2D analogue)
- **Durum:** TAMAMLANDI — dünya hit-test'i entity prefab'lara taşındı.
- **Karar:** Unity'de olduğu gibi iki ayrı clickable kavramı korunur: **screen-space `UI::Button`** (main menu Play/X/music, `ScreenUi` — Unity UI Button + EventSystem) ayrı kalır; **world-space `UiControl`** (Unity `Collider2D` + raycast) entity prefab etkileşim alanıdır. Ayrıca interaction shape ≠ collision shape (bir pawn'ın seçim alanı ile çakışma kutusu bağımsızdır).
- **Yeni dosyalar:** `UI/UiControl.hpp` (ortak world interaction arayüzü: `contains/bounds/isEnabled`), `UI/WorldUiAction.hpp` (action ayrıldı, döngü bağımlılık yok), `UI/WorldUiControl.hpp/cpp` (entity anchor'lı base + `resolve()`), `UI/ToolSlotControl`, `UI/BuildChoiceControl`, `UI/SelectionControl` (concrete region'lar).
- **Değişiklik:** `EntityVisual.uiControls[]` prefab'a eklendi; `RenderSceneBuilder` bunları `entityUiProfile(kind)`'dan enjekte eder (DI: builder kurar, interaction soyut arayüzden tüketir). `WorldUiInteraction` artık `RenderScene` (prefab) + `RenderSnapshot` (instance: konum/seçim) ile çalışır.
- **Temizlik:** `WorldUiEntityState` ve `WorldUiViewModel` **tamamen kaldırıldı**; `buildingPlacement` doğrudan `WorldSnapshot`'a gömüldü. Atıl `threeSliceElements` / `WorldThreeSliceElementProfile` ve `WorldUiControl::translatedPosition` silindi. `RenderEntityState`'e `selected` alanı eklendi.
- **Doğrulama:** Build + 3 validator + `git diff --check` + runtime geçer.

---

## TIER 2 — Orta risk / yapısal (baseline'ı koruyarak)

### 2.1 Navigation sistemlerini birleştir (agent vs resource routing)
- **Durum:** TAMAMLANDI (görüş sonrası) — **birleştirme YAPILMADI, ayrım doğru bulundu.** "İki System kopya kod" varsayımı geçersiz.
- **Ayrım (live vs probe):** İki `Navigation::System` örneği iki FARKLI arama modudur, kopya değildir:
  - `m_navigation` = **canlı rota** — hareket eden agent'ın gerçek rotasını planlar (`WorkerOrderExecutor` → `plan`/`settleActiveRamp`/`movementDirection`). Sonuç agent'ın kendi `NavigationAgentComponent`'ine yazılır.
  - `m_resourceRouteQualification` = **hedef kalifikasyon probu** — atanmadan önce spekülatif `probeAgent` üzerinde A* çalıştırıp aday kaynağın ulaşılabilirliğini/maliyetini ölçer (`ResourceOrderAcquirer` → `routeQualification.plan`). Rota yürütülmez, uygunsa canlıya devredilir.
- **Paylaşılan cache (senin hatırladığın optimizasyon):** `NavigationSurfaceCache` ZATEN ortak — aynı terrain + agent footprint'ine ait surface iki kez kurulmaz (`RoutePlanner.hpp:71-87`, `SimulationPipeline.cpp:120-121`). Kalifikasyon ve canlı hareket aynı cache'ten beslenir.
- **Neden ayrı kalmalı:** Her `System` kendi per-frame A* node bütçesini taşır (`m_pathfindingNodesPerFrame`, `initialize()` yorumu: "allow ... to progress independently"). Tek System'e birleştirmek iki bütçeyi couple eder; yoğun kalifikasyon canlı hareketi veya tersini aç bırakabilir → regression riski.
- **Gelecek (warrior vs pawn):** Ayrım agent türüyle ilgili değil, arama moduyla ilgilidir. İleride warrior eklenirse sorun "iki System" değil "bütçe tahsis politikası"dır (hangi agent'a kaç node) — single System yapmak bunun doğru aracı değildir.
- **Doğrulama:** Kod değişmedi; build + 3 validator + `git diff --check` geçer.

### 2.2 `WorkerOrderExecutor` ↔ `MovementSystem` bağını locomotion intent'iyle gevşet
- **Durum:** TAMAMLANDI — movement kavramı worker `phase`'ten ayrıldı.
- **Ön inceleme (bulgu düzeltmesi):** Plan'ın "MovementSystem her frame worker phase'ini okuyor" öngörüsü güncel kodla uyuşmuyordu — `MovementSystem::apply` zaten saf `MoveIntent` tüketicisiydi (`MovementSystem.cpp:25-85`), worker state'ine hiç bakmıyordu. Asıl sorun `WorkerComponent::phase` adlı tek enum alanının üç farklı domain'i harmanlamasıydı: **movement** (`MovingToTarget`) / **etkileşim çalışma fazı** (`Interacting`/`Recovering`) / **boşta** (`Idle`). Animation aslında movement'ı `phase`'ten değil ayrı `MotionState::Moving`'den alıyordu (`EntityAnimationCatalog.cpp:232`) — yani animation navigation'a doğrudan bağlı değildi; kırılgan olan `phase`'in kendisiydi.
- **Yapılan refactor (isMoving + workSubPhase ayrımı):**
  - `WorkerComponent::phase` kaldırıldı; yerine `WorkerSubPhase subPhase` (**Idle/Interacting/Recovering** — saf çalışma fazı) ve `bool isMoving` (worker'ın hedefe yürüyüp yürümediği) konuldu.
  - **Netleşen semantik:** `Idle` = boşta/hedefsiz (hedef arama, hedefe ulaşamama, kaynak bitimi — döngüsel idle clip). `Interacting` = vuruş (interacting clip). `Recovering` = vuruşlar arası kısa duraklama; **sadece butcher (sheep)** — ağaç/gold'da `recoveryDuration = 0` olduğundan asla girilmez (`ResourceProfileCatalog.cpp`: lumberjackWork/minerWork recovery 0, butcherWork > 0). Recovering, idle clip'ini worker zamanlayıcıdan (workerElapsed) oynatarak her vuruşta bir kez taze flash verir; Idle ise global motion clock'tan döner. Bu yüzden animation'ın Idle ile Recovering'i ayırt etmesi gerçekten gerekir (aynı görsel ama farklı ritim).
  - `isMoving`'i **WorkerOrderExecutor set eder** (`Executor` `MoveIntent` ürettiğinde `true`, worker dururken `false`) — nav agent'tan türetilmez; "bu worker'ı yürütüyorum" kararı Executor'da kalır.
  - `PawnWorkSystem::mayRetarget` artık `phase == MovingToTarget` yerine `isMoving`'i okur.
  - `RenderAnimationState::workerPhase` → `workSubPhase`; `EntityAnimationCatalog` job-variant için sadece `Interacting`/`Recovering` + `motion==Moving` kullanır (kırık `MovingToTarget` biti attı).
  - `GameplayValidation` `WorkerSubPhase::Interacting/Recovering`'i kontrol eder.
- **Neden:** Movement bilgisi (isMoving, Executor-controlled) ile çalışma fazı (subPhase) artık tek enum'a sıkışmıyor; animation/worker/presentation sınırı net.
- **Doğrulama:** Build + 3 validator + `git diff --check` + runtime geçer; worker'lar doğru hedefe gider ve çalışır.

### 2.3 System dispatcher'a doğru köprü (opsiyonel, dikkatli)
- **Bulgu:** `SimulationPipeline::update` (satır 104-172) sistem sırası hardcoded.
- **Plan:** Şimdilik **değiştirme**. Bu, davranışı riske atar ve mevcut "order is policy" yaklaşımı net. İleride sistem sayısı artarsa bir `SystemRegistry` + topolojik sıralama düşünülebilir; bu ayrı bir faz olmalı.
- **Neden:** Yapısal değişiklikten ziyade ekstra soyutlama; düşük değer, yüksek risk.
- **Doğrulama:** N/A (yapılmayacak / ileriki faz).

---

## TIER 3 — Yeni sistemler (büyük, ayrı faz)

### 3.1 Audio subsystem (test: `attack_1.wav` / `attack_2.wav`)
- **Bulgu:** `REFACTOR_V3.md` §3.15: audio yok; `sfml-audio-3.dll` kökte mevcut ama projeye linklenmemiş ve kodda kullanılmıyor.
- **Asset (doğrulandı):**
  - `Assets/Audio/attack_1.wav` (819210 B)
  - `Assets/Audio/attack_2.wav` (793058 B)
- **Plan (uygulama sonra):**
  1. `src/Audio/` dizini oluştur:
     - `AudioPlayer.hpp/.cpp`: SFML `sf::SoundBuffer` → `sf::Sound`; `sf::SoundBuffer::loadFromFile(path)`.
     - `AudioCatalog.hpp/.cpp`: audio spot id → dosya yolu eşlemesi (`AudioSpot::AttackA`, `AttackB` → sırasıyla `attack_1.wav`, `attack_2.wav`).
  2. `GameplayEventPublisher.hpp`'e `subscribeImpact` zaten var; yeni `AudioSystem` `subscribeImpact`'e abone olur. `AttackImpactEvent` (mid-swing, saf feedback) saldırı sesi için doğru hook tur (doküman notu line 27-28 "Pure feedback"). Saldırı seslerini değiştirmek için `AudioSpot::AttackA/AttackB` arasında rastgele/seç.
  3. `GamePresenter.hpp`'e `Presentation::AudioSystem m_audio;` üyesi; `GamePresenter::reset()` içinde `m_audio.connect(m_publisher);` (mevcut `m_attackerFeedback.connect(m_publisher)` pattern'iyle birebir aynı).
  4. `SFML3.vcxproj`'e audio kütüphanelerini ekle (şu an satır 86 Debug'a `sfml-graphics-d.lib;sfml-window-d.lib;sfml-system-d.lib` linkli):
     - Debug (satır 86, 122): `sfml-audio-d.lib` ekle
     - Release (satır 106, 142): `sfml-audio.lib` ekle
     - `sfml-audio-3.dll` çalışma dizininde zaten var.
     - Yeni `.cpp` dosyalarını `<ClCompile>` ve `<ClInclude>` öğelerine ekle.
- **Neden:** Event-driven decoupled pattern'i takip eder; Gameplay'e ses mantığı sızmaz. Attack'ı test ederek sistem "idle" kalmaz ve doğru bağlanmış olur.
- **Risk:** Orta (yeni dosyalar, vcxproj'a link + üye ekleme). `sfml-audio.h` başlığı SFML 3'te `$(SFML_DIR)/include` altında; link hatası olursa başlık yolu (AdditionalIncludeDirectories) kontrol edilmeli.
- **Doğrulama:** Build (`sfml-audio-d.lib` linklenir); bir birim saldırınca `attack_1/attack_2.wav` çalar.

### 3.2 Persistence layer
- **Bulgu:** Kayıt/yükleme yok.
- **Plan:**
  1. `src/World/GameWorld`'e `serialize` / `deserialize` (component'ları DTO'ya çevirip `SimpleJson` ile yaz). `Utility/SimpleJson` zaten mevcut.
  2. Gameplay sistemlerinden bağımsız; yalnızca veri.
- **Neden:** Debug/replay değeri; component DTO'ları sayesinde gameplay'e bağımlı olmadan.
- **Risk:** Yüksek (büyük; ayrı faz olarak ele alınmalı).
- **Doğrulama:** Serialize → deserialize round-trip testi.

---

## Önerilen Batch'ler

| Batch | İçerik | Hedef |
|-------|--------|-------|
| **B1** | 1.1, 1.2, 1.3, 1.4 | Event-driven resource/depletion + dokümantasyon, düşük risk |
| **B2** | 2.1 | Navigation live/probe ayrımı doğru — birleştirme yapılmadı, dokümante edildi |
| **B3** | 2.2 | Worker movement (isMoving) ↔ work fazı (WorkerSubPhase) ayrımı — TAMAMLANDI |
| **B4** | 3.1 | Audio system (attack_1/attack_2.wav testi) |
| **B5** | 3.2 | Persistence (faz) |

Her batch sonunda: build + 3 validator + `git diff --check` → commit et (kullanıcı isterse).

---

## Karşılaştırma notu
`REFACTOR_V3.md` ile tutarlı: dokümanda belirtilen "event-driven UI/VFX, tekilleştirme,
ownership, audio, persistence" beklentileri bu planla birebir eşleşiyor. Docs ile kod
arasında çelişki görünmüyor (bkz. audit §6).

## UI/Presentation ↔ Logic iletişimi — değerlendirme
Mevcut düzen **temizdir ve güçlü bir desendir**; attack örneğinde doğrulandı:
- `Gameplay` sistemleri (ör. `ActionSystem`, `ResourceHarvestSystem`) yalnızca kanıtlanmış
  `GameplayEvent<...>` (fact) üretir; hiçbir presentation/UI kancası tutmaz.
- `GamePresenter` (sahip) `GameplayEventPublisher`'ı tutar ve `publish()` ile
  per-type `Events::Signal<T>`'lere dağıtır.
- Presentation/UI, `connect(publisher)` üzerinden yalnızca ihtiyaç duyduğu event'e abone
  olur (`AttackerFeedback`→`AttackImpactEvent`, `TargetDamageFeedback`→`EntityDamagedEvent`,
  `ParticleEffectSystem`→`EntityDefeatedEvent`). Çoğaltma/sıfır yok; tek yönlü fan-out.
- **Sonuç:** build edilecek plan tam halidir; eksik yok. Audio'nun `AttackImpactEvent`'ine
  abone olması, `AttackerFeedback` ile birebir aynı pattern'i izleyeceğinden,
  attack akışı "zaten güzel durduğu" gibi tutarlı kalır ve UI/Logic bağı tam korunur.
