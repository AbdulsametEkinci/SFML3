#include "GamePresenter.hpp"

#include "../Presentation/WorldSnapshotBuilder.hpp"

#include <utility>

namespace
{
// How often the audio cooldown ledger is swept against the live entity set.
// Every frame is wasteful (O(ledger) scan); this cadence keeps a bounded table
// without pruning mid-reaction.
constexpr std::size_t audioPruneIntervalFrames = 30;

void fillAliveSources(
    const World::GameWorld& world,
    std::unordered_set<std::uint32_t>& outAlive)
{
    outAlive.clear();
    const std::vector<EntityId>& order = world.entities().ids();
    outAlive.reserve(order.size());
    for (const EntityId& id : order)
    {
        outAlive.insert(id.value);
    }
}
}

GamePresenter::GamePresenter()
{
    // Consumers and publisher share this object's lifetime. Subscribing here
    // (instead of in reset) keeps the wiring one-shot: re-initializing the game
    // resets state but must not stack a second set of callbacks.
    m_attackerFeedback.connect(m_publisher);
    m_targetDamageFeedback.connect(m_publisher);
    m_audio.connect(m_publisher);
    m_particles.connect(m_publisher);
    m_arrows.connect(m_publisher);
    m_resourceDepositFeedback.connect(m_publisher);
}

void GamePresenter::reset()
{
    m_snapshot = {};
    m_attackerFeedback.reset();
    m_targetDamageFeedback.reset();
    m_particles.reset();
    m_arrows.reset();
    m_resourceDepositFeedback.reset();
    m_audio.reset();
}

void GamePresenter::publishEvents(
    const Gameplay::GameplayEventBuffer& events) const
{
    m_publisher.publish(events);
}

void GamePresenter::subscribeDeposited(
    Presentation::GameplayEventPublisher::DepositedHandler handler)
{
    m_publisher.subscribeDeposited(std::move(handler));
}

void GamePresenter::subscribeResourceGranted(
    Presentation::GameplayEventPublisher::ResourceGrantedHandler handler)
{
    m_publisher.subscribeResourceGranted(std::move(handler));
}

void GamePresenter::subscribeDialogue(
    Presentation::GameplayEventPublisher::DialogueHandler handler)
{
    m_publisher.subscribeDialogue(std::move(handler));
}

void GamePresenter::subscribeDialogueCompleted(
    Presentation::GameplayEventPublisher::DialogueCompletedHandler handler)
{
    m_publisher.subscribeDialogueCompleted(std::move(handler));
}

void GamePresenter::subscribeDialogueClosed(
    Presentation::GameplayEventPublisher::DialogueClosedHandler handler)
{
    m_publisher.subscribeDialogueClosed(std::move(handler));
}

void GamePresenter::playUiClick()
{
    m_audio.playUiClick();
}

bool GamePresenter::initialize(Rendering::RenderScene scene)
{
    m_particles.setEffectDuration(scene.deathEffectDuration);
    m_targetDamageFeedback.setProfiles(scene.hitReactionProfiles);
    m_worldUiRenderer.setPlacementCursorProfiles(
        scene.placementCursorProfiles);
    if (!m_renderer.initialize(std::move(scene)))
    {
        return false;
    }
    if (!m_worldUiRenderer.initialize())
    {
        return false;
    }
    (void)m_audio.initialize();

    // Wire UI resources into the scene so entity UI children can draw.
    Rendering::RenderScene& s = m_renderer.sceneMut();
    s.uiAssets = &m_worldUiRenderer.assets();
    s.uiRenderers = &m_worldUiRenderer.renderers();
    s.uiFont = &m_worldUiRenderer.font();
    return true;
}

void GamePresenter::update(
    float dt,
    const Gameplay::GameSession& session)
{
    // Advance existing arrows before publishing this frame's release cue.
    // A newly released arrow consequently enters the snapshot at elapsed=0
    // without needing a projectile-specific "skip first update" flag.
    m_arrows.update(dt);
    publishEvents(session.events());
    m_attackerFeedback.update(dt);
    m_targetDamageFeedback.update(dt);
    m_particles.update(dt);
    m_resourceDepositFeedback.update(dt);
    rebuild(session);
    // The camera looks at the hero, so its position is the listener for
    // distance-attenuated cadence audio. The cue batch was filled this frame
    // when publishEvents fanned the swing/work-impact/footstep cues out to
    // this service.
    m_audio.update(m_snapshot.camera.position);

    // Sweep the audio cooldown ledger against the live entity set so rows of
    // defunct sources are reclaimed and a fresh entity that reuses an id never
    // inherits a dead source's suppress window.
    if (++m_pruneCounter >= audioPruneIntervalFrames)
    {
        m_pruneCounter = 0;
        fillAliveSources(session.world(), m_aliveSources);
        m_audio.pruneCooldowns(m_aliveSources);
    }
}

void GamePresenter::rebuild(
    const Gameplay::GameSession& session)
{
    m_snapshot = Presentation::WorldSnapshotBuilder{}.build(
        session.world(),
        snapshotRequest(session));
    m_attackerFeedback.apply(m_snapshot.render);
    m_targetDamageFeedback.apply(m_snapshot.render);
    m_particles.apply(m_snapshot.render);
    m_arrows.apply(m_snapshot.render);
    m_resourceDepositFeedback.apply(m_snapshot);

    const Gameplay::ResourceStockpile& resources =
        session.resources();
    m_snapshot.resources = {
        resources.amount(ResourceKind::Wood),
        resources.amount(ResourceKind::Meat),
        resources.amount(ResourceKind::Gold),
    };
}

void GamePresenter::draw(
    sf::RenderTarget& target,
    float presentationTime,
    const World::GameWorld& world,
    bool showDebug) const
{
    m_renderer.draw(
        target,
        m_snapshot.render,
        presentationTime);
    m_worldUiRenderer.draw(target, m_snapshot);
    if (showDebug)
    {
        m_debugRenderer.draw(
            target,
            world.map(),
            m_renderer.scene(),
            m_snapshot.debug);
    }
}

int GamePresenter::scenePixelWidth(
    const World::GameWorld& world) const
{
    return m_renderer.pixelWidth() > 0
               ? m_renderer.pixelWidth()
               : world.map().width * world.map().gridSize;
}

int GamePresenter::scenePixelHeight(
    const World::GameWorld& world) const
{
    return m_renderer.pixelHeight() > 0
               ? m_renderer.pixelHeight()
               : world.map().height * world.map().gridSize;
}

const Presentation::WorldSnapshot&
GamePresenter::snapshot() const
{
    return m_snapshot;
}

const Rendering::RenderScene&
GamePresenter::scene() const
{
    return m_renderer.scene();
}

Presentation::WorldSnapshotRequest
GamePresenter::snapshotRequest(
    const Gameplay::GameSession& session)
{
    Presentation::WorldSnapshotRequest request;
    request.cameraTarget =
        session.controlledEntity(Gameplay::ControlSlot::Primary);
    request.selectedEntity = session.selection().selectedEntity;
    request.selectedEntities = session.selection().selectedEntities;
    request.pawnToolPaletteOpen =
        session.selection().pawnToolPaletteOpen;

    const Gameplay::BuildingPlacementState& placement =
        session.buildingPlacement();
    if (placement.phase ==
        Gameplay::BuildingPlacementPhase::ChoosingBuilding)
    {
        request.buildingMenuOwner = placement.builder;
    }
    if (!placement.isPositioning())
    {
        return request;
    }

    const EntityKind kind =
        buildingEntityKind(*placement.archetype);
    const EntityAssemblyProfile* profile =
        session.world().entityProfile(kind);
    if (!profile || !profile->building)
    {
        return request;
    }
    const FactionComponent* builderFaction =
        session.world().components().getFaction(placement.builder);
    request.buildingPlacement =
        Presentation::BuildingPlacementSnapshotInput{
            kind,
            placement.worldPosition,
            placement.level,
            profile->building->placementBounds,
            Gameplay::buildingPlacementGridSize,
            placement.placementValid,
            builderFaction
                ? std::optional<PlayerColor>{
                      builderFaction->color}
                : std::nullopt,
        };
    return request;
}
