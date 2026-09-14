#include "DefenceCollisionSystem.hpp"

#include "CollisionBodyAdapter.hpp"
#include "../Entity/DefenceComponent.hpp"
#include "../Physics/CollisionGeometryQueries.hpp"
#include "../Physics/CollisionWorld.hpp"

namespace Gameplay
{
void DefenceCollisionSystem::apply(
    const DefenceTransitionBuffer& transitions,
    World::Registry& registry,
    CollisionWorld& collisionWorld) const
{
    EntityRegistry& entities = registry.entities();
    ComponentRegistry& components = registry.components();
    for (const DefenceTransition& transition : transitions)
    {
        if (!entities.contains(transition.actor))
        {
            continue;
        }

        const CollisionBodyView guardOwner =
            CollisionBodyAdapter::fromEntity(transition.actor, components);
        collisionWorld.updateBody(guardOwner);
        if (transition.kind != DefenceTransitionKind::Started ||
            !guardOwner.hostileGuard || !guardOwner.team)
        {
            continue;
        }

        const DefenceComponent* defence =
            components.getDefence(transition.actor);
        if (!defence || !defence->profile.collision)
        {
            continue;
        }
        const EllipseCollider& guard = *guardOwner.hostileGuard;
        const sf::Vector2f guardCenter =
            guard.centerAt(guardOwner.position);
        const sf::Vector2f guardRadii = guard.size * 0.5f;
        const int guardLevel =
            collisionWorld.collisionLevel(transition.actor);

        // Work from a value snapshot because accepted depenetrations update
        // the authoritative collision view during this pass.
        const std::vector<CollisionBodyView> bodies = collisionWorld.bodies();
        for (const CollisionBodyView& body : bodies)
        {
            if (body.id == transition.actor || !body.collision ||
                !body.collision->ellipse || !body.team ||
                *body.team == *guardOwner.team ||
                collisionWorld.collisionLevel(body.id) != guardLevel ||
                !components.getMotion(body.id))
            {
                continue;
            }

            const EllipseCollider& collider = *body.collision->ellipse;
            const std::optional<sf::Vector2f> correction =
                CollisionGeometryQueries::pushEllipseOutOfEllipse(
                    collider.centerAt(body.position),
                    collider.size * 0.5f,
                    guardCenter,
                    guardRadii);
            if (!correction)
            {
                continue;
            }

            const CollisionProjection projection =
                collisionWorld.projectPosition(
                    {body, body.position + *correction});
            if (!projection.valid)
            {
                continue;
            }
            const sf::Vector2f displacement =
                projection.position - body.position;
            if (displacement == sf::Vector2f{})
            {
                continue;
            }
            CollisionBodyAdapter::applyMovement(
                MovementResolution{
                    projection.position,
                    displacement,
                    projection.ramp,
                },
                components,
                body.id);
            collisionWorld.updateBody(
                CollisionBodyAdapter::fromEntity(body.id, components));
        }
    }
}
}
