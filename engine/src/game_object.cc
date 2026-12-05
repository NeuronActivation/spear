#include <spear/game_object.hh>
#include <spear/util.hh>

namespace spear
{

GameObject::GameObject(physics::bullet::ObjectData&& object_data, std::shared_ptr<rendering::BaseShader> shader)
    : physics::bullet::Object(std::move(object_data)),
      Mesh(shader),
      m_id(Util::generateRandomUint64())
{
}

GameObject::GameObject(GameObject&& other)
    : physics::bullet::Object(std::move(other)),
      Mesh(std::move(other)),
      m_id(std::move(other.m_id))
{
}

GameObject& GameObject::operator=(GameObject&& other)
{
    if (this != &other)
    {
        physics::bullet::Object::operator=(std::move(other));
        Mesh::operator=(std::move(other));
        m_id = std::move(other.m_id);
    }
    return *this;
}

void GameObject::updateGameObject()
{
    // The physics position is absolute, so set it rather than translating by it.
    auto pos = physics::bullet::Object::getPosition();
    Transform::setPosition(glm::vec3(pos.x(), pos.y(), pos.z()));
}

} // namespace spear
