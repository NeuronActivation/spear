#version 450

#define SPEAR_VULKAN
#define SPEAR_LIGHTING_SET 1
#include "lighting_common.glsl"

layout(set = 0, binding = 0) uniform sampler2D texSampler;
layout(push_constant) uniform PushConstants {
    mat4 mvp;
    vec4 viewModel; // x 1 for view models (unlit), y alpha cutoff (0 keeps every fragment)
} pc;

layout(location = 0) in vec2 fragUV;

layout(location = 0) out vec4 outColor;

void main()
{
    vec4 base = texture(texSampler, fragUV);
    if (base.a < pc.viewModel.y)
        discard;
    vec3 color = pc.viewModel.x > 0.5 ? base.rgb : base.rgb * spearLighting();
    outColor = vec4(spearSceneSaturation(color), base.a);
}
