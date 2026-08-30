#include "GamePresentation.hpp"

#include "../Presentation/WorldSnapshotBuilder.hpp"

#include <utility>

void GamePresentation::reset()
{
    m_snapshot = {};
    m_visualFeedback.reset();
}

bool GamePresentation::initialize(Rendering::RenderScene scene)
{
    if (!m_renderer.initialize(std::move(scene)))
    {
        return false;
    }
    return m_worldUiRenderer.initialize();
}

void GamePresentation::update(
    float dt,
    const Gameplay::GameSession& session)
{
    m_visualFeedback.consume(session.events());
    m_visualFeedback.update(dt);
    rebuild(session);
}

void GamePresentation::rebuild(
    const Gameplay::GameSession& session)
{
    m_snapshot = Presentation::WorldSnapshotBuilder{}.build(
        session.world(),
        snapshotRequest(session));
    m_visualFeedback.apply(m_snapshot.render);

    const Gameplay::ResourceStockpile& resources =
        session.resources();
    m_snapshot.resources = {
        resources.amount(ResourceKind::Wood),
        resources.amount(ResourceKind::Meat),
        resources.amount(ResourceKind::Gold),
    };
}

void GamePresentation::draw(
    sf::RenderTarget& target,
    float presentationTime,
    const World::GameWorld& world,
    bool showDebug) const
{
    m_renderer.draw(
        target,
        m_snapshot.render,
        presentationTime);
    m_worldUiRenderer.draw(target, m_snapshot.worldUi);
    if (showDebug)
    {
        m_debugRenderer.draw(
            target,
            world.map(),
            m_renderer.scene(),
            m_snapshot.debug);
    }
}

int GamePresentation::scenePixelWidth(
    const World::GameWorld& world) const
{
    return m_renderer.pixelWidth() > 0
               ? m_renderer.pixelWidth()
               : world.map().width * world.map().gridSize;
}

int GamePresentation::scenePixelHeight(
    const World::GameWorld& world) const
{
    return m_renderer.pixelHeight() > 0
               ? m_renderer.pixelHeight()
               : world.map().height * world.map().gridSize;
}

const Presentation::WorldSnapshot&
GamePresentation::snapshot() const
{
    return m_snapshot;
}

Presentation::WorldSnapshotRequest
GamePresentation::snapshotRequest(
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
