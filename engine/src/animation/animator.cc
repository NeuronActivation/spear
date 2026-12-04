#include <spear/animation/animator.hh>

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace spear::animation
{

namespace
{

glm::quat toQuat(const glm::vec4& v)
{
    // glTF stores quaternions as x, y, z, w.
    return glm::quat(v.w, v.x, v.y, v.z);
}

/// Value of a channel at time t, as stored (xyz or xyzw).
glm::vec4 sampleChannel(const Channel& channel, float t)
{
    const auto& times = channel.times;
    const bool cubic = channel.interpolation == Channel::Interpolation::CubicSpline;
    // Cubic spline keys store an in tangent, the value and an out tangent.
    auto value = [&](size_t key)
    { return channel.values[cubic ? key * 3 + 1 : key]; };

    if (times.empty())
        return glm::vec4(0.0f);
    if (t <= times.front())
        return value(0);
    if (t >= times.back())
        return value(times.size() - 1);

    const size_t next = static_cast<size_t>(std::upper_bound(times.begin(), times.end(), t) - times.begin());
    const size_t key = next - 1;
    const float span = times[next] - times[key];
    const float s = span > 0.0f ? (t - times[key]) / span : 0.0f;

    switch (channel.interpolation)
    {
        case Channel::Interpolation::Step:
            return value(key);
        case Channel::Interpolation::Linear:
            if (channel.path == Channel::Path::Rotation)
            {
                const glm::quat q = glm::slerp(toQuat(value(key)), toQuat(value(next)), s);
                return glm::vec4(q.x, q.y, q.z, q.w);
            }
            return glm::mix(value(key), value(next), s);
        case Channel::Interpolation::CubicSpline:
        {
            const glm::vec4 p0 = value(key);
            const glm::vec4 m0 = channel.values[key * 3 + 2] * span;
            const glm::vec4 p1 = value(next);
            const glm::vec4 m1 = channel.values[next * 3] * span;
            const float s2 = s * s;
            const float s3 = s2 * s;
            glm::vec4 result = (2.0f * s3 - 3.0f * s2 + 1.0f) * p0 + (s3 - 2.0f * s2 + s) * m0 +
                               (-2.0f * s3 + 3.0f * s2) * p1 + (s3 - s2) * m1;
            if (channel.path == Channel::Path::Rotation)
                result = glm::normalize(result);
            return result;
        }
    }
    return value(key);
}

} // namespace

int Skeleton::findNode(const std::string& name) const
{
    for (size_t i = 0; i < nodes.size(); ++i)
        if (nodes[i].name == name)
            return static_cast<int>(i);
    return -1;
}

const Clip* Skeleton::findClip(const std::string& name) const
{
    for (const auto& clip : clips)
        if (clip.name == name)
            return &clip;
    return nullptr;
}

Animator::Animator(std::shared_ptr<const Skeleton> skeleton)
    : m_skeleton(std::move(skeleton))
{
    if (!m_skeleton)
        m_skeleton = std::make_shared<Skeleton>();
    const size_t count = m_skeleton->nodes.size();
    m_pose.resize(count);
    m_nodeMatrices.resize(count, glm::mat4(1.0f));
    m_jointMatrices.resize(m_skeleton->joints.size(), glm::mat4(1.0f));
    samplePose(m_current, m_pose);
    computeMatrices();
}

bool Animator::play(const std::string& clip, Mode mode, float blend_seconds, float speed)
{
    const Clip* found = m_skeleton->findClip(clip);
    if (!found)
        return false;

    // Crossfade from wherever the model is now.
    m_fromPose = m_pose;
    m_blendDuration = std::max(blend_seconds, 0.0f);
    m_blendTime = 0.0f;

    m_current = Track{found, mode, 0.0f, speed};
    update(0.0f);
    return true;
}

void Animator::stop()
{
    m_current = Track{};
    m_blendDuration = 0.0f;
    update(0.0f);
}

bool Animator::isPlaying() const
{
    if (!m_current.clip)
        return false;
    return m_current.mode == Mode::Loop || m_current.time < m_current.clip->duration;
}

const std::string& Animator::getClip() const
{
    static const std::string none;
    return m_current.clip ? m_current.clip->name : none;
}

float Animator::getDuration(const std::string& clip) const
{
    const Clip* found = m_skeleton->findClip(clip);
    return found ? found->duration : 0.0f;
}

bool Animator::hasClip(const std::string& clip) const
{
    return m_skeleton->findClip(clip) != nullptr;
}

void Animator::advance(Track& track, float delta_time) const
{
    if (!track.clip)
        return;
    track.time += delta_time * track.speed;
    const float duration = track.clip->duration;
    if (track.mode == Mode::Loop && duration > 0.0f)
    {
        track.time = std::fmod(track.time, duration);
        if (track.time < 0.0f)
            track.time += duration;
    }
    else
    {
        track.time = std::clamp(track.time, 0.0f, duration);
    }
}

void Animator::samplePose(const Track& track, std::vector<LocalPose>& pose) const
{
    const auto& nodes = m_skeleton->nodes;
    for (size_t i = 0; i < nodes.size(); ++i)
        pose[i] = {nodes[i].translation, nodes[i].rotation, nodes[i].scale};
    if (!track.clip)
        return;
    for (const auto& channel : track.clip->channels)
    {
        if (channel.node < 0 || static_cast<size_t>(channel.node) >= pose.size())
            continue;
        const glm::vec4 value = sampleChannel(channel, track.time);
        auto& local = pose[channel.node];
        switch (channel.path)
        {
            case Channel::Path::Translation:
                local.translation = glm::vec3(value);
                break;
            case Channel::Path::Rotation:
                local.rotation = glm::normalize(toQuat(value));
                break;
            case Channel::Path::Scale:
                local.scale = glm::vec3(value);
                break;
        }
    }
}

void Animator::update(float delta_time)
{
    if (!std::isfinite(delta_time))
        delta_time = 0.0f;
    advance(m_current, delta_time);
    samplePose(m_current, m_pose);

    if (m_blendDuration > 0.0f && m_fromPose.size() == m_pose.size())
    {
        m_blendTime += delta_time;
        const float weight = std::clamp(m_blendTime / m_blendDuration, 0.0f, 1.0f);
        for (size_t i = 0; i < m_pose.size(); ++i)
        {
            auto& to = m_pose[i];
            const auto& from = m_fromPose[i];
            to.translation = glm::mix(from.translation, to.translation, weight);
            to.rotation = glm::slerp(from.rotation, to.rotation, weight);
            to.scale = glm::mix(from.scale, to.scale, weight);
        }
        if (weight >= 1.0f)
            m_blendDuration = 0.0f;
    }

    computeMatrices();
}

void Animator::computeMatrices()
{
    const auto& skeleton = *m_skeleton;
    for (int index : skeleton.order)
    {
        const auto& local = m_pose[index];
        glm::mat4 matrix = glm::translate(glm::mat4(1.0f), local.translation) * glm::mat4_cast(local.rotation);
        matrix = glm::scale(matrix, local.scale);
        const int parent = skeleton.nodes[index].parent;
        m_nodeMatrices[index] = parent >= 0 ? m_nodeMatrices[parent] * matrix : matrix;
    }
    for (size_t i = 0; i < skeleton.joints.size(); ++i)
        m_jointMatrices[i] = m_nodeMatrices[skeleton.joints[i].node] * skeleton.joints[i].inverseBind;
    ++m_poseVersion;
}

void skinVertices(const std::vector<GLTFLoader::Vertex>& source,
                  const std::vector<glm::mat4>& joint_matrices,
                  std::vector<GLTFLoader::Vertex>& out)
{
    const size_t count = std::min(source.size(), out.size());
    const uint32_t joints = static_cast<uint32_t>(joint_matrices.size());
    for (size_t i = 0; i < count; ++i)
    {
        const auto& vertex = source[i];
        glm::mat4 skin(0.0f);
        for (int k = 0; k < 4; ++k)
        {
            const float weight = vertex.weights[k];
            if (weight > 0.0f && vertex.joints[k] < joints)
                skin += joint_matrices[vertex.joints[k]] * weight;
        }
        out[i].position = glm::vec3(skin * glm::vec4(vertex.bindPosition, 1.0f));
        // The linear part is good enough for normals of rigid and uniformly scaled joints; a
        // joint scaled to zero (hidden) collapses to a zero normal, which is kept as is.
        const glm::vec3 normal = glm::mat3(skin) * vertex.bindNormal;
        const float length = glm::length(normal);
        out[i].normal = length > 1e-8f ? normal / length : vertex.normal;
    }
}

} // namespace spear::animation
