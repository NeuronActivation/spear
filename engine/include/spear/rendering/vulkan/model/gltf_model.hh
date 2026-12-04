#ifndef SPEAR_RENDERING_VULKAN_MODEL_GLTF_MODEL_HH
#define SPEAR_RENDERING_VULKAN_MODEL_GLTF_MODEL_HH

#include <spear/animation/animator.hh>
#include <spear/model/gltf_loader.hh>
#include <spear/rendering/base_model.hh>
#include <spear/rendering/vulkan/texture/stb_texture.hh>

#include <vulkan/vulkan.h>

#include <memory>
#include <string>
#include <vector>

namespace spear::rendering::vulkan
{

/// glTF 2.0 model (.gltf or .glb) drawn with the textured pipeline, one draw per material.
/// The descriptor pool needs one combined image sampler set per material.
///
/// Opaque and masked materials draw with the scene. Blended materials are queued in the frame
/// context and drawn back to front after all opaque geometry; they do not cast shadows.
///
/// Files with animations get an Animator. Call updateAnimation() once per frame; the model is
/// skinned on the CPU and each swapchain image gets its own vertex buffers.
class GLTFModel : public BaseModel
{
public:
    GLTFModel(VkDevice device,
              VkPhysicalDevice physDevice,
              VkCommandPool commandPool,
              VkQueue graphicsQueue,
              const std::string& file_path,
              VkDescriptorPool descriptorPool,
              VkDescriptorSetLayout descriptorSetLayout,
              physics::bullet::ObjectData&& object_data);

    ~GLTFModel();

    void initialize() override
    {
    }

    void render(Camera& camera) override;

    /// True if the file has animations.
    bool isAnimated() const
    {
        return m_animator != nullptr;
    }
    /// nullptr for files without animations.
    animation::Animator* getAnimator()
    {
        return m_animator.get();
    }
    /// Advances the animator and skins the vertices. Does nothing for static models.
    void updateAnimation(float delta_time);

private:
    struct Vertex
    {
        glm::vec3 position;
        glm::vec2 uv;
    };

    /// Host visible vertex buffer of an animated material for one swapchain image.
    struct FrameBuffer
    {
        VkBuffer buffer = VK_NULL_HANDLE;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        void* mapped = nullptr;
        uint64_t poseVersion = 0;
    };

    struct MaterialRenderData
    {
        std::shared_ptr<STBTexture> texture;
        VkBuffer vertexBuffer = VK_NULL_HANDLE;
        VkDeviceMemory vertexMemory = VK_NULL_HANDLE;
        uint32_t vertexCount = 0;
        VkDescriptorSet descriptorSet = VK_NULL_HANDLE;
        GLTFLoader::AlphaMode alphaMode = GLTFLoader::AlphaMode::Opaque;
        float alphaCutoff = 0.5f;
        bool doubleSided = false;
        /// Average vertex position, for sorting blended materials.
        glm::vec3 center{0.0f};

        /// Animated models only: loaded vertices, skinned vertices and per image buffers.
        std::vector<GLTFLoader::Vertex> source;
        std::vector<GLTFLoader::Vertex> skinned;
        std::vector<FrameBuffer> frames;
    };

    void createMaterial(const GLTFLoader::Material& material);
    void createBuffer(VkDeviceSize size, VkBuffer& buffer, VkDeviceMemory& memory);
    /// Buffer to draw a material from in the current frame.
    VkBuffer vertexBufferFor(MaterialRenderData& material);

private:
    std::vector<MaterialRenderData> m_materialData;
    std::unique_ptr<animation::Animator> m_animator;
    uint64_t m_skinnedVersion = 0;

    VkDevice m_device = VK_NULL_HANDLE;
    VkPhysicalDevice m_physDevice = VK_NULL_HANDLE;
    VkCommandPool m_commandPool = VK_NULL_HANDLE;
    VkQueue m_graphicsQueue = VK_NULL_HANDLE;
    VkDescriptorPool m_descriptorPool = VK_NULL_HANDLE;
    VkDescriptorSetLayout m_descriptorSetLayout = VK_NULL_HANDLE;
};

} // namespace spear::rendering::vulkan

#endif
