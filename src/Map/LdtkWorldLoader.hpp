#pragma once

#include "AuthoredWorldDto.hpp"
#include "LdtkProjectSource.hpp"

class LdtkWorldLoader
{
public:
    [[nodiscard]] bool build(
        const LdtkProjectSource& source,
        AuthoredWorldDto& outWorld) const;
};
