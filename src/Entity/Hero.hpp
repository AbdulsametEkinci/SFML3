#pragma once

#include "BaseEntity.hpp"
#include "../Map/MapRuntime.hpp"

class Hero : public BaseEntity
{
public:
    explicit Hero(const HeroSpawn& spawn);
};
