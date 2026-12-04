#ifndef SPEAR_PHYSICS_BULLET_RAYCAST_HH
#define SPEAR_PHYSICS_BULLET_RAYCAST_HH

#include <glm/vec3.hpp>

#include <optional>

class btCollisionObject;
class btCollisionWorld;

namespace spear::physics::bullet
{

class Object;

struct RaycastHit
{
    glm::vec3 point{0.0f};
    glm::vec3 normal{0.0f};
    /// Distance from the ray start.
    float distance = 0.0f;
    const btCollisionObject* body = nullptr;
    /// The engine object that owns the body, or nullptr for bodies created outside the engine.
    Object* object = nullptr;
};

/// Closest hit on the segment from..to, if any.
std::optional<RaycastHit> raycast(const btCollisionWorld& world, const glm::vec3& from, const glm::vec3& to);

} // namespace spear::physics::bullet

#endif
