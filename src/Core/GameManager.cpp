#include "GameManager.hpp"

#include "../Bootstrap/WorldBootstrap.hpp"
#include "../Map/LdtkWorldLoader.hpp"
#include "../Presentation/WorldSnapshotBuilder.hpp"

#include <iostream>
#include <utility>

bool GameManager::initialize(const std::filesystem::path& mapPath)
{
    m_loaded = false;
    m_snapshot = {};
    m_visualFeedback.reset();
    m_worldUiInteraction.cancel();
    if (!initializeRuntime(mapPath))
    {
        return false;
    }

    m_loaded = true;
    rebuildSnapshot();
    return true;
}

bool GameManager::initializeRuntime(
    const std::filesystem::path& mapPath)
{
    LdtkProjectSource projectSource;
    if (!LdtkProjectLoader{}.loadFromFile(
            mapPath.string(),
            projectSource))
    {
        return false;
    }

    AuthoredWorldDto authored;
    if (!LdtkWorldLoader{}.build(
            std::move(projectSource),
            authored))
    {
        return false;
    }

    Bootstrap::WorldBootstrapResult bootstrap;
    if (!Bootstrap::WorldBootstrap{}.build(
            std::move(authored),
            bootstrap))
    {
        return false;
    }
    if (!m_session.initialize(std::move(bootstrap.world)))
    {
        return false;
    }
    if (!m_renderer.initialize(std::move(bootstrap.renderScene)))
    {
        return false;
    }
    if (!m_worldUiRenderer.initialize())
    {
        return false;
    }
    return true;
}

void GameManager::update(float dt, const Input::InputSnapshot& input)
{
    if (!m_loaded || dt <= 0.0f)
    {
        return;
    }

    updateSession(dt, input);
    m_visualFeedback.consume(m_session.events());
    m_visualFeedback.update(dt);
    rebuildSnapshot();
}

void GameManager::updateSession(
    float dt,
    const Input::InputSnapshot& input)
{
    if (input.toggleDebugPressed)
    {
        m_showDebug = !m_showDebug;
        std::cout << "[GameManager] Debug="
                  << (m_showDebug ? "on" : "off") << "\n";
    }
    m_session.update(dt, input);
}

void GameManager::render(
    sf::RenderTarget& target,
    float presentationTime) const
{
    if (!m_loaded)
    {
        return;
    }
    drawPresentation(target, presentationTime);
}

void GameManager::drawPresentation(
    sf::RenderTarget& target,
    float presentationTime) const
{
    const World::GameWorld& world = m_session.world();
    m_renderer.draw(target, m_snapshot.render, presentationTime);
    m_worldUiRenderer.draw(target, m_snapshot.worldUi);
    if (m_showDebug)
    {
        m_debugRenderer.draw(
            target,
            world.map(),
            m_renderer.scene(),
            m_snapshot.debug);
    }
}

int GameManager::scenePixelWidth() const
{
    return m_renderer.pixelWidth() > 0
               ? m_renderer.pixelWidth()
               : m_session.world().map().width *
                     m_session.world().map().gridSize;
}

int GameManager::scenePixelHeight() const
{
    return m_renderer.pixelHeight() > 0
               ? m_renderer.pixelHeight()
               : m_session.world().map().height *
                     m_session.world().map().gridSize;
}

const Presentation::CameraTarget& GameManager::cameraTarget() const
{
    return m_snapshot.camera;
}

const Presentation::ResourceStockpileState&
GameManager::resourceStockpile() const
{
    return m_snapshot.resources;
}

void GameManager::rebuildSnapshot()
{
    m_snapshot = Presentation::WorldSnapshotBuilder{}.build(
        m_session.world(),
        snapshotRequest());
    m_visualFeedback.apply(m_snapshot.render);
    const Gameplay::ResourceStockpile& resources =
        m_session.resources();
    m_snapshot.resources = {
        resources.amount(ResourceKind::Wood),
        resources.amount(ResourceKind::Meat),
        resources.amount(ResourceKind::Gold),
    };
}

Presentation::WorldSnapshotRequest GameManager::snapshotRequest() const
{
    Presentation::WorldSnapshotRequest request;
    request.cameraTarget =
        m_session.controlledEntity(Gameplay::ControlSlot::Primary);
    request.selectedEntity = m_session.selection().selectedEntity;
    request.pawnToolPaletteOpen =
        m_session.selection().pawnToolPaletteOpen;

    const Gameplay::BuildingPlacementState& placement =
        m_session.buildingPlacement();
    if (placement.phase ==
        Gameplay::BuildingPlacementPhase::ChoosingBuilding)
    {
        request.buildingMenuOwner = placement.builder;
    }
    if (placement.isPositioning())
    {
        const EntityKind kind =
            buildingEntityKind(*placement.archetype);
        const EntityAssemblyProfile* profile =
            m_session.world().entityProfile(kind);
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
    }
    return request;
}

bool GameManager::worldPointerPressed(sf::Vector2f position)
{
    if (!m_loaded)
    {
        return false;
    }
    if (m_session.buildingPlacement().isPositioning())
    {
        m_session.enqueue(
            Gameplay::ConfirmBuildingPlacementIntent{position});
        return true;
    }
    return m_worldUiInteraction.pointerPressed(
        position,
        m_snapshot.worldUi);
}

bool GameManager::worldPointerReleased(sf::Vector2f position)
{
    if (!m_loaded)
    {
        return false;
    }

    const UI::WorldUiReleaseResult result =
        m_worldUiInteraction.pointerReleased(
            position,
            m_snapshot.worldUi);
    if (!result.action)
    {
        return result.consumed;
    }

    enqueueWorldUiAction(*result.action);
    return true;
}

void GameManager::enqueueWorldUiAction(const UI::WorldUiAction& action)
{
    if (action.kind == UI::WorldUiActionKind::SelectEntity)
    {
        m_session.enqueue(
            Gameplay::SelectEntityIntent{action.entity});
    }
    else if (action.kind == UI::WorldUiActionKind::AssignPawnJob)
    {
        m_session.enqueue(
            Gameplay::AssignPawnJobIntent{
                action.entity,
                action.pawnJob,
            });
        if (action.pawnJob == PawnJob::Builder)
        {
            m_session.enqueue(
                Gameplay::OpenBuildingCatalogIntent{
                    action.entity,
                });
        }
    }
    else if (action.kind == UI::WorldUiActionKind::ChooseBuilding)
    {
        m_session.enqueue(
            Gameplay::ChooseBuildingIntent{
                action.entity,
                action.buildingArchetype,
            });
    }
}

void GameManager::worldPointerMoved(sf::Vector2f position)
{
    if (m_loaded)
    {
        m_session.enqueue(
            Gameplay::MoveBuildingPlacementIntent{position});
    }
}

bool GameManager::cancelBuildingPlacement()
{
    if (!m_loaded ||
        m_session.buildingPlacement().phase ==
            Gameplay::BuildingPlacementPhase::Inactive)
    {
        return false;
    }
    m_session.enqueue(Gameplay::CancelBuildingPlacementIntent{});
    return true;
}

bool GameManager::isWorldUiInteractive(sf::Vector2f position) const
{
    return m_loaded &&
           (m_session.buildingPlacement().isPositioning() ||
            m_worldUiInteraction.isInteractiveAt(
                position,
                m_snapshot.worldUi));
}

void GameManager::cancelWorldPointer()
{
    m_worldUiInteraction.cancel();
    m_session.cancelBuildingPlacement();
}
