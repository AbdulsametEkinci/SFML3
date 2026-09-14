#include "GameCatalog.hpp"

namespace Content
{
GameCatalog::GameCatalog()
{
    for (std::size_t index = 0; index < m_entities.size(); ++index)
    {
        EntityDefinition& definition = m_entities[index];
        definition.assembly.kind = static_cast<EntityKind>(index);
        definition.visual.spritePartition.rules.push_back({});
    }
}

EntityDefinition& GameCatalog::entity(EntityKind kind)
{
    const std::size_t index = static_cast<std::size_t>(kind);
    return m_entities[index < m_entities.size() ? index : 0];
}

const EntityDefinition& GameCatalog::entity(EntityKind kind) const
{
    const std::size_t index = static_cast<std::size_t>(kind);
    return m_entities[index < m_entities.size() ? index : 0];
}

std::vector<EntityAssemblyProfile> GameCatalog::assemblyProfiles() const
{
    std::vector<EntityAssemblyProfile> result;
    result.reserve(m_entities.size());
    for (const EntityDefinition& definition : m_entities)
    {
        result.push_back(definition.assembly);
    }
    return result;
}
}
