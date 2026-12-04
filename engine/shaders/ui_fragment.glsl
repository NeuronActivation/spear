#version 450

#include "saturation.glsl"

layout(push_constant) uniform UiColor {
    float saturation;
} pc;

layout(set = 0, binding = 0) uniform sampler2D texSampler;

layout(location = 0) in vec2 fragUV;

layout(location = 0) out vec4 outColor;

void main()
{
    vec4 color = texture(texSampler, fragUV);
    outColor = vec4(spearSaturation(color.rgb, pc.saturation), color.a);
}
