#include <spear/rendering/vulkan/ui/menu_list.hh>

#include <spear/rendering/vulkan/texture/stb_texture.hh>

#include <algorithm>
#include <stdexcept>

namespace spear::ui::vulkan
{

MenuList::MenuList(VkDevice device,
                   VkPhysicalDevice physDevice,
                   VkCommandPool commandPool,
                   VkQueue graphicsQueue,
                   VkDescriptorPool descriptorPool,
                   VkDescriptorSetLayout descriptorSetLayout,
                   const std::string& fontPath,
                   int fontSize,
                   float textScale)
    : m_device(device),
      m_physDevice(physDevice),
      m_commandPool(commandPool),
      m_graphicsQueue(graphicsQueue),
      m_descriptorPool(descriptorPool),
      m_descriptorSetLayout(descriptorSetLayout),
      m_fontPath(fontPath),
      m_fontSize(fontSize),
      m_textScale(textScale)
{
    const unsigned char pixel[4] = {46, 73, 96, 255};
    auto texture = std::make_shared<spear::rendering::vulkan::STBTexture>(
            m_device, m_physDevice, m_commandPool, m_graphicsQueue);
    texture->loadFromRGBA(pixel, 1, 1);
    m_selectionBar = std::make_unique<Quad2D>(
            m_device, m_physDevice, m_descriptorPool, m_descriptorSetLayout, texture);
}

void MenuList::addItem(const std::string& item)
{
    m_items.push_back(item);
    rebuildItems();
}

void MenuList::clearItems()
{
    vkDeviceWaitIdle(m_device);
    m_items.clear();
    m_texts.clear();
    m_selectedIndex = 0;
}

void MenuList::setPosition(const glm::vec2& position)
{
    m_position = position;
    rebuildItems();
}

void MenuList::setSpacing(float spacing)
{
    m_spacing = spacing;
    rebuildItems();
}

void MenuList::selectNext()
{
    if (!m_items.empty())
    {
        m_selectedIndex = (m_selectedIndex + 1) % static_cast<int>(m_items.size());
        rebuildItems();
    }
}

void MenuList::selectPrevious()
{
    if (!m_items.empty())
    {
        m_selectedIndex = (m_selectedIndex - 1 + static_cast<int>(m_items.size())) % static_cast<int>(m_items.size());
        rebuildItems();
    }
}

void MenuList::render(RenderContext ctx)
{
    if (!m_texts.empty())
        m_selectionBar->render(ctx);
    for (auto& text : m_texts)
        text->render(ctx);
}

void MenuList::rebuildItems()
{
    vkDeviceWaitIdle(m_device);
    m_texts.clear();

    for (size_t i = 0; i < m_items.size(); i++)
    {
        auto text = std::make_unique<Text>(
                m_device, m_physDevice, m_commandPool, m_graphicsQueue,
                m_descriptorPool, m_descriptorSetLayout,
                m_fontPath, m_fontSize, m_textScale);

        if (static_cast<int>(i) == m_selectedIndex)
            text->setColor(SDL_Color{255, 255, 0, 255});
        else
            text->setColor(SDL_Color{255, 255, 255, 255});

        text->setString((static_cast<int>(i) == m_selectedIndex ? "> " : "  ") + m_items[i]);
        text->setPosition(glm::vec2(m_position.x, m_position.y + static_cast<float>(i) * m_spacing * 0.002f));

        m_texts.push_back(std::move(text));
    }

    if (m_texts.empty())
        return;
    // Cover the widest item so the bar keeps its width as the selection moves.
    float width = 0.0f;
    for (const auto& text : m_texts)
        width = std::max(width, text->getSize().x);
    const auto& selected = m_texts[m_selectedIndex];
    const glm::vec2 padding(0.02f, 0.012f);
    m_selectionBar->setPosition(glm::vec2(m_position.x, m_position.y + static_cast<float>(m_selectedIndex) * m_spacing * 0.002f) - padding);
    m_selectionBar->setSize(glm::vec2(width, selected->getSize().y) + 2.0f * padding);
}

} // namespace spear::ui::vulkan
