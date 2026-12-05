vec3 spearSaturation(vec3 color, float saturation)
{
    const vec3 luminance = vec3(0.2126, 0.7152, 0.0722);
    float grayscale = dot(color, luminance);
    return mix(vec3(grayscale), color, saturation);
}
