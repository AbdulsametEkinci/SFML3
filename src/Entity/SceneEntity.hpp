#pragma once

#include "BaseEntity.hpp"
#include "../Map/MapRuntime.hpp"

#include <string>

class SceneEntity : public BaseEntity
{
public:
    explicit SceneEntity(const EntitySpawn& spawn);

    void update(float dt) override;

    [[nodiscard]] const std::string& getIdentifier() const;

private:
    std::string m_identifier;
};
