#include <spear/model/gltf_loader.hh>
#include <spear/spear_root.hh>

#include "../../third_party/cgltf.h"
#include "../../third_party/stb_image.h"

#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/mat3x3.hpp>
#include <glm/mat4x4.hpp>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <map>
#include <utility>

namespace spear
{

namespace
{

std::string directoryOf(const std::string& path)
{
    const auto pos = path.find_last_of("/\\");
    return pos == std::string::npos ? "." : path.substr(0, pos);
}

GLTFLoader::Image decodeImage(const unsigned char* bytes, size_t size)
{
    GLTFLoader::Image image;
    int channels = 0;
    // The OpenGL STB texture turns flipping on globally; glTF images are stored top row first.
    stbi_set_flip_vertically_on_load(false);
    unsigned char* pixels = stbi_load_from_memory(bytes, static_cast<int>(size), &image.width, &image.height,
                                                  &channels, 4);
    if (!pixels)
        return {};
    image.pixels.assign(pixels, pixels + static_cast<size_t>(image.width) * image.height * 4);
    stbi_image_free(pixels);
    return image;
}

GLTFLoader::Image loadImage(const cgltf_image* image, const cgltf_options& options, const std::string& directory)
{
    if (image->buffer_view)
    {
        // Embedded in a buffer, as in .glb files.
        const auto* view = image->buffer_view;
        const auto* bytes = static_cast<const unsigned char*>(view->buffer->data) + view->offset;
        return decodeImage(bytes, view->size);
    }
    if (!image->uri)
        return {};

    const std::string uri = image->uri;
    if (uri.rfind("data:", 0) == 0)
    {
        const auto comma = uri.find(";base64,");
        if (comma == std::string::npos)
            return {};
        const char* base64 = uri.c_str() + comma + 8;
        const size_t length = std::strlen(base64);
        const size_t padding = (length > 0 && base64[length - 1] == '=') + (length > 1 && base64[length - 2] == '=');
        const size_t size = length / 4 * 3 - padding;
        void* decoded = nullptr;
        if (cgltf_load_buffer_base64(&options, size, base64, &decoded) != cgltf_result_success)
            return {};
        auto result = decodeImage(static_cast<const unsigned char*>(decoded), size);
        std::free(decoded);
        return result;
    }

    // External file relative to the .gltf. URIs may be percent-encoded.
    std::string path = uri;
    cgltf_decode_uri(path.data());
    path.resize(std::strlen(path.c_str()));
    int width = 0, height = 0, channels = 0;
    stbi_set_flip_vertically_on_load(false);
    unsigned char* pixels = stbi_load((directory + "/" + path).c_str(), &width, &height, &channels, 4);
    if (!pixels)
        return {};
    GLTFLoader::Image result{width, height, {}};
    result.pixels.assign(pixels, pixels + static_cast<size_t>(width) * height * 4);
    stbi_image_free(pixels);
    return result;
}

const cgltf_accessor* findAttribute(const cgltf_primitive& primitive, cgltf_attribute_type type)
{
    for (cgltf_size i = 0; i < primitive.attributes_count; ++i)
    {
        const auto& attribute = primitive.attributes[i];
        if (attribute.type == type && attribute.index == 0)
            return attribute.data;
    }
    return nullptr;
}

void decompose(const glm::mat4& matrix, glm::vec3& translation, glm::quat& rotation, glm::vec3& scale)
{
    translation = glm::vec3(matrix[3]);
    glm::vec3 axes[3] = {glm::vec3(matrix[0]), glm::vec3(matrix[1]), glm::vec3(matrix[2])};
    scale = glm::vec3(glm::length(axes[0]), glm::length(axes[1]), glm::length(axes[2]));
    if (glm::determinant(glm::mat3(matrix)) < 0.0f)
        scale.x = -scale.x;
    glm::mat3 basis(1.0f);
    for (int i = 0; i < 3; ++i)
        if (scale[i] != 0.0f)
            basis[i] = axes[i] / scale[i];
    rotation = glm::normalize(glm::quat_cast(basis));
}

/// Appends node and its descendants, parents first.
void appendSubtree(const cgltf_data* data, const cgltf_node* node, std::vector<int>& order)
{
    order.push_back(static_cast<int>(cgltf_node_index(data, node)));
    for (cgltf_size i = 0; i < node->children_count; ++i)
        appendSubtree(data, node->children[i], order);
}

animation::Clip readClip(const cgltf_data* data, const cgltf_animation& source, cgltf_size index)
{
    using animation::Channel;
    animation::Clip clip;
    clip.name = source.name ? source.name : "animation" + std::to_string(index);
    for (cgltf_size c = 0; c < source.channels_count; ++c)
    {
        const auto& sourceChannel = source.channels[c];
        if (!sourceChannel.target_node || !sourceChannel.sampler)
            continue;
        Channel channel;
        channel.node = static_cast<int>(cgltf_node_index(data, sourceChannel.target_node));
        int components = 3;
        switch (sourceChannel.target_path)
        {
            case cgltf_animation_path_type_translation:
                channel.path = Channel::Path::Translation;
                break;
            case cgltf_animation_path_type_rotation:
                channel.path = Channel::Path::Rotation;
                components = 4;
                break;
            case cgltf_animation_path_type_scale:
                channel.path = Channel::Path::Scale;
                break;
            default:
                // Morph target weights are not supported.
                continue;
        }
        const auto& sampler = *sourceChannel.sampler;
        switch (sampler.interpolation)
        {
            case cgltf_interpolation_type_step:
                channel.interpolation = Channel::Interpolation::Step;
                break;
            case cgltf_interpolation_type_cubic_spline:
                channel.interpolation = Channel::Interpolation::CubicSpline;
                break;
            default:
                channel.interpolation = Channel::Interpolation::Linear;
                break;
        }
        channel.times.resize(sampler.input->count);
        for (cgltf_size k = 0; k < sampler.input->count; ++k)
            cgltf_accessor_read_float(sampler.input, k, &channel.times[k], 1);
        channel.values.resize(sampler.output->count, glm::vec4(0.0f));
        for (cgltf_size k = 0; k < sampler.output->count; ++k)
            cgltf_accessor_read_float(sampler.output, k, glm::value_ptr(channel.values[k]), components);
        const size_t needed = channel.times.size() *
                              (channel.interpolation == Channel::Interpolation::CubicSpline ? 3 : 1);
        if (channel.times.empty() || channel.values.size() < needed)
            continue;
        clip.duration = std::max(clip.duration, channel.times.back());
        clip.channels.push_back(std::move(channel));
    }
    return clip;
}

} // namespace

bool GLTFLoader::load(const std::string& file_path, bool asset_path)
{
    m_materials.clear();
    m_skeleton = std::make_shared<animation::Skeleton>();
    const std::string path = asset_path ? getAssetPath(file_path) : file_path;

    cgltf_options options{};
    cgltf_data* data = nullptr;
    if (cgltf_parse_file(&options, path.c_str(), &data) != cgltf_result_success)
    {
        std::cerr << "GLTFLoader: failed to parse " << path << std::endl;
        return false;
    }
    if (cgltf_load_buffers(&options, data, path.c_str()) != cgltf_result_success)
    {
        std::cerr << "GLTFLoader: failed to load buffers of " << path << std::endl;
        cgltf_free(data);
        return false;
    }

    const std::string directory = directoryOf(path);
    std::map<const cgltf_image*, Image> images;
    std::map<const cgltf_material*, size_t> materialIndices;

    auto materialFor = [&](const cgltf_material* material) -> Material&
    {
        auto found = materialIndices.find(material);
        if (found != materialIndices.end())
            return m_materials[found->second];

        Material result;
        glm::vec4 factor(1.0f);
        const cgltf_image* image = nullptr;
        if (material)
        {
            result.name = material->name ? material->name : "";
            result.doubleSided = material->double_sided;
            result.alphaCutoff = material->alpha_cutoff;
            if (material->alpha_mode == cgltf_alpha_mode_mask)
                result.alphaMode = AlphaMode::Mask;
            else if (material->alpha_mode == cgltf_alpha_mode_blend)
                result.alphaMode = AlphaMode::Blend;
            if (material->has_pbr_metallic_roughness)
            {
                const auto& pbr = material->pbr_metallic_roughness;
                factor = glm::make_vec4(pbr.base_color_factor);
                if (pbr.base_color_texture.texture)
                    image = pbr.base_color_texture.texture->image;
            }
        }

        if (image)
        {
            auto cached = images.find(image);
            if (cached == images.end())
            {
                cached = images.emplace(image, loadImage(image, options, directory)).first;
                if (cached->second.pixels.empty())
                    std::cerr << "GLTFLoader: failed to load image "
                              << (image->uri ? image->uri : image->name ? image->name
                                                                        : "(embedded)")
                              << std::endl;
            }
            result.baseColor = cached->second;
        }
        if (result.baseColor.pixels.empty())
            result.baseColor = Image{1, 1, {255, 255, 255, 255}};

        for (size_t i = 0; i < result.baseColor.pixels.size(); ++i)
        {
            const float value = result.baseColor.pixels[i] * factor[static_cast<int>(i % 4)];
            result.baseColor.pixels[i] = static_cast<unsigned char>(std::clamp(value, 0.0f, 255.0f));
        }

        materialIndices.emplace(material, m_materials.size());
        m_materials.push_back(std::move(result));
        return m_materials.back();
    };

    // Skeleton: every node with its rest transform.
    auto skeleton = std::make_shared<animation::Skeleton>();
    skeleton->nodes.resize(data->nodes_count);
    std::vector<glm::mat4> restWorld(data->nodes_count, glm::mat4(1.0f));
    for (cgltf_size i = 0; i < data->nodes_count; ++i)
    {
        const cgltf_node& source = data->nodes[i];
        auto& node = skeleton->nodes[i];
        node.name = source.name ? source.name : "";
        node.parent = source.parent ? static_cast<int>(cgltf_node_index(data, source.parent)) : -1;
        float local[16];
        cgltf_node_transform_local(&source, local);
        decompose(glm::make_mat4(local), node.translation, node.rotation, node.scale);
        float world[16];
        cgltf_node_transform_world(&source, world);
        restWorld[i] = glm::make_mat4(world);
    }
    for (cgltf_size i = 0; i < data->nodes_count; ++i)
        if (!data->nodes[i].parent)
            appendSubtree(data, &data->nodes[i], skeleton->order);

    // Skinning palette entries are shared by every vertex bound to the same joint.
    std::map<std::pair<const void*, size_t>, uint32_t> paletteIndices;
    auto paletteEntry = [&](const void* owner, size_t index, int node, const glm::mat4& inverseBind)
    {
        const auto key = std::make_pair(owner, index);
        auto found = paletteIndices.find(key);
        if (found != paletteIndices.end())
            return found->second;
        const auto id = static_cast<uint32_t>(skeleton->joints.size());
        skeleton->joints.push_back({node, inverseBind});
        paletteIndices.emplace(key, id);
        return id;
    };

    bool skippedPrimitives = false;
    auto addMesh = [&](const cgltf_node* node)
    {
        const int nodeIndex = static_cast<int>(cgltf_node_index(data, node));
        const cgltf_skin* skin = node->skin;

        // Joints of this mesh in the skeleton's palette, and their rest-pose matrices.
        std::vector<uint32_t> palette;
        std::vector<glm::mat4> restSkin;
        if (skin)
        {
            for (cgltf_size j = 0; j < skin->joints_count; ++j)
            {
                glm::mat4 inverseBind(1.0f);
                if (skin->inverse_bind_matrices)
                    cgltf_accessor_read_float(skin->inverse_bind_matrices, j, glm::value_ptr(inverseBind), 16);
                const int joint = static_cast<int>(cgltf_node_index(data, skin->joints[j]));
                palette.push_back(paletteEntry(skin, j, joint, inverseBind));
                restSkin.push_back(restWorld[joint] * inverseBind);
            }
        }
        else
        {
            // A rigid mesh moves with its node.
            palette.push_back(paletteEntry(node, 0, nodeIndex, glm::mat4(1.0f)));
            restSkin.push_back(restWorld[nodeIndex]);
        }
        // A mirroring transform flips the winding, so swap two corners to keep faces counter-clockwise.
        const bool mirrored = glm::determinant(glm::mat3(restSkin.front())) < 0.0f;

        for (cgltf_size p = 0; p < node->mesh->primitives_count; ++p)
        {
            const auto& primitive = node->mesh->primitives[p];
            const auto* positions = findAttribute(primitive, cgltf_attribute_type_position);
            if (primitive.type != cgltf_primitive_type_triangles || !positions)
            {
                skippedPrimitives = true;
                continue;
            }
            const auto* normals = findAttribute(primitive, cgltf_attribute_type_normal);
            const auto* uvs = findAttribute(primitive, cgltf_attribute_type_texcoord);
            const auto* jointsAttribute = skin ? findAttribute(primitive, cgltf_attribute_type_joints) : nullptr;
            const auto* weightsAttribute = skin ? findAttribute(primitive, cgltf_attribute_type_weights) : nullptr;
            const cgltf_size count = primitive.indices ? primitive.indices->count : positions->count;

            auto& vertices = materialFor(primitive.material).vertices;
            for (cgltf_size i = 0; i + 2 < count; i += 3)
            {
                Vertex corners[3]{};
                for (int c = 0; c < 3; ++c)
                {
                    const cgltf_size index = primitive.indices ? cgltf_accessor_read_index(primitive.indices, i + c)
                                                               : i + c;
                    auto& v = corners[c];
                    cgltf_accessor_read_float(positions, index, glm::value_ptr(v.bindPosition), 3);
                    if (uvs)
                        cgltf_accessor_read_float(uvs, index, glm::value_ptr(v.uv), 2);
                    if (normals)
                        cgltf_accessor_read_float(normals, index, glm::value_ptr(v.bindNormal), 3);

                    // Bind to the palette; joints outside the skin fall back to its first joint.
                    glm::uvec4 local(0);
                    glm::vec4 weights(1.0f, 0.0f, 0.0f, 0.0f);
                    if (jointsAttribute && weightsAttribute)
                    {
                        cgltf_accessor_read_uint(jointsAttribute, index, glm::value_ptr(local), 4);
                        cgltf_accessor_read_float(weightsAttribute, index, glm::value_ptr(weights), 4);
                        const float sum = weights.x + weights.y + weights.z + weights.w;
                        weights = sum > 0.0f ? weights / sum : glm::vec4(1.0f, 0.0f, 0.0f, 0.0f);
                    }
                    glm::mat4 rest(0.0f);
                    for (int k = 0; k < 4; ++k)
                    {
                        const uint32_t joint = local[k] < palette.size() ? local[k] : 0;
                        v.joints[k] = palette[joint];
                        v.weights[k] = weights[k];
                        rest += restSkin[joint] * weights[k];
                    }
                    v.position = glm::vec3(rest * glm::vec4(v.bindPosition, 1.0f));
                    if (normals)
                        v.normal = glm::normalize(glm::transpose(glm::inverse(glm::mat3(rest))) * v.bindNormal);
                }
                if (mirrored)
                    std::swap(corners[1], corners[2]);
                if (!normals)
                {
                    const glm::vec3 flat = glm::normalize(glm::cross(corners[1].position - corners[0].position,
                                                                     corners[2].position - corners[0].position));
                    const glm::vec3 bindFlat = glm::normalize(glm::cross(
                            corners[1].bindPosition - corners[0].bindPosition,
                            corners[2].bindPosition - corners[0].bindPosition));
                    for (auto& v : corners)
                    {
                        v.normal = flat;
                        v.bindNormal = mirrored ? -bindFlat : bindFlat;
                    }
                }
                vertices.insert(vertices.end(), corners, corners + 3);
            }
        }
    };

    auto visit = [&](auto& self, const cgltf_node* node) -> void
    {
        if (node->mesh)
            addMesh(node);
        for (cgltf_size i = 0; i < node->children_count; ++i)
            self(self, node->children[i]);
    };

    const cgltf_scene* scene = data->scene ? data->scene : (data->scenes_count > 0 ? &data->scenes[0] : nullptr);
    if (scene)
    {
        for (cgltf_size i = 0; i < scene->nodes_count; ++i)
            visit(visit, scene->nodes[i]);
    }
    else
    {
        for (cgltf_size i = 0; i < data->nodes_count; ++i)
            if (!data->nodes[i].parent)
                visit(visit, &data->nodes[i]);
    }

    for (cgltf_size a = 0; a < data->animations_count; ++a)
        skeleton->clips.push_back(readClip(data, data->animations[a], a));
    m_skeleton = std::move(skeleton);

    if (skippedPrimitives)
        std::cerr << "GLTFLoader: " << path << " has non-triangle primitives, which are skipped" << std::endl;

    cgltf_free(data);

    // Drop materials no triangles ended up using.
    m_materials.erase(std::remove_if(m_materials.begin(), m_materials.end(),
                                     [](const Material& m)
                                     { return m.vertices.empty(); }),
                      m_materials.end());
    return true;
}

} // namespace spear
