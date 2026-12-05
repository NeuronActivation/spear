#include <spear/scene_manager.hh>

namespace spear
{

void SceneManager::loadScene(const std::string& name)
{
    for (std::size_t i = 0; i < m_scenes.size(); ++i)
    {
        if (m_scenes[i].getName() == name)
        {
            m_currentScene = i;
        }
    }
}

void SceneManager::loadScene(uint64_t id)
{
    for (std::size_t i = 0; i < m_scenes.size(); ++i)
    {
        if (m_scenes[i].getId() == id)
        {
            m_currentScene = i;
        }
    }
}

} // namespace spear
