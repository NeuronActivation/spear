#ifndef SPEAR_ANIMATION_ANIMATOR_HH
#define SPEAR_ANIMATION_ANIMATOR_HH

#include <spear/animation/skeleton.hh>
#include <spear/model/gltf_loader.hh>

#include <glm/mat4x4.hpp>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace spear::animation
{

/// Plays a skeleton's clips and computes the skinning palette. API independent: renderers ask
/// for the palette, or for skinned vertices through skinVertices().
class Animator
{
public:
    enum class Mode
    {
        /// Play to the end and hold the last pose.
        Once,
        Loop,
    };

    explicit Animator(std::shared_ptr<const Skeleton> skeleton);

    /// Starts a clip from its beginning, crossfading from the current pose over blend_seconds.
    /// Returns false, changing nothing, if the clip does not exist.
    bool play(const std::string& clip, Mode mode = Mode::Once, float blend_seconds = 0.0f, float speed = 1.0f);
    /// Holds the rest pose.
    void stop();

    /// Advances time and recomputes the pose.
    void update(float delta_time);

    /// True while a clip is running: a Once clip stops at its end.
    bool isPlaying() const;
    /// Name of the current clip, empty when none.
    const std::string& getClip() const;
    /// Seconds into the current clip.
    float getTime() const
    {
        return m_current.time;
    }
    /// Clip length in seconds, 0 for unknown clips.
    float getDuration(const std::string& clip) const;
    bool hasClip(const std::string& clip) const;

    /// Skinning palette for the current pose, one matrix per skeleton joint.
    const std::vector<glm::mat4>& getJointMatrices() const
    {
        return m_jointMatrices;
    }
    /// Model-space transform of a node in the current pose.
    const glm::mat4& getNodeMatrix(int node) const
    {
        return m_nodeMatrices[node];
    }
    const Skeleton& getSkeleton() const
    {
        return *m_skeleton;
    }

    /// Increases every time the pose changes.
    uint64_t getPoseVersion() const
    {
        return m_poseVersion;
    }

private:
    struct Track
    {
        const Clip* clip = nullptr;
        Mode mode = Mode::Once;
        float time = 0.0f;
        float speed = 1.0f;
    };

    struct LocalPose
    {
        glm::vec3 translation;
        glm::quat rotation;
        glm::vec3 scale;
    };

    void advance(Track& track, float delta_time) const;
    void samplePose(const Track& track, std::vector<LocalPose>& pose) const;
    void computeMatrices();

    std::shared_ptr<const Skeleton> m_skeleton;
    Track m_current;
    float m_blendDuration = 0.0f;
    float m_blendTime = 0.0f;

    std::vector<LocalPose> m_pose;
    std::vector<LocalPose> m_fromPose;
    std::vector<glm::mat4> m_nodeMatrices;
    std::vector<glm::mat4> m_jointMatrices;
    uint64_t m_poseVersion = 0;
};

/// Writes the posed position and normal of every source vertex into out, which must have the
/// same size. Other fields are left unchanged.
void skinVertices(const std::vector<GLTFLoader::Vertex>& source,
                  const std::vector<glm::mat4>& joint_matrices,
                  std::vector<GLTFLoader::Vertex>& out);

} // namespace spear::animation

#endif
