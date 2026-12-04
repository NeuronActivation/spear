#include <spear/physics/bullet/object.hh>
#include <spear/physics/bullet/raycast.hh>

#include <btBulletDynamicsCommon.h>

#include <glm/geometric.hpp>

namespace spear::physics::bullet
{

std::optional<RaycastHit> raycast(const btCollisionWorld& world, const glm::vec3& from, const glm::vec3& to)
{
    const btVector3 start(from.x, from.y, from.z);
    const btVector3 end(to.x, to.y, to.z);
    btCollisionWorld::ClosestRayResultCallback callback(start, end);
    world.rayTest(start, end, callback);
    if (!callback.hasHit())
        return std::nullopt;

    RaycastHit hit;
    const btVector3& point = callback.m_hitPointWorld;
    const btVector3& normal = callback.m_hitNormalWorld;
    hit.point = glm::vec3(point.x(), point.y(), point.z());
    hit.normal = glm::vec3(normal.x(), normal.y(), normal.z());
    hit.distance = glm::length(to - from) * callback.m_closestHitFraction;
    hit.body = callback.m_collisionObject;
    // Only Object sets user pointers on its bodies.
    hit.object = static_cast<Object*>(hit.body->getUserPointer());
    return hit;
}

} // namespace spear::physics::bullet
