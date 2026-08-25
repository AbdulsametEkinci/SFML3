#pragma once

#include "../Entity/EntityAssemblyProfile.hpp"

#include <vector>

namespace Bootstrap
{
// Composition-root catalog. This is the only place that combines component
// defaults owned by gameplay, physics, and runtime entity definitions.
class EntityAssemblyCatalog
{
public:
    [[nodiscard]] std::vector<EntityAssemblyProfile> build() const;
};
}
