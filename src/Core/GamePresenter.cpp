#include "GamePresenter.hpp"

#include "../Presentation/WorldSnapshotBuilder.hpp"

#include <utility>

void GamePresenter::reset()
{
    m_snapshot = {};
    m_attackerFeedback.reset();
    m_targetDamageFeedback.reset();
    m_particles.reset();
    m_attackerFeedback.connect(m_publisher);
    m_targetDamageFeedback.connect(m_publisher);
    m_audio.reset();
    m_audio.connect(m_publisher);
    m_particles.connect(m_publisher);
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

bool GamePresenter::initialize(Rendering::RenderScene scene)
{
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
    publishEvents(session.events());
    m_attackerFeedback.update(dt);
    m_targetDamageFeedback.update(dt);
    m_particles.update(dt);
    rebuild(session);
    // The camera looks at the hero, so its position is the listener for
    // distance-attenuated footstep audio.
    m_audio.update(
        collectFootsteps(),
        collectWorkStrikes(),
        collectSwingAttacks(),
        m_snapshot.camera.position);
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

std::vector<Presentation::FootstepInput>
GamePresenter::collectFootsteps() const
{
    std::vector<Presentation::FootstepInput> footfalls;
    for (const Presentation::RenderEntityState& entity :
         m_snapshot.render.entities)
    {
        if (entity.animation.motion !=
            Animation::MotionState::Moving)
        {
            continue;
        }
        footfalls.push_back(
            Presentation::FootstepInput{
                entity.id.value,
                entity.position,
                entity.animation.motionElapsed,
            });
    }
    return footfalls;
}

std::vector<Presentation::WorkStrikeInput>
GamePresenter::collectWorkStrikes() const
{
    std::vector<Presentation::WorkStrikeInput> strikes;
    for (const Presentation::RenderEntityState& entity :
         m_snapshot.render.entities)
    {
        if (!entity.animation.pawnJob ||
            entity.animation.workSubPhase !=
                WorkerSubPhase::Interacting)
        {
            continue;
        }
        strikes.push_back(
            Presentation::WorkStrikeInput{
                entity.id.value,
                entity.animation.workerElapsed,
                *entity.animation.pawnJob,
            });
    }
    return strikes;
}

std::vector<Presentation::SwingInput>
GamePresenter::collectSwingAttacks() const
{
    std::vector<Presentation::SwingInput> swings;
    for (const Presentation::RenderEntityState& entity :
         m_snapshot.render.entities)
    {
        if (entity.animation.action != ActionState::Attacking)
        {
            continue;
        }
        swings.push_back(
            Presentation::SwingInput{
                entity.id.value,
                entity.kind,
                entity.animation.actionVariant,
            });
    }
    return swings;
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
    request.buildingPlacement =
        Presentation::BuildingPlacementSnapshotInput{
            kind,
            placement.worldPosition,
            placement.level,
            profile->building->placementBounds,
            Gameplay::buildingPlacementGridSize,
            placement.placementValid,
        };
    return request;
}