#ifndef SPEAR_ANIMATION_SKELETON_HH
#define SPEAR_ANIMATION_SKELETON_HH

#include <glm/gtc/quaternion.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include <string>
#include <vector>

namespace spear::animation
{

/// One node of a model's node hierarchy, with its rest transform relative to its parent.
struct Node
{
    std::string name;
    int parent = -1;
    glm::vec3 translation{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 scale{1.0f};
};

/// An entry of the skinning palette: a vertex bound to it moves with the node. The final matrix
/// is the node's model-space transform times inverseBind.
struct Joint
{
    int node = 0;
    glm::mat4 inverseBind{1.0f};
};

/// Keyframes for one transform property of one node.
struct Channel
{
    enum class Path
    {
        Translation,
        Rotation,
        Scale,
    };
    enum class Interpolation
    {
        Step,
        Linear,
        /// values hold (in tangent, value, out tangent) triplets per key.
        CubicSpline,
    };

    int node = 0;
    Path path = Path::Translation;
    Interpolation interpolation = Interpolation::Linear;
    std::vector<float> times;
    /// xyz for translation and scale, xyzw for rotation quaternions.
    std::vector<glm::vec4> values;
};

struct Clip
{
    std::string name;
    /// Time of the last key in seconds.
    float duration = 0.0f;
    std::vector<Channel> channels;
};

/// Node hierarchy, skinning palette and animation clips of a model.
struct Skeleton
{
    std::vector<Node> nodes;
    /// Nodes ordered so that every parent comes before its children.
    std::vector<int> order;
    std::vector<Joint> joints;
    std::vector<Clip> clips;

    /// Index of the named node or -1.
    int findNode(const std::string& name) const;
    /// The named clip or nullptr.
    const Clip* findClip(const std::string& name) const;
};

} // namespace spear::animation

#endif
