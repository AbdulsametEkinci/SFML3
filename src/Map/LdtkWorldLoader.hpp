#pragma once

#include "AuthoredWorldDto.hpp"

class LdtkWorldLoader
{
public:
    [[nodiscard]] bool build(
        LdtkProjectSource source,
        AuthoredWorldDto& outWorld) const;
};
