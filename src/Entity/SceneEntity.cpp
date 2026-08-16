#include "SceneEntity.hpp"

#include <utility>

SceneEntity::SceneEntity(const EntitySpawn& spawn)
    : m_identifier(spawn.identifier)
{
    m_position = spawn.position;
    setCurrentLevel(spawn.currentLevel);
    if (!spawn.collisionCells.empty())
    {
        TileMaskCollider collider;
        collider.cells.reserve(spawn.collisionCells.size());
        for (const EntityCollisionCell& cell : spawn.collisionCells)
        {
            collider.cells.push_back(
                {cell.localPosition, cell.size});
        }
        setTileMaskCollider(std::move(collider));
    }
    else if (m_identifier == "Tree" || m_identifier == "Tree7")
    {
        setCollider({{64.0f, 40.0f}, {}});
    }
    else if (m_identifier == "Sheep")
    {
        setCollider({{48.0f, 32.0f}, {}});
    }
}

void SceneEntity::update(float)
{
}

const std::string& SceneEntity::getIdentifier() const
{
    return m_identifier;
}
